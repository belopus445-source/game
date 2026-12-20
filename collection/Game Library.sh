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
 rc=0; R36S_COLLECTION=1 ./library || rc=$?
 ((rc>=40 && rc<46)) || exit "$rc"
 app=${apps[rc-40]}; cd "$base/${app%/*}" || exit 1
 bin=./${app##*/}; chmod +x "$bin" || exit 1
 case $rc in
  40) (
   # Only change PulseAudio discovery when its default runtime is missing.
   # Keep XDG_RUNTIME_DIR unchanged: EGL/Wayland may use it too.
   if [[ -z ${PULSE_RUNTIME_PATH:-} && ! -d ${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/pulse ]]; then
    private=$(mktemp -d /tmp/gdash-pulse.XXXXXXXX) || exit 1
    export PULSE_RUNTIME_PATH="$private"
    trap 'rm -rf -- "$private"' EXIT
   fi
   for file in data/libfmod.so data/libcocos2dcpp.so data/assets/GJ_GameSheet.plist; do
    [[ -s $file ]] || { echo "Missing or empty: $file"; exit 1; }
   done
   echo "GD Tools launch: $(date); Pulse runtime: ${PULSE_RUNTIME_PATH:-default}"
   result=0; "$bin" --play "$PWD/data" || result=$?
   echo "gd-load exit status: $result"
   if ((result>=128)); then echo "Signal: $(kill -l "$((result-128))" 2>/dev/null)"; fi
   exit "$result"
  ) >port.log 2>&1 || echo "GD failed: status $?, see gdash/port.log";;
  41) "$bin" --wall-play "$PWD/data" >port.log 2>&1;;
  *) "$bin" >port.log 2>&1;;
 esac
done
