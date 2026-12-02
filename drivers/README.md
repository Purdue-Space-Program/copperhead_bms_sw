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

## ADBMS1818 (`drivers/adbms1818/`)

Reads the 18 cell voltages and 3 thermistors from the ADBMS1818 over SPI1, and
controls cell balancing. Design:
`documentation/adbms1818_and_current_sense_drivers.md`.

### Layers

| Layer | Files | Built for |
| --- | --- | --- |
| Core (no HAL) | `adbms1818_types`, `_registers`, `_limits`, `_pec`, `_codec`, `_ntc_table`, `_ntc`, `_freshness`, `_port`, `_device` | every target (`adbms1818_core`) |
| STM32 port | `adbms1818_stm32_port` | STM32 only |
| Public API | `adbms1818.hpp` / `.cpp` | STM32 only |

* `Adbms1818Port` is the only boundary between the chip logic and the
  hardware. `Stm32Adbms1818Port` implements it with `board::spi1()`, a
  software chip-select on PA4, a busy-wait `delayUs` and `vTaskDelay`. A fake
  port lets the device sequencing run on a PC.
* `Adbms1818Device::runCycle` does one measurement cycle:
  1. wakes the chip;
  2. checks for a chip reset (REFON in CFGA);
  3. writes and verifies the configuration;
  4. clears the result registers;
  5. starts ADCV, then ADAX;
  6. reads the 8 groups.

  A failed group keeps its last good values and is marked with its `Status`.
* Tasks include only `adbms1818.hpp`.

### Rules for callers

* Only one task may call the hardware functions: `init`, `measure`,
  `setBalanceMask`, `inhibitBalancing` and `clearInhibit`. That task is the one
  that called `init()`. A call from any other task raises
  `fault::Reason::WrongCaller`, which resets the MCU.
* `init()` must run after the scheduler has started.
* `measure()` must run at least once every 1000 ms. The chip's watchdog resets
  its configuration 1.8 s after the last valid command. The driver detects
  that reset on the next cycle, counts it in `Health.chipResets`, and rewrites
  the configuration.
* Any task may call `lastMeasurement`, `lastHealth` and `inhibitReason`. They
  copy the data inside a short critical section.
* Check `isFresh` or `isFaulted` from `adbms1818_freshness.hpp` before acting
  on a group's values. A group is faulted after 3 failed cycles in a row, or
  when the measurement is more than 2500 ms old.

### Balancing

* Balancing starts inhibited (`InhibitReason::Boot`). `setBalanceMask` returns
  `Inhibited` until `clearInhibit()` has run a clean cycle with every
  discharge bit read back as 0.
* `inhibitBalancing(reason)` turns every discharge bit off and keeps them off
  in every later configuration write until `clearInhibit()`.
* The discharge timer is fixed at DCTO = 0 (and DTMEN = 0). DTEN is tied high
  on the board, so a non-zero DCTO would keep balancing running for up to
  120 minutes after the MCU stops. With DCTO = 0, the chip's watchdog turns
  every discharge switch off within about 2 s of the last valid command. A
  hung or reset MCU cannot leave a cell discharging.

### Placeholders to replace before use on a pack

* `adbms1818_limits.hpp`: the VUV/VOV limits.
* `adbms1818_ntc_table.hpp`: `kNtcTablePlaceholder`, the table that maps the
  thermistor voltage ratio to temperature. It must match the fitted NTC and
  divider.

## INA280 (`drivers/ina280/`)

Reads pack current from the INA280 output (`Curr_Out`, PA8, ADC1 IN8).

| Layer | Files | Built for |
| --- | --- | --- |
| Core (no HAL) | `ina280_types`, `ina280_calibration`, `ina280_scale` | every target (`ina280_core`) |
| Public API | `ina280.hpp` / `.cpp` | STM32 only |

* `read()`:
  * averages 8 conversions of VREFINT and 8 of IN8;
  * works out the real VDDA from the factory VREFINT calibration;
  * converts the counts to mA.

  A VDDA outside 3000–3600 mV returns `Implausible`.
* The ADBMS1818 single-caller rule also applies to `init()` and `read()`.
  Other tasks call `lastReading()`, which returns the last good reading. Judge
  its age from `tick`.
* **One direction only.** The INA280 has no REF pin, so its output can't go
  below 0 V. Current in the other direction (expected to be charging) reads
  about 0 mA. `saturated` is set at or above 4090 counts.
* **Placeholders:** `ina280_calibration.hpp` holds the following values, none
  of them confirmed against the board:
  * gain: 20 V/V, assuming the A1 variant;
  * shunt: 500 µΩ, assuming R20 and R21 are in parallel;
  * offset: 0 counts.
