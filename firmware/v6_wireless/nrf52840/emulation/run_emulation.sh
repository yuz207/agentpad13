#!/bin/sh
set -eu

here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
: "${ZEPHYR_BASE:?set ZEPHYR_BASE to the pinned Zephyr tree}"
: "${GNUARMEMB_TOOLCHAIN_PATH:?set GNUARMEMB_TOOLCHAIN_PATH to Arm GNU root}"
command -v qemu-system-arm >/dev/null
command -v python3 >/dev/null

ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb \
python3 "$ZEPHYR_BASE/scripts/twister" \
  -T "$here" \
  -p qemu_cortex_m3 \
  --outdir "$here/build" \
  --clobber-output \
  --inline-logs
