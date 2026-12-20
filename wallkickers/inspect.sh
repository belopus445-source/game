#!/bin/bash
set -eu
apk=$(realpath "$1"); work=$(mktemp -d); trap 'rm -rf "$work"' EXIT; cd "$work"
echo "::notice::APK $(sha256sum "$apk" | cut -d' ' -f1)"
echo "::notice::Libraries $(unzip -Z1 "$apk" | grep '^lib/' | tr '\n' ' ' | head -c 3400)"
unzip -q "$apk" 'lib/arm64-v8a/*'
for f in lib/*/*.so; do echo "::notice::$(basename "$f"): $(readelf -d "$f" | awk '/NEEDED/{print $NF}'|xargs); $(nm -D --defined-only "$f" | awk '/Java_|ANativeActivity_onCreate|SDL_main|android_main/{print $NF}' |head -60|xargs |cut -c1-2800)"; done
echo "::notice::Assets $(unzip -Z1 "$apk" | grep '^assets/' | head -40 | xargs | cut -c1-1800)"
