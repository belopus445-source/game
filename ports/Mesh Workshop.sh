#!/bin/bash
meshworkshop_dir="$(cd "$(dirname "$0")/meshworkshop" && pwd)" || exit 1
for controlfolder in /opt/system/Tools/PortMaster /opt/tools/PortMaster /roms/ports/PortMaster /roms2/ports/PortMaster; do
 if [[ -f "$controlfolder/control.txt" ]]; then
  source "$controlfolder/control.txt"
  if declare -F get_controls >/dev/null; then get_controls; fi
  if [[ -n "$sdl_controllerconfig" ]]; then export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"; fi
  break
 fi
done
cd "$meshworkshop_dir" || exit 1
exec >meshworkshop.log 2>&1
[[ -x ./meshworkshop ]] || chmod +x ./meshworkshop || exit 1
exec ./meshworkshop
