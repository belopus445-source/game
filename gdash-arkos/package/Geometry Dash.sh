#!/bin/bash
set -e
base=$(cd "$(dirname "$0")/gdash" && pwd)
exec >"$base/port.log" 2>&1
for controlfolder in /opt/system/Tools/PortMaster /opt/tools/PortMaster /roms/ports/PortMaster /roms2/ports/PortMaster; do
 if [[ -f "$controlfolder/control.txt" ]]; then
   source "$controlfolder/control.txt"
   if declare -F get_controls >/dev/null; then get_controls; fi
   if [[ -n ${sdl_controllerconfig:-} ]]; then export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"; fi
   break
 fi
done
cd "$base"
if [[ ! -f data/.complete ]]; then
 shopt -s nullglob
 apks=(*.apk); [[ ${#apks[@]} == 1 ]] || { echo 'Place exactly one supported Geometry Dash APK in ports/gdash'; exit 1; }
 digest=$(sha256sum -- "${apks[0]}"); [[ ${digest%% *} == 38aaddee19729e64f49b30e2c5fb7ce2846bd00b941f1acc79886372e262524b ]] || { echo 'Unsupported APK: expected the tested arm64 2.2.145 build.'; exit 1; }
 stage=$(mktemp -d "$base/.import.XXXXXX"); trap 'rm -rf -- "$stage"' EXIT
 unzip -q "${apks[0]}" 'assets/*' -d "$stage"
 unzip -jq "${apks[0]}" 'lib/arm64-v8a/libcocos2dcpp.so' 'lib/arm64-v8a/libfmod.so' -d "$stage"
 touch "$stage/.complete"; mv -T "$stage" data; trap - EXIT
fi
chmod +x gd-load
exec ./gd-load --play "$base/data"
