#!/bin/bash
shiftlab_dir="$(cd "$(dirname "$0")/shiftlab" && pwd)" || exit 1
for controlfolder in /opt/system/Tools/PortMaster /opt/tools/PortMaster /roms/ports/PortMaster /roms2/ports/PortMaster; do
 if [[ -f "$controlfolder/control.txt" ]]; then
  source "$controlfolder/control.txt"
  if declare -F get_controls >/dev/null; then get_controls; fi
  if [[ -n "$sdl_controllerconfig" ]]; then export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"; fi
  break
 fi
done
cd "$shiftlab_dir" || exit 1
exec >shiftlab.log 2>&1
[[ -x ./shiftlab ]] || chmod +x ./shiftlab || exit 1
exec ./shiftlab
