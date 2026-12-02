#!/usr/bin/bash

set -e

STM32_Programmer_CLI -c port=SWD -ob BOR_EN=1 BORR_LEV=3 BORF_LEV=3 IWDG_SW=1 IWDG_STOP=1 IWDG_STDBY=1 NRST_MODE=3 \
  nBOOT_SEL=1 nBOOT0=1 nBOOT1=1

STM32_Programmer_CLI -c port=SWD -ob displ
