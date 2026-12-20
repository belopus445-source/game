#!/bin/bash
# Run in CI. Put only runtime resources in the downloadable offline bundle.
set -euo pipefail
root=$PWD; stage=$(mktemp -d); work=$(mktemp -d); trap 'rm -rf "$stage" "$work"' EXIT
cp 'collection/Game Library.sh' "$stage/"; mkdir "$stage/GameShelf"
cc -O2 -s -I/usr/include/SDL2 src/main.c -lm -ldl -o "$stage/GameShelf/library"
for i in meshworkshop motionlab pocketmesh brickrun; do cp -r "ports/$i" "$stage/"; done
fetch(){ curl -fLsS --retry 3 "https://github.com/belopus445-source/game/releases/download/$1/$2" -o "$work/$3"; }
fetch gd-arkos-v0.3 Geometry-Dash-ARM64.zip gd.zip
fetch wall-arkos-v0.1 Wall-Kickers-R36S.zip wk.zip
unzip -q "$work/gd.zip" 'gdash/*' -d "$stage"; unzip -q "$work/wk.zip" 'wallkickers/*' -d "$stage"
fetch ssapk jenkins-WallKickers-69.apk wk.apk
fetch gdapk APK._geometry-dash_v.2.2.145_.androidapplications.store._2.apk gd.apk
(cd "$work" && echo 'ad3d12fa86766f493deb68538396aca8d7b1f149d69928089963016abb8ae948  wk.apk
38aaddee19729e64f49b30e2c5fb7ce2846bd00b941f1acc79886372e262524b  gd.apk' | sha256sum -c)
gd=$stage/gdash/data; wk=$stage/wallkickers/data; mkdir -p "$gd" "$wk"
unzip -q "$work/gd.apk" 'assets/*' -d "$gd"; unzip -jq "$work/gd.apk" 'lib/arm64-v8a/libcocos2dcpp.so' 'lib/arm64-v8a/libfmod.so' -d "$gd"; touch "$gd/.complete"
unzip -jq "$work/wk.apk" 'lib/arm64-v8a/libKumoGame.so' -d "$wk"; unzip -q "$work/wk.apk" 'assets/*' -d "$work"; (cd "$work/assets" && zip -q0r "$wk/game.apk" .)
test -s "$gd/assets/GJ_GameSheet.plist"; unzip -Z1 "$wk/game.apk" > "$work/files"; grep -Fxq Media/Shaders/Blit.shader "$work/files"
for b in GameShelf/library gdash/gd-load wallkickers/wk-load meshworkshop/meshworkshop motionlab/motionlab pocketmesh/pocketmesh brickrun/brickrun; do readelf -h "$stage/$b" | grep -q AArch64; done
(cd "$stage" && zip -q -1 -r "$root/Game-Library-Tools.zip" .); unzip -tq Game-Library-Tools.zip
# Actions wraps the uploaded files in its own ZIP. Upload the contents, not a ZIP-in-ZIP.
mkdir "$root/build/collection" -p
unzip -qo Game-Library-Tools.zip -d "$root/build/collection"
