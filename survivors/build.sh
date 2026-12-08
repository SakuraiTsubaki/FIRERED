#!/bin/sh
set -eu
cd "$(dirname "$0")"
clang --target=arm-none-eabi -mcpu=arm7tdmi -marm -c boot.s -o boot.o
clang --target=arm-none-eabi -mcpu=arm7tdmi -mthumb -Oz -ffreestanding -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables -Wall -Wextra -c game.c -o game.o
ld.lld -T link.ld boot.o game.o -o survivors.elf --Map=survivors.map
llvm-objcopy -O binary survivors.elf survivors.bin
python3 patch.py build "$1" survivors.bin "${2:-survivors.bps}"
