#!/bin/bash
cd "$(dirname "$0")/shiftlab" || exit 1
for controlfolder in /opt/system/Tools/PortMaster /opt/tools/PortMaster /roms/ports/PortMaster /roms2/ports/PortMaster; do
 if [[ -f "$controlfolder/control.txt" ]]; then
  source "$controlfolder/control.txt"
  if declare -F get_controls >/dev/null; then get_controls; fi
  if [[ -n "$sdl_controllerconfig" ]]; then export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"; fi
  break
 fi
done
exec python3 main.py >shiftlab.log 2>&1
