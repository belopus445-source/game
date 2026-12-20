#!/bin/bash
set -eu
here=$(cd "$(dirname "$0")" && pwd); bin=$(realpath "$1"); out=$(realpath -m "$2"); deps=$(realpath "$3")
stage=$(mktemp -d); trap 'rm -rf "$stage"' EXIT
mkdir -p "$stage/gdash/licenses"; cp "$here/package/Geometry Dash.sh" "$stage/"; cp "$here/package/README.txt" "$stage/gdash/"; install -m 755 "$bin" "$stage/gdash/gd-load"
for proj in logger androidlink gdnx bionicshim; do
 source="$deps/$proj-src"; target="$stage/gdash/licenses/$proj"; mkdir -p "$target"
 git -C "$source" remote get-url origin > "$target/source.txt"; git -C "$source" rev-parse HEAD >> "$target/source.txt"
 find "$source" -maxdepth 1 -type f \( -iname 'license*' -o -iname 'notice*' -o -iname 'copying*' \) -exec cp '{}' "$target" \;
done
for lib in libc linker libdl; do cp "$deps/androidlink-src/bionic/$lib/NOTICE" "$stage/gdash/licenses/android-$lib.txt"; done
cp "$deps/androidlink-src/core/NOTICE" "$stage/gdash/licenses/android-core.txt"
(cd "$stage" && zip -qr "$out" .)
