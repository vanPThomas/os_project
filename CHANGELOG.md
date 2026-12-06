# Changelog

All notable changes to this project will be documented in this file.

## [0.4.0] - 2026-12-06

First fully SDK-independent bare-metal release.

### Added
- Custom second-stage bootloader, ARM startup code, linker script and minimal C++ runtime.
- Standalone CMake build with GNU Arm Embedded or Clang/LLD and local Python UF2 generation.
- Separate SH1106 and SSD1306 initialization, OLED-only diagnostics, I2C address fallback and optional UART logs.
- Host-side OLED protocol tests and firmware image validation.

### Changed
- Removed the remaining Pico SDK dependencies; firmware links without libc, libstdc++ or compiler runtime libraries.
- Configure clocks directly using the 12 MHz crystal; default I2C speed is 100 kHz.
- Preserve the existing menu, font and NEC remote mapping; replace snprintf with local number formatting.

### Fixed
- Correct RP2040 GPIO, timer and I2C register addresses, reset masks and interrupt handling.
- Add bounded I2C and IR waits, failed-transaction recovery and correct OLED column addressing.
- Fix contrast overflow and live display updates.
- Explicitly read I2C read-to-clear registers for GCC compatibility.

### Verified
- All four controller/menu/diagnostic combinations built with Clang 17; firmware structure and host OLED tests passed.
- Default full firmware built with GNU Arm GCC 16.2.0 and had no unresolved symbols (5,628 flash bytes before the release version bump).
- Successful physical boot and OLED output reported on the Pico W with the default firmware. Alternative controller, 400 kHz I2C and comprehensive IR testing are not separately confirmed.

---

## [0.3.2] - 2026-03-06
### Changed
- Removed all pico-SDK functions from IrRemote, replacing them by custom baremetal functions

---

## [0.3.1] - 2026-03-04
### Added
- Added a `Hardwareutil.cpp` class and moved all baremetal functions there

---

## [0.3.0] - 2026-03-02
### Changed
- Created custom baremetal my_sleep_ms and get_current_us functions to reduce pico-sdk reliance. 

---

## [0.2.2] - 2026-03-01
### Fixed
- Fixed a critical bug in the constructor of MenuApp

---

## [0.2.1] - 2026-02-26
### Changed
- Basic code refactoring for more readable code

---

## [0.2.0] - 2026-02-25
### Changed
- Created seperate MenuApp class to put main logic in

---

## [0.1.6] - 2026-02-17
### Changed
- Refactoring for more readable code

---

## [0.1.5] - 2026-02-02 
### Added
- Add uptime display on Option 2 (seconds/minutes since boot)
- Add contrast control submenu (Option 3) with live up/down adjustment

---

## [0.1.4] - 2026-02-01
### Added
- added custom lower case letters

---

## [0.1.3] - 2026-01-31
### Changed
-Basic code cleanup

---

## [0.1.2] - 2026-01-24
### Added
- Added a basic menu controlled with a remote through IR sensor.

---

## [0.1.1] - 2026-01-23
### Changed
- Improved Oled drivers for more compatibility

---

## [0.1.0] - 2026-01-21

Initial public release

- Working OLED text output
- IR button recognition
- Basic boot screen and interaction loop

## Historical pre-release notes

### Added
- Initial boot animation with "Booting..." dots
- SH1106/SSD1306 compatible OLED driver (I²C, page addressing mode)
- Custom 6×8 bitmap font with basic ASCII + symbols
- Polling-based NEC IR remote decoder (GP15)
- IrRemote class with button enum mapping for common 21-key remotes
- Button press detection → friendly name display on OLED
- Cleaned-up code structure (Oled, Font, IrRemote classes)

### Changed
- Relaxed NEC timing tolerances for better reliability with cheap remotes
- Removed most debug printf() calls from IR decoder

### Fixed
- GPIO pull-up for IR receiver to prevent stuck-low state
- Column offset and addressing for SH1106 displays (+2 column shift)
