# ADBMS1818 and INA280 test cases

These are the specification for the Native unit tests. They run against the
core libraries (`adbms1818_core`, `ina280_core`). The device and freshness
tests also use a fake `Adbms1818Port` that models the chip's registers.

## Encoding and decoding

| # | Input | Expected |
| --- | --- | --- |
| 1 | `pec15({0x00, 0x01}, 2)` | `0x3D6E` |
| 2 | `pec15` of the RDCFGA command bytes `{0x00, 0x02}` | `0x2B0A` |
| 3 | `adcvCode()` (MD = 10, DCP = 0, CH = 0) | `0x360` |
| 4 | `buildConfig(0, ...)` | CFGAR0 = `0xFC` (GPIO1-5 = 1, REFON = 1) |
| 5 | `buildConfig` with DCC13-16 set | CFGBR0 bits 4-7 set, GPIO6-9 bits still 1 |
| 6 | `buildConfig` with DCC17 and DCC18 set | CFGBR1 bits 0 and 1 set |
| 7 | `buildConfig(0x3FFFF)`, then `extractDccMask` | `0x3FFFF` |
| 8 | Cell code `0x80E8` | 33000 (3.3 V in 100 µV units) |
| 9 | A group frame with a good PEC and every value `0xFFFF` | `Stale` |
| 10 | A group frame of all `0xFF` bytes | `NoResponse` |
| 11 | A good group frame with one PEC bit flipped | `PecMismatch` |
| 12 | `vuvCode(2500)` | 1561 |
| 13 | `vovCode(4200)` | 2625 |

## NTC lookup

| # | Input (`gpio`, `ref`) | Expected |
| --- | --- | --- |
| 14 | `(8857, 10000)`, the cold end of the table | valid, -200 (-20.0 °C) |
| 15 | `(1425, 10000)`, the hot end of the table | valid, 800 (80.0 °C) |
| 16 | `(9000, 10000)`, just past the cold end | `valid = false` |
| 17 | `(1000, 10000)`, just past the hot end | `valid = false` |
| 18 | `(5000, 0)`, reference of 0 | `valid = false` |
| 19 | `(5000, 10000)`, a ratio of 0.5 | valid, 250 (25.0 °C) |

## Freshness (fake port)

| # | Setup | Expected |
| --- | --- | --- |
| F1 | The fake drops ADCV, so the cell registers still hold `0xFFFF` after CLRCELL | Cell groups `Stale`; `lastGoodSeq` unchanged; the stored cell values are the previous good ones |
| F2 | The fake answers every byte with `0xFF` | Every group `NoResponse` |
| F2b | The fake flips one PEC bit on RDCVB | CVB `PecMismatch` |
| F3 | CFGA reads REFON = 0 with a good PEC | Wait is `kAdcvWaitAfterResetMs` (7 ms); `chipResets` + 1; the next cycle waits `kAdcvWaitMs` (3 ms) |
| F3b | The CFGA read has a bad PEC | Wait is 7 ms; `cfgReadPecErrors` + 1; `chipResets` unchanged |
| F4 | Run good cycles and failed cycles | `seq` goes up by 1 on every cycle, including failed ones |
| F5a | `tick = 0xFFFFFF00`, `now = 0x00000010` | `ageMs` = `0x110` |
| F5b | `seq = 2`, `lastGoodSeq = 0xFFFF` | `failuresInARow` = 3 |
| F6a | Three `Stale` cycles in a row | `isFaulted` true |
| F6b | Two `Stale` cycles, then one `Ok` | `isFaulted` false |
| F7 | A measurement whose `tick` is 2501 ms old | `isFaulted` true for every group; at 2500 ms, false |
| F8 | Straight after `resetFreshness`, before any good read | Every group faulted |
| F9 | A group fails for 70,000 cycles in a row | Faulted on every cycle, through the `lastGoodSeq` clamp |
| F10 | Any cycle | A wake (chip-select low, high, then 500 µs) comes before ADAX and before the first group read |
| F11 | AUXA or AUXB not `Ok` | Every NTC `valid = false` |
| F12 | A good cycle with REF2 = 30000 and GPIO1-3 = 15000 | `ref2_100uV` = 30000; every NTC valid at 25.0 °C |

## INA280 scaling

Calibration: gain 20 V/V, shunt 500 µΩ, offset 0, VDDA 3276 mV.

| # | Input | Expected |
| --- | --- | --- |
| I1 | `countsToMilliAmps(0, 3276)` | 0 mA |
| I2 | `countsToMilliAmps(2048, 3276)`, mid-scale | 163840 mA |
| I3 | `countsToMilliAmps(4095, 3276)`, full scale | 327600 mA |
| I4 | `isSaturated(4089)` / `isSaturated(4090)` | false / true |
