# HAL

Stands for "hardware abstraction layer". This directory contains code that will
interface with various peripherals from our microcontroller. We will be using
the manufacturer provided HAL until our in-house solution is feature-complete.
Will use CMSIS.

## Local changes to vendor files

Two vendor files in `startup/stm32c031/` are edited for the fault path. Reapply
these after updating them from ST:

* `STM32C031K6X6_FLASH.ld`:
  * `_Min_Heap_Size` is `0x0`. There is no `malloc`.
  * A `.noinit (NOLOAD)` section follows `.bss`, before `._user_heap_stack`. It
    holds the fault record, which must survive a reset.
* `startup_stm32c031xx.s`: `Default_Handler` branches to `fault_unexpectedIrq`
  (`ldr r0, =fault_unexpectedIrq` then `bx r0`) instead of looping forever.
  Nothing else in the file changes.

Without these, unused interrupts hang the board instead of resetting it, and
the fault record is lost on reset.
