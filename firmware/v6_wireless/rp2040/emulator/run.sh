#!/bin/sh
# Run the v6 transport referee on RP2040 UF2s. With no arguments it checks the
# two published v6 UF2s; pass paths to check your own builds instead.
set -eu

here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
repo=$(CDPATH= cd -- "$here/../../../.." && pwd)
if [ "$#" -eq 0 ]; then
  set -- "$repo/release/hardware/v6_wireless/firmware/agentpad13_v6_wireless_reference.uf2" \
         "$repo/release/hardware/v6_wireless/firmware/agentpad13_v6_wireless.uf2"
fi

for uf2 in "$@"; do
  node "$here/transport.cjs" "$uf2" --scenario=usb-then-base
  node "$here/transport.cjs" "$uf2" --scenario=base-then-usb
done
