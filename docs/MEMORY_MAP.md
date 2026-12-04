# STM32F401RBT6 memory map used by this project

The target is configured as an STM32F401RBT6 with 128 KiB internal Flash and 64 KiB SRAM.

| Region | Start | Size / end | Purpose |
|---|---:|---:|---|
| Flash | `0x08000000` | 128 KiB, ends `0x0801FFFF` | Bootloader and application |
| Bootloader | `0x08000000` | Must fit before `0x08008000` | This Keil project |
| Application | `0x08008000` | Remaining Flash through `0x0801FFFF` | Downloaded application |
| SRAM | `0x20000000` | 64 KiB, ends `0x2000FFFF` | Stack, globals, firmware buffer |

## Flash sector layout relevant to the update

For the STM32F401 128 KiB Flash density:

| Sector | Start address | Size |
|---:|---:|---:|
| 0 | `0x08000000` | 16 KiB |
| 1 | `0x08004000` | 16 KiB |
| 2 | `0x08008000` | 16 KiB |
| 3 | `0x0800C000` | 16 KiB |
| 4 | `0x08010000` | 64 KiB |

The current code erases **sector 2 only**. The current image buffer is 4048 bytes, so the intended image fits within sector 2's 16 KiB capacity, but the implementation does not currently enforce a 16 KiB maximum before programming. The application linker region and erase strategy must be expanded together if the application grows beyond sector 2.

## Linker configuration requirement

Build the application project with its IROM1 / load region base set to:

```text
0x08008000
```

The application vector table must be located at that address. The bootloader Keil project is configured with an IROM region of `0x08000000` / `0x00008000`, reserving the first 32 KiB for bootloader code and preventing normal linker placement into the application region. The bootloader project itself remains at `0x08000000`.

**Do not use the default application base `0x08000000`**; that would overlap the bootloader.
