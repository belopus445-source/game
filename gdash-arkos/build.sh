#!/bin/bash
# Build only the platform modules already ported, not a dummy game launcher.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
out=${OUT:-"$here/../build/gdash-arkos"}; mkdir -p "$out"; out=$(cd "$out" && pwd)
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
rev=e9340f8a5c42064deecb53285e5a5f661a013218
if [[ -n ${GDASH_SRC:-} ]]; then git -C "$GDASH_SRC" archive "$rev" | tar -x -C "$tmp"; else
 git -C "$tmp" init -q; git -C "$tmp" fetch -q --depth 1 https://github.com/NaGaa95/gdash_nx "$rev"; git -C "$tmp" checkout -q --detach FETCH_HEAD
fi
cd "$tmp"; git apply "$here/linux.patch"
cc=${ZIG:-zig}; flags=(-target aarch64-linux-gnu.2.17 -O2 -I"${SDL2_INCLUDE:-/usr/include/SDL2}")
for unit in audio config paths prefs save_manager; do "$cc" cc "${flags[@]}" -c source/$unit.c -o "$unit.o"; done
"$cc" ar rcs "$out/libgdash-platform.a" *.o
cc -Isource "$here/test.c" source/{config,paths,prefs,save_manager}.c -o "$tmp/test"
LANG=ru_RU.UTF-8 "$tmp/test"
