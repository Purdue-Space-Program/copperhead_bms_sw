#!/usr/bin/bash

rm -rf build/

cmake -B build -G Ninja -DTARGET=$1

EXTRA_ARGS=()

# The ARM system headers are only for the cross target. Native lints against
# the host headers.
if [[ "$1" != "Native" ]]; then
  GCC_VER=$(arm-none-eabi-gcc -dumpversion)
  EXTRA_ARGS+=(
    -extra-arg=-isystem/usr/lib/arm-none-eabi/include
    -extra-arg=-isystem/usr/lib/gcc/arm-none-eabi/$GCC_VER/include
    -extra-arg=-isystem/usr/lib/gcc/arm-none-eabi/$GCC_VER/include-fixed
    -extra-arg=-isystem/usr/lib/arm-none-eabi/include/c++/$GCC_VER
    -extra-arg=-isystem/usr/lib/arm-none-eabi/include/c++/$GCC_VER/arm-none-eabi
    -extra-arg=-isystem/usr/lib/arm-none-eabi/include/c++/$GCC_VER/backward
  )
fi

run-clang-tidy -p build "${EXTRA_ARGS[@]}" applications/ drivers/ platform/
