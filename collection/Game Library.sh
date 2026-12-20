#!/bin/bash
# Keep working directories (and saves) alongside the original installs.
base=$(cd -- "$(dirname -- "$0")" && pwd) || exit 1
exec >>"$base/GameShelf/launcher.log" 2>&1
for cfg in /opt/system/Tools/PortMaster/control.txt /opt/tools/PortMaster/control.txt /roms/ports/PortMaster/control.txt /roms2/ports/PortMaster/control.txt; do
 if [[ -f $cfg ]]; then source "$cfg"; if declare -F get_controls >/dev/null; then get_controls; fi; [[ -z ${sdl_controllerconfig:-} ]] || export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"; break; fi
done
apps=(gdash/gd-load wallkickers/wk-load meshworkshop/meshworkshop motionlab/motionlab pocketmesh/pocketmesh brickrun/brickrun)
while :; do
 cd "$base/GameShelf" || exit 1
 chmod +x ./library || exit 1
 R36S_COLLECTION=1 ./library; rc=$?
 ((rc>=40 && rc<46)) || exit "$rc"
 app=${apps[rc-40]}; cd "$base/${app%/*}" || exit 1
 bin=./${app##*/}; chmod +x "$bin" || exit 1
 case $rc in
  40) "$bin" --play "$PWD/data" >port.log 2>&1;;
  41) "$bin" --wall-play "$PWD/data" >port.log 2>&1;;
  *) "$bin" >port.log 2>&1;;
 esac
done
