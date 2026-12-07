#!/bin/sh
set -eu

image=${1:?usage: provision_bc840.sh build/zephyr/zephyr.hex}
command -v nrfjprog >/dev/null
test -f "$image"

# Factory/recovery programming over the PCB's J4 SWD pads.
nrfjprog --family NRF52 --recover
nrfjprog --family NRF52 --program "$image" --verify
# UICR.REGOUT0 VOUT=4 selects 3.0 V. PSELRESET[0:1]=P0.18.
nrfjprog --family NRF52 --memwr 0x10001304 --val 0xFFFFFFFC
nrfjprog --family NRF52 --memwr 0x10001200 --val 0x00000012
nrfjprog --family NRF52 --memwr 0x10001204 --val 0x00000012
nrfjprog --family NRF52 --reset

test "$(nrfjprog --family NRF52 --memrd 0x10001304 --n 4 | awk '/10001304/ {print $2}')" = FFFFFFFC
test "$(nrfjprog --family NRF52 --memrd 0x10001200 --n 4 | awk '/10001200/ {print $2}')" = 00000012
test "$(nrfjprog --family NRF52 --memrd 0x10001204 --n 4 | awk '/10001204/ {print $2}')" = 00000012
