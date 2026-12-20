#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
for entry in 'Mesh Workshop' 'Motion Lab'; do
 slug=${entry// /}; slug=${slug,,}; model=0; [[ $slug != meshworkshop ]] || model=1
 mkdir -p "ports/$slug"
 "${ZIG:-zig}" cc -target aarch64-linux-gnu.2.17 -O2 -s -DMODEL=$model -I"${SDL2_INCLUDE:-/usr/include/SDL2}" studio/main.c -ldl -lm -o "ports/$slug/$slug"
 sed "s/shiftlab/$slug/g" 'ports/Shift Lab.sh' > "ports/$entry.sh"; chmod +x "ports/$entry.sh"
 (cd ports && zip -q "../$slug-R36S.zip" "$entry.sh" "$slug/$slug")
done
