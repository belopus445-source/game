#!/bin/bash
# Read-only hardware inventory for ArkOS. No sudo, scan, SSIDs or MACs.
shopt -s nullglob
cd -- "$(dirname -- "$0")" || exit 1
report=wifi-usb-report.txt
value(){ local v; if IFS= read -r v < "$1" 2>/dev/null; then printf '%s' "${v//[[:cntrl:]]/ }"; fi; }
{
 echo 'ArkOS / USB Wi-Fi check'; date; printf 'Kernel: '; uname -r
 echo; echo 'Wireless interfaces:'; found=0
 for n in /sys/class/net/*; do
  [[ -d $n/wireless || -e $n/phy80211 ]] || continue
  found=1; dev=$(readlink -f "$n/device"); driver=$(readlink -f "$n/device/driver"); echo "  ${n##*/}  driver=${driver##*/}"
  while [[ -n $dev && $dev != / ]]; do
   if [[ -r $dev/idVendor && -r $dev/idProduct ]]; then echo "    USB $(value "$dev/idVendor"):$(value "$dev/idProduct")"; break; fi
   dev=${dev%/*}
  done
 done
 ((found)) || echo '  No wireless network interface registered.'
 echo; echo 'USB devices (non-hubs; not necessarily Wi-Fi):'; count=0
 for d in /sys/bus/usb/devices/*; do
  [[ -r $d/idVendor && -r $d/idProduct ]] || continue
  [[ $(value "$d/bDeviceClass") == 09 ]] && continue
  count=$((count+1)); product=''; [[ ! -r $d/product ]] || product=$(value "$d/product")
  echo "  ${d##*/}  $(value "$d/idVendor"):$(value "$d/idProduct")  $product"
  for intf in "$d":*; do
   if [[ -L $intf/driver ]]; then driver=$(readlink "$intf/driver"); echo "    interface ${intf##*:}: ${driver##*/}"; fi
  done
 done
 ((count)) || echo '  None detected.'
 echo; echo 'Tip: run once unplugged and once with the adapter in the OTG port.'
} > "$report" || exit 1
cat "$report"
if command -v dialog >/dev/null && [[ -t 0 && -t 1 ]]; then dialog --title 'USB Wi-Fi / saved to ports/wifi-usb-report.txt' --textbox "$report" 20 62; fi
