# Build and bench-test checklist

## Build

1. Install the Keil MDK-ARM version and STM32F4 device pack listed in the root README.
2. Copy `Bootloader/Inc/esp_config.h.example` to `Bootloader/Inc/esp_config.h`.
3. Add your Wi-Fi credentials to the local config file.
4. Open `Bootloader/KEIL_MAIN.uvprojx`.
5. Confirm the target is STM32F401RBTx and the compiler is ARM Compiler 5.
6. Build and resolve any local include-path or device-pack differences.
7. Inspect the map file and confirm bootloader code does not overlap the application region beginning at `0x08008000`.

## Hardware checks

- Confirm board supply and common ground between STM32 and ESP8266.
- Confirm ESP8266 logic levels are compatible with STM32 inputs and that the ESP8266 has a suitable power supply with adequate peak current.
- Connect ESP8266 TX to PC7 (USART6 RX) and ESP8266 RX to PC6 (USART6 TX).
- Confirm the ESP8266 AT firmware baud rate matches the STM32 USART6 configuration.
- Verify the LCD wiring against the GPIOB mapping in `Src/lcd.c`.
- Keep an ST-Link or other supported programmer available for recovery.

## Safe first test

1. Do not begin with your only working application.
2. Use a small, known-good test application linked at `0x08008000`.
3. Confirm the downloaded image length against the exact `.bin` file size on the host.
4. Read back the programmed Flash region with the debugger/programmer and compare it with the source binary.
5. Test application startup after the handoff.
6. Test failed Wi-Fi, missing server response, oversized image, UART overrun, and interrupted power scenarios on a recoverable development board.

## Before calling it production-ready

Implement and test image authentication, robust HTTP status/length handling, explicit error returns, Flash status/error checking, power-failure recovery, and a rollback or dual-image strategy. See `SECURITY_AND_LIMITATIONS.md`.
