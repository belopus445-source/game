#!/bin/bash
set -eu
base=$(cd "$(dirname "$0")/wallkickers" && pwd)
exec >"$base/port.log" 2>&1
for cfg in /opt/system/Tools/PortMaster/control.txt /opt/tools/PortMaster/control.txt /roms/ports/PortMaster/control.txt /roms2/ports/PortMaster/control.txt; do
 if [[ -f $cfg ]]; then set +u; source "$cfg"; if declare -F get_controls >/dev/null; then get_controls; fi; export SDL_GAMECONTROLLERCONFIG="${sdl_controllerconfig:-${SDL_GAMECONTROLLERCONFIG:-}}"; set -u; break; fi
done
cd "$base"
if [[ ! -d data ]]; then
 shopt -s nullglob; apk=(*.apk); [[ ${#apk[@]} == 1 ]] || { echo 'Place the Wall Kickers APK in ports/wallkickers'; exit 1; }
 echo "ad3d12fa86766f493deb68538396aca8d7b1f149d69928089963016abb8ae948  ${apk[0]}" | sha256sum -c
 tmp=$(mktemp -d "$base/.import.XXXXXX"); trap 'rm -rf "$tmp"' EXIT
 unzip -jq "${apk[0]}" lib/arm64-v8a/libKumoGame.so -d "$tmp"; unzip -q "${apk[0]}" 'assets/*' -d "$tmp"
 (cd "$tmp/assets" && zip -0qr ../game.apk .); rm -rf "$tmp/assets"; mv -T "$tmp" data
fi
chmod +x wk-load; exec ./wk-load --wall-play "$base/data"
