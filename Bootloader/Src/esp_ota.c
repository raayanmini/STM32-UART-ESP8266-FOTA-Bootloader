#include "stm32f4xx.h"
#include "lcd.h"
#include <string.h>
#include <stdint.h>
#include "uart.h"
#include "esp_ota.h"
#include "esp_config.h.example"

/* Timeout loop counts (polling loops, not ms) */
#define ESP_CMD_FIRST   2000000UL                       // Normal AT command, wait for first byte
#define ESP_CMD_IDLE    200000UL                        // Normal AT command, idle gap = end of reply
#define ESP_JOIN_FIRST  30000000UL                      // CWJAP, Wi-Fi join takes seconds
#define ESP_JOIN_IDLE   6000000UL
#define ESP_TLS_FIRST   40000000UL                      // CIPSTART, TLS handshake takes seconds
#define ESP_TLS_IDLE    2000000UL
#define ESP_FW_FIRST    30000000UL                      // Wait until server starts sending
#define ESP_FW_IDLE     4000000UL                       // Idle gap = end of download

uint8_t Fw_buf[FW_BUF_SIZE] __attribute__((aligned(4)));   // ONE buffer, uint8_t* as flash_write_buffer needs, 4-byte aligned
#define Rx_buffer ((char *)Fw_buf)                      // Char view for AT replies (same memory)

unsigned int  Fw_length = 0;                            // Firmware bytes stored (888)
static unsigned long Fw_total  = 0;                            // Total body bytes received (compare with .bin size)
static unsigned int  Rx_overrun = 0;                           // 1 = a byte was lost, image is corrupt

/* Throw away leftover bytes (late "OK" etc.) so replies never shift by one command */
static void UART6_Flush(void)
{
    unsigned long count = 0;

    while (count < 300000)                              // Stop after short silence
    {
        if (USART6->SR & ((1U << 5) | (1U << 3)))       // RXNE or ORE
        {
            (void)USART6->DR;                           // Reading DR clears the flags
            count = 0;
        }
        else
        {
            count++;
        }
    }
}


/* Collect AT reply: stop as soon as 'token' appears, or after idle time */
static unsigned int UART6_ReceiveString(char *buffer,
                                        unsigned int size,
                                        const char *token,     // Stop early when this appears (0 = no token)
                                        unsigned long first,
                                        unsigned long idle)
{
    unsigned int i = 0;
    unsigned long count = 0;
    unsigned long limit = first;                        // Long wait only for the first byte
    unsigned int sr;

    memset(buffer, 0, size);                            // No stale data from previous reply

    while (count < limit)
    {
        sr = USART6->SR;

        if (sr & ((1U << 5) | (1U << 3)))               // RXNE or ORE
        {
            char data = (char)USART6->DR;               // Reading DR clears RXNE and ORE

            if (!(sr & (1U << 3)) && (i < size - 1))    // Skip corrupt byte after overrun
            {
                buffer[i++] = data;                     // No LCD write here, too slow
                buffer[i] = '\0';

                if (token && strstr(buffer, token)) return i;   // Token seen, no need to wait for idle
            }

            count = 0;
            limit = idle;                               // After first byte, use short idle window
        }
        else
        {
            count++;
        }
    }

    buffer[i] = '\0';

    return i;
}


/* Send one AT command, return 1 if 'token' is in the reply */
static unsigned int ESP_Cmd(const char *cmd, const char *token,
                            unsigned long first, unsigned long idle)
{
    UART6_Flush();                                      // Remove old bytes, this reply is only for this command
    UART6_SendString(cmd);
    UART6_ReceiveString(Rx_buffer, FW_BUF_SIZE, token, first, idle);

    return (strstr(Rx_buffer, token) != 0) ? 1 : 0;
}


/* Show Rx_buffer on LCD without CR/LF (control chars print nothing), max 16 chars */
static void show_reply(void)
{
    unsigned int i, j = 0;

    for (i = 0; Rx_buffer[i] && j < 16; i++)
    {
        if (Rx_buffer[i] != '\r' && Rx_buffer[i] != '\n')
        {
            Rx_buffer[j++] = Rx_buffer[i];              // Compress in place
        }
    }

    Rx_buffer[j] = '\0';

    if (j == 0) pod("NO REPLY");                        // ESP8266 sent nothing
    else        pod(Rx_buffer);
}


/* Collect firmware: strip "+IPD,len:" frames and HTTP header, keep body only in Fw_buf */
static unsigned int ESP_GetFirmware(unsigned long first, unsigned long idle)
{
    unsigned int  state = 0;                            // 0 = find "+IPD,", 1 = read length, 2 = payload
    unsigned int  match = 0;                            // Matched chars of "+IPD,"
    unsigned int  hdr_match = 0;                        // Matched chars of "\r\n\r\n"
    unsigned int  hdr_done = 0;                         // 1 = HTTP header skipped
    unsigned int  ipd_len = 0;                          // Payload bytes left in this frame
    unsigned int  n = 0;
    unsigned long count = 0;
    unsigned long limit = first;                        // Long wait until the first "+IPD," arrives
    unsigned int  sr;
    unsigned char data;
    const char tag[] = "+IPD,";
    const char end[] = "\r\n\r\n";

    Rx_overrun = 0;
    Fw_total = 0;
    memset(Fw_buf, 0xFF, FW_BUF_SIZE);                     // 0xFF = erased flash value

    while (count < limit)
    {
        sr = USART6->SR;

        if (sr & ((1U << 5) | (1U << 3)))
        {
            data = (unsigned char)USART6->DR;
            count = 0;

            if (sr & (1U << 3))                         // Overrun: byte lost
            {
                Rx_overrun = 1;
                continue;
            }

            if (state == 0)                             // Looking for "+IPD,"
            {
                if (data == (unsigned char)tag[match])
                {
                    if (++match == 5)
                    {
                        state = 1; ipd_len = 0; match = 0;
                        limit = idle;                   // Server started sending, now short idle = end of download
                    }
                }
                else
                {
                    match = (data == '+') ? 1 : 0;
                }
            }
            else if (state == 1)                        // Reading length until ':'
            {
                if (data >= '0' && data <= '9')
                {
                    ipd_len = (ipd_len * 10) + (data - '0');
                }
                else if (data == ':')
                {
                    state = (ipd_len != 0) ? 2 : 0;
                }
                else
                {
                    state = 0; match = 0;               // Bad frame, resync
                }
            }
            else                                        // Payload: counted by length, binary safe
            {
                ipd_len--;

                if (!hdr_done)                          // Still in HTTP header
                {
                    if (data == (unsigned char)end[hdr_match])
                    {
                        if (++hdr_match == 4) hdr_done = 1;   // Body starts after CRLFCRLF
                    }
                    else
                    {
                        hdr_match = (data == '\r') ? 1 : 0;
                    }
                }
                else
                {
                    Fw_total++;                         // Count even if buffer is full

                    if (n < FW_BUF_SIZE) Fw_buf[n++] = data;
                }

                if (ipd_len == 0) { state = 0; match = 0; }   // Frame done
            }
        }
        else
        {
            count++;
        }
    }

    return n;
}


int esp_main(void)
{
    UART6_Init();


    if (!ESP_Cmd("AT\r\n", "OK", ESP_CMD_FIRST, ESP_CMD_IDLE)) 
		{ 	
			pod("AT FAIL"); 
			while (1); 	
		}

    ESP_Cmd("ATE0\r\n", "OK", ESP_CMD_FIRST, ESP_CMD_IDLE);                                // Echo off, reply no longer starts instantly

    ESP_Cmd("AT+CIPCLOSE\r\n", "OK", ESP_CMD_FIRST, ESP_CMD_IDLE);                         // Close old socket from previous run (ERROR here is fine)

    if (!ESP_Cmd("AT+CWMODE=1\r\n", "OK", ESP_CMD_FIRST, ESP_CMD_IDLE)) { pod("MODE FAIL"); while (1); }       // Station mode

    if (!ESP_Cmd("AT+CWJAP=\"" WIFI_SSID "\",\"" WIFI_PASS "\"\r\n",
                 "OK", ESP_JOIN_FIRST, ESP_JOIN_IDLE))                                     // Wait for final OK (after WIFI GOT IP)
    {
        show_reply();                                                          // Real reason (+CWJAP:n, FAIL)
        while (1);
    }

    pod("WIFI OK");

    pod("MUX");
    if (!ESP_Cmd("AT+CIPMUX=0\r\n", "OK", ESP_CMD_FIRST, ESP_CMD_IDLE)) { show_reply(); while (1); }          // Single connection, needed for CIPSEND=len

    pod("SNI");
    if (!ESP_Cmd("AT+CIPSSLCSNI=\"drive.usercontent.google.com\"\r\n", "OK", ESP_CMD_FIRST, ESP_CMD_IDLE))    // SNI needed for TLS handshake
    {
        show_reply();
        while (1);
    }

    pod("TLS");
    if (!ESP_Cmd("AT+CIPSTART=\"SSL\",\"drive.usercontent.google.com\",443\r\n", "OK", ESP_TLS_FIRST, ESP_TLS_IDLE))   // TLS handshake takes seconds
    {
        show_reply();                                                          // ERROR / CLOSED / ALREADY CONNECTED / DNS FAIL
        while (1);
    }

    pod("SEND");
    if (!ESP_Cmd("AT+CIPSEND=144\r\n", ">", ESP_CMD_FIRST, ESP_CMD_IDLE)) { show_reply(); while (1); }        // 144 = exact length of GET below, wait for '>'

    pod("GET");
    UART6_SendString("GET /download?id=1MwHuY5rdasQv96_X9jLKemuvJV4scjK4&export=download&confirm=t HTTP/1.1\r\n"
                     "Host: drive.usercontent.google.com\r\n"
                     "Connection: close\r\n"
                     "\r\n");                                                  // Blank line ends the header

    Fw_length = ESP_GetFirmware(ESP_FW_FIRST, ESP_FW_IDLE);                            // Firmware lands in Fw_buf[0..Fw_length-1]

    if (Rx_overrun) { pod("RX OVERRUN"); while (1); }                          // Corrupt image, never write it to flash
    if (!Fw_length) { pod("NO DATA");    while (1); }
    if (Fw_total > FW_BUF_SIZE) { pod("TOO BIG"); while (1); }                   // Buffer overflowed, truncated image, never write it to flash

    pod("BYTES:");
    pod(itoa(Fw_length));                                                    // Must be 888

    return 0;
}
