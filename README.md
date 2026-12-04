# STM32F401 UART / ESP8266 Firmware Download Bootloader

Bare-metal firmware bootloader for the **STM32F401RBT6** using register-level C and the Keil MDK-ARM toolchain. The current project downloads a firmware image over Wi-Fi through an ESP8266 AT-command interface, stores the received HTTP response body in SRAM, programs the application region in internal Flash, verifies the programmed bytes, and transfers control to the application.

> **Project status: experimental / bench-tested prototype.** This repository is organized for public review, but the supplied implementation is not a production-secure OTA solution. Read [Known limitations](#known-limitations) before connecting it to a device you cannot recover.

## Features in the current source

- STM32F401RBT6 / ARM Cortex-M4 target.
- Register-level USART6 driver on PC6 (TX) and PC7 (RX), AF8.
- ESP8266 AT-command sequence for station mode, Wi-Fi association, TLS socket setup, and HTTP GET.
- Parser for ESP8266 `+IPD` frames; strips the HTTP header separator and copies response-body bytes to an SRAM buffer.
- Internal Flash sector erase/program operations.
- Byte-for-byte verification after programming.
- Application vector-table relocation through `SCB->VTOR`, MSP update, and reset-handler branch.
- 4-bit GPIO LCD status output.

## Repository layout

```text
.
├── Bootloader/
│   ├── Inc/                 # Public module headers
│   ├── Src/                 # Application source files
│   ├── RTE/                 # Keil CMSIS/device startup and system files
│   └── KEIL_MAIN.uvprojx    # Keil uVision project
├── docs/
│   ├── ARCHITECTURE.md
│   ├── MEMORY_MAP.md
│   ├── BUILD_AND_TEST.md
│   └── SECURITY_AND_LIMITATIONS.md
├── .gitignore
├── LICENSE
├── THIRD_PARTY_NOTICES.md
└── README.md
```

## Hardware / software

| Item | Current configuration |
|---|---|
| MCU | STM32F401RBT6, 128 KiB Flash, 64 KiB SRAM |
| Toolchain | Keil MDK-ARM / ARM Compiler 5.06 Update 1 (build 61), as recorded in project |
| Device pack | Keil STM32F4xx DFP 2.17.1, as recorded in project |
| ESP8266 UART | USART6, PC6 TX / PC7 RX, AF8 |
| UART baud | 115200 baud intended; BRR is hard-coded for a 16 MHz USART6 clock |
| Application start | `0x08008000` |
| Download buffer | 4048 bytes in SRAM, 4-byte aligned |
| LCD | GPIOB pins PB0-PB5 and PB8, 4-bit interface |

**Important clock check:** `USART6->BRR = 0x008B` is calculated for a 16 MHz USART6 peripheral clock at 115200 baud. Confirm the actual APB2 clock and the ESP8266 baud rate on your hardware. A mismatch will cause corrupted UART traffic.

## Before building

1. Install Keil MDK-ARM and the STM32F4 device pack listed above.
2. Open `Bootloader/KEIL_MAIN.uvprojx`.
3. Create a local `Bootloader/Inc/esp_config.h` by copying `Bootloader/Inc/esp_config.h.example`.
4. Set your own Wi-Fi SSID and password in that local file. **Do not commit `esp_config.h`.**
5. Confirm the ESP8266 AT firmware supports the commands used by this project, including `AT+CIPSSLCSNI`, SSL `CIPSTART`, and the `+IPD` receive format.
6. Confirm the firmware download endpoint and file ID in `Bootloader/Src/esp_ota.c` are valid for your deployment.
7. Build the project and inspect the linker map / memory usage before programming hardware.

Example local configuration:

```c
#define WIFI_SSID "your-ssid"
#define WIFI_PASS "your-password"
```

## Firmware image expectations

The current implementation expects the HTTP response body itself to be the raw application binary. It does not currently implement a general redirect-following HTTP client, a signed manifest, or a robust image container. The buffer is limited to 4048 bytes. Use a small test application first and confirm that the server returns the binary body directly in the expected ESP8266 receive stream.

The application must be linked to start at `0x08008000`, not at the default `0x08000000`. See [Memory map](docs/MEMORY_MAP.md).

## Boot flow

1. Initialize the LCD.
2. Initialize USART6 and communicate with the ESP8266.
3. Join the configured Wi-Fi network.
4. Establish a TLS socket and send the configured HTTP GET request.
5. Parse `+IPD` frames and collect the HTTP response body into `Fw_buf`.
6. Erase Flash sector 2.
7. Program the application bytes at `0x08008000`.
8. Compare programmed Flash bytes against the SRAM buffer.
9. If verification passes, relocate the vector table, load the application's MSP, and branch to its reset handler.

See [Architecture](docs/ARCHITECTURE.md) for module details.

## Known limitations

- **No cryptographic image authentication.** A byte-for-byte Flash comparison only proves that the bytes were written correctly; it does not prove that the firmware is trusted.
- **No rollback / recovery slot.** The existing application is erased before the new image is fully validated and committed. A failed download or power loss can leave the device without a working application.
- **HTTP response validation is incomplete.** The parser skips through `CRLF CRLF`, but does not validate the HTTP status code, `Content-Length`, content type, or redirects.
- **Google Drive endpoint is deployment-specific.** The current GET path contains a fixed file identifier and assumes a particular response flow.
- **Fixed-size image buffer.** Firmware larger than 4048 bytes is rejected after reception; the buffer and application Flash region must be redesigned for larger images.
- **Flash error handling is incomplete.** Erase/program status and error flags are not comprehensively checked before proceeding.
- **Timeouts are CPU-loop counts, not calibrated time units.** They depend on clock frequency and compiler optimization.
- **Clock configuration is not self-validating.** USART6 BRR assumes a 16 MHz peripheral clock.
- **No watchdog / power-failure strategy.** A reset during erase or programming can make the board unbootable without a debugger or external programmer.
- **LCD and GPIO mapping are board-specific.** Verify the pin mapping before using this code on another board.

## License

Original project code is provided under the MIT License. STMicroelectronics / ARM / Keil startup and CMSIS-derived files remain subject to their original notices and license terms; see [Third-party notices](THIRD_PARTY_NOTICES.md).

## Author

**Nihith Potlapally**
Contributions, issue reports, and hardware-specific test results are welcome.
