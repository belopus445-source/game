#!/bin/sh
# Build on a Linux workstation with Zig 0.13 and SDL2 development headers.
set -eu
: "${SDL2_INCLUDE:=/usr/include/SDL2}"
"${ZIG:-zig}" cc -target aarch64-linux-gnu.2.17 -O2 -s -I"$SDL2_INCLUDE" src/main.c -lm -ldl -o ports/shiftlab/shiftlab
rm -f Shift-Lab-R36S.zip
(cd ports && zip -q ../Shift-Lab-R36S.zip 'Shift Lab.sh' shiftlab/shiftlab)
