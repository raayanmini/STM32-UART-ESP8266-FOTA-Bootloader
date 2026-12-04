# Architecture and module flow

## High-level flow

```text
Reset
  |
  v
main()
  |
  +--> lcd_start()
  |
  v
bootloader_run()
  |
  +--> esp_main()
  |      |
  |      +--> UART6_Init()
  |      +--> ESP8266 AT test / echo off
  |      +--> station mode + Wi-Fi join
  |      +--> SSL socket setup
  |      +--> HTTP GET request
  |      +--> parse +IPD frames
  |      +--> strip HTTP headers
  |      +--> store body in Fw_buf[]
  |
  +--> validate received length
  |
  +--> flash_unlock()
  +--> erase sector 2
  +--> flash_write_buffer(APP_ADDRESS, ...)
  +--> flash_lock()
  +--> verify_flash()
  |
  +--> JumpToApplication()
```

## Source modules

| File | Responsibility |
|---|---|
| `Src/main.c` | Entry point; initializes LCD and starts bootloader flow |
| `Src/bootloader.c` | Coordinates download, Flash update, verification, and application handoff |
| `Src/esp_ota.c` | ESP8266 AT commands, UART receive parsing, `+IPD` frame extraction, HTTP body buffering |
| `Src/uart.c` | USART6 GPIO and peripheral initialization; transmit helpers |
| `Src/flash.c` | Flash unlock, sector erase, word programming, and byte comparison |
| `Src/jump_to_app.c` | Application vector-table relocation and control transfer |
| `Src/lcd.c` | GPIO-based 4-bit LCD interface and status display |

## Important data

- `Fw_buf`: SRAM buffer holding the downloaded image.
- `Fw_length`: number of bytes stored in `Fw_buf`.
- `Fw_total`: total body bytes observed, including bytes that cannot fit in the buffer.
- `Rx_overrun`: records USART receive overrun during firmware reception.
- `APP_ADDRESS`: `0x08008000`.

## Application handoff

The first two 32-bit words at the application base are interpreted as:

1. Initial Main Stack Pointer (MSP).
2. Reset-handler address (bit 0 must indicate Thumb state).

The bootloader disables interrupts, writes `SCB->VTOR` to the application vector table, loads MSP, and branches to the reset handler. This is a low-level handoff; the application startup code must be configured for the relocated address and should initialize its own runtime/peripherals.

## Current design caveat

`esp_main()` enters permanent `while(1)` loops for several communication failures. Consequently, the caller's `Fw_length` check is not a complete error-return mechanism. A future revision should return structured error codes and let `bootloader_run()` decide whether to retry, remain in bootloader mode, or report failure.
