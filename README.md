# Pico OS — v0.4.0

A tiny "operating system" experiment for the Raspberry Pi Pico W (RP2040), written in freestanding C++17 and ARM Thumb assembly. The firmware is a minimal self-contained system without the Pico SDK or third-party firmware libraries. Version 0.4.0 is the first fully SDK-independent release.

## Hardware

- Raspberry Pi Pico W (RP2040; also suitable for the original RP2040 Pico, not Pico 2).
- 128×64 I²C OLED: SH1106 (default, as in the original code) or SSD1306.
- VS1838B / TSOP4838 / HX1838 38 kHz IR receiver; generic NEC remote.

| Signal | GPIO | Pico physical pin |
| --- | --- | --- |
| OLED SDA | GP4 | 6 |
| OLED SCL | GP5 | 7 |
| IR OUT | GP15 | 20 |
| 3.3 V supply | 3V3(OUT) | 36 |
| Ground | GND | e.g. 3 or 8 |
| Optional diagnostic UART TX | GP0 | 1 |

Use a 3.3 V-compatible OLED/IR module and common ground. I²C needs pull-ups to 3.3 V; many OLED modules already include them. If yours does not, add approximately 4.7 kΩ from each I²C line to 3.3 V. Internal pulls are enabled but are weak. Do not pull either line to 5 V.

## Quick physical test

Build the OLED diagnostic using the commands below (or use a matching prebuilt UF2 if supplied with a release). Hold BOOTSEL while connecting USB and copy the UF2 to the `RPI-RP2` drive. The screen should light all pixels briefly, then show vertical stripes, then `PICO OS / OLED TEST OK / NO PICO SDK`. No IR receiver is needed for this test. If the screen is blank or misaligned, try an SSD1306 diagnostic build. The controller cannot be identified reliably by its I²C address; choose the appropriate firmware. Both variants probe 0x3C and 0x3D.

Once the diagnostic works, flash the corresponding full firmware. The normal firmware shows the boot animation, then waits for an IR key to open the existing menu.

## Build from source

Host requirements: CMake ≥ 3.18, Python 3, and an ARM cross compiler. GNU Arm Embedded (`arm-none-eabi-g++`, `arm-none-eabi-gcc`, binutils) is preferred when installed. Alternatively use Clang with LLD and ARM target support. No Pico SDK, picotool, newlib, libstdc++, compiler-rt or libgcc is linked into the target.

```sh
cmake -S . -B build -DOLED_CONTROLLER=SH1106
cmake --build build -j
```

This produces `build/os_project.elf`, `.bin`, `.map` and `.uf2`. If the old SDK-generated `build/` directory still exists, use a fresh name such as `build-bare` instead. For Clang/LLD explicitly use `-DPICO_USE_CLANG=ON` in a fresh build directory. The firmware has been successfully built with both Clang 17/LLD and GNU Arm GCC 16.2.0.

Other build configurations:

```sh
cmake -S . -B build-ssd -DOLED_CONTROLLER=SSD1306
cmake --build build-ssd -j
cmake -S . -B build-test -DOLED_CONTROLLER=SH1106 -DOLED_TEST=ON
cmake --build build-test -j
```

Options: `OLED_CONTROLLER=SH1106|SSD1306`, `OLED_ADDRESS=0x3C|0x3D` (preferred address), `OLED_SPEED=100000|400000` (default 100000), `OLED_TEST=ON|OFF`. The driver uses I²C0 and the existing GP4/GP5 wiring. Prefer 100 kHz initially; 400 kHz is not physically tested.

## Bare-metal architecture

1. RP2040 immutable boot ROM checks the 256-byte boot2 at flash offset zero, then executes it from SRAM.
2. Our `boot2.S` calls the documented ROM `CX` routine to configure standard serial XIP, sets VTOR and jumps to our reset handler. There is no linked SDK bootloader; the only ROM function invoked by our code is this built-in flash configuration routine.
3. `startup.S` copies initialized data into SRAM and zeros BSS; `Runtime.cpp` initializes hardware and invokes C++ static constructors before main. Interrupts remain disabled because the application uses polling. Core 1 remains parked by ROM.
4. `HardwareUtil.cpp` selects the 12 MHz crystal for reference/system/peripheral clocks, configures the watchdog microsecond tick, releases relevant peripheral resets and controls GPIO, I²C0, timer and UART directly. PLLs, USB CDC, Wi-Fi/Bluetooth and the Pico W onboard CYW43 LED are intentionally not initialized.
5. The linker lays out flash at 0x10000000 and SRAM at 0x20000000. `tools/pack.py` computes the ROM CRC and packages the flash image into standard RP2040 UF2 blocks using only Python's standard library. The ELF is patched to match the image.
6. Existing Oled, Font, IrRemote and MenuApp code provides the display, font, boot screen and menu. NEC repeat frames and extended addresses are not supported; original button mapping is retained.

## Troubleshooting

If neither OLED diagnostic displays anything, optionally connect a **3.3 V TTL** USB-to-UART adapter's RX to GP0 and GND to GND (no adapter power connection required). Use a terminal at 115200 baud, 8N1, no flow control. Reset the Pico with the serial terminal open. Expected logs:

```
Pico OS bare-metal startup
OLED ready at 0x0000003C
```

If initialization fails, the firmware retries and reports `OLED init failed; I2C abort=0x...`. A value containing bit 0 means the 7-bit address was NACKed; bit 3 indicates data NACK; zero may indicate a timeout or non-abort error. Check wiring, pull-ups, power and address. An ACK alone does not identify the controller or establish visible output. If the boot message never appears, check the serial wiring/terminal first, then investigate boot2 and clock startup using SWD if available. USB mass-storage BOOTSEL remains available because it belongs to the ROM, not this firmware. There is no USB serial port from this firmware.

## Verification

```sh
# Host-only OLED protocol test (requires ordinary host C++ compiler)
c++ -std=c++17 -Wall -Wextra -Werror -Iinclude \
    -DOLED_SPEED=100000 -DOLED_ADDRESS=0x3c -DOLED_RAM_WIDTH=132 \
    tests/oled_test.cpp src/Oled.cpp -o /tmp/pico-oled-test
/tmp/pico-oled-test
python3 tests/check_firmware.py build/os_project
```

Both full menu and diagnostic versions for both OLED controllers were built with Clang 17. All four passed checks for ROM boot checksum, vector addresses, UF2 layout, ELF load data and no dynamic segment; linker found no undefined symbols. The OLED host mock checks controller command sequences, address fallback, eight-page clearing, visible column offsets, bounds and error propagation. CRC algorithm also matched the original SDK-built image's checksum. These tests are not hardware emulation or proof of electrical behavior. The default full firmware was also built with GNU Arm GCC 16.2.0: 5,628 flash bytes, 20 bytes of static RAM (excluding stack and other runtime usage), and no unresolved symbols before the version bump. Successful physical boot and OLED output were reported on the Pico W. The alternative controller, 400 kHz I2C and comprehensive IR testing have not been separately confirmed.

## Future ideas

- More menu applications (clock, text viewer, mini games).
- Interrupt or PIO-based IR decoding (current polling can miss presses during OLED redraws).
- UART shell, optional PLL setup, and register-level networking experiments.
