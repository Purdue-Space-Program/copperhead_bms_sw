# Drivers

This directory contains code that interfaces with hardware outside of our 
microcontroller. Will use the HAL.

## Adding a driver

`drivers/CMakeLists.txt` has two functions:

* `add_core_library(<name> <dir> <sources...>)` is for code that doesn't touch
  the hardware: checksums, frame encoding, lookup tables, device logic. It is
  built on every target, including Native, and links only `etl`. Don't include
  HAL, CMSIS or FreeRTOS headers in these sources, so they can be unit-tested
  on a PC later.
* `add_driver(<name> <sources...>)` is for STM32-only code. It links `etl`,
  `stm_hal`, `cmsis`, `freertos_kernel` and `platform`. Call it inside
  `if(NOT "${TARGET}" STREQUAL "Native")`.

Source paths are relative to the driver's directory.

Drivers don't configure MCU peripherals. They get the configured handles from
`platform` (`board::spi1()`, `board::adc1()`), and report fatal errors through
`fault::raise()`. See `platform/README.md`.
