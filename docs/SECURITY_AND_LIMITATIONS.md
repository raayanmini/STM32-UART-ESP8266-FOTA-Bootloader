# Security and reliability review

This is a source-level review of the uploaded project, not a hardware validation report.

## Credentials and deployment configuration

The uploaded source contained Wi-Fi credentials directly in `esp_ota.c`. They have been removed from the public source and replaced with an ignored local header:

- Copy `Bootloader/Inc/esp_config.h.example` to `Bootloader/Inc/esp_config.h`.
- Put real credentials only in the local file.
- Never commit the local file or publish credentials in screenshots, logs, or issue reports.
- If the original credentials were real and have been shared outside a trusted environment, change the Wi-Fi password.

The firmware file identifier and HTTP request path are still deployment-specific constants in `esp_ota.c`; review them before publishing or deploying.

## High-priority technical risks

1. **No image authenticity check:** add a cryptographic signature verification step using a public key embedded in the bootloader. CRC or byte comparison alone is not authentication.
2. **Single-image destructive update:** the active application sector is erased before the new image has been fully validated. Prefer A/B slots or a protected recovery bootloader.
3. **Incomplete HTTP validation:** parse and validate status code, content length, redirect behavior, and expected image metadata. Reject HTML error/consent pages.
4. **Flash programming robustness:** inspect and clear Flash status/error flags, check erase/program completion, validate address range and image length, and handle all error paths.
5. **Application vector validation:** before jumping, validate the initial stack pointer is within SRAM and reset handler is within the application Flash range with Thumb bit set.
6. **Interrupt/peripheral state:** stop or reset active peripherals and clear pending interrupt state as required before the handoff.
7. **Timeout quality:** replace compiler-dependent polling-loop counts with a hardware timer or SysTick-based timebase.
8. **Power-loss behavior:** provide a recoverable state if power is removed during erase/program.
9. **Buffer and sector limits:** enforce the actual writable application region, not merely the RAM buffer size.

## Publication status

The repository is suitable for sharing as an **experimental learning / portfolio project** when its limitations are disclosed. Do not describe it as secure, robust, production-grade, or fully validated OTA until the above issues have been addressed and tested.
