#ifndef ESP_OTA_H
#define ESP_OTA_H
#include <stdint.h>

#define FW_BUF_SIZE 4048U

extern uint8_t Fw_buf[FW_BUF_SIZE] __attribute__((aligned(4)));
extern unsigned int Fw_length;                          // Firmware bytes stored in Fw_buf

/* Single function to download firmware */

int esp_main(void);

#endif
