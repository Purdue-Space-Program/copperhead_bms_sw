# Platform

This directory contains the on-chip setup for the STM32C031: everything the
drivers and the application need from the MCU itself, but nothing that talks to
an external chip.

## What it owns

| File | Owns |
| --- | --- |
| `board.*` | 48 MHz clock, GPIO (pack-switch pins first), SPI1, ADC1 |
| `hal_timebase_tim17.c` | the HAL's 1 ms tick, on TIM17 |
| `watchdog.*` | the independent watchdog (IWDG) and task check-in |
| `fault.*` | the fault path, the boot report and the option-byte check |
| `interrupts.c` | `TIM17_IRQHandler`, `HardFault_Handler`, `NMI_Handler` |
| `platform_c.h` | C declarations for the C files and `FreeRTOSConfig.h` |

Drivers don't set up peripherals themselves. They get the handles from
`board::spi1()` and `board::adc1()`, so every clock-dependent setting lives in
`board.hpp` next to its `static_assert`.

## Build

`platform` is an OBJECT library, built only when `TARGET` is not `Native`. It
sits below the drivers and the application: both link it, and it links only
`stm_hal`, `cmsis`, `freertos_kernel` and `etl`.

It must stay an OBJECT library. `interrupts.c` and `hal_timebase_tim17.c` only
replace weak symbols, and the linker never pulls a member out of a static
library to replace a weak symbol. As a static library those files would be
dropped, and the board would run the vendor defaults instead.

## Boot order

`main()` runs these steps before the scheduler starts:

1. `fault::captureBootReport()`: read and clear the reset flags, copy any fault
   record from the previous run into the boot report, paint the MSP stack.
2. `HAL_Init()`: this starts the TIM17 tick.
3. `watchdog::start()`: freeze the IWDG under the debugger, then start it
   (about 250 ms).
4. `board::clockInit()`, then `watchdog::kick()`.
5. `board::gpioInit()`, then `watchdog::kick()`. The pack-switch pins (PA9,
   PA10) are driven low before any other pin is set.
6. `board::spi1Init()`, then `watchdog::kick()`.
7. `board::adc1Init()`, then `watchdog::kick()`.
8. `fault::checkOptionBytes()`.
9. Create the FSM task, then `vTaskStartScheduler()`.

Any setup call that fails goes to `fault::raise(Reason::BringUpFailed, step)`.

## Watchdog

Each task calls `watchdog::checkIn()` once per loop. The FSM calls
`watchdog::serviceIfAllAlive()` once per loop, which reloads the IWDG only if
every task checked in within the last 150 ms (`kCheckInDeadlineMs`). If any
task stops checking in, the IWDG resets the MCU about 225-275 ms after the last
reload.

## Fault path

`fault::raise()` disables interrupts, drives the pack-switch pins low, writes a
record (reason, detail, PC, LR, xPSR, CRC) to the `.noinit` RAM section and
resets the MCU. HardFault, NMI, unused interrupts, `configASSERT`, stack
overflow, `__cxa_pure_virtual` and failed bring-up steps all end here.

After the reset, `fault::bootReport()` holds the reset cause, the fault record
if there was one, and the option-byte check result. It is filled in before the
scheduler starts and never changes, so any task can read it without a lock.

## Rules for the FSM work

These are set by the platform design but not implemented yet:

* The FSM priority must not be raised above Telem's or Command's while any task
  loop doesn't block. If it were, the lower-priority tasks would never run,
  never check in, and the board would reset forever.
* The FSM must not leave SAFE while `fault::bootReport().optionBytesOk` is
  false.
* The rapid-reset latch (staying in SAFE after repeated fast resets) is still
  to be designed.

## Option bytes

The firmware only reads the option bytes. `tools/program_option_bytes.sh` sets
them with `STM32_Programmer_CLI`, once per board.

## Bench hooks

`applications/src/bench.cpp` holds test-only hooks for the bench checks,
selected with `-DPLATFORM_BENCH=<n>` at configure time. Normal builds and CI
never set it.
