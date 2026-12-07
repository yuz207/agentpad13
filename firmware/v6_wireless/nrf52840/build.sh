#!/bin/sh
set -eu

here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
: "${ZEPHYR_BASE:?set ZEPHYR_BASE to the pinned Zephyr tree}"
: "${GNUARMEMB_TOOLCHAIN_PATH:?set GNUARMEMB_TOOLCHAIN_PATH to Arm GNU root}"
command -v west >/dev/null

ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb \
west build -d "$here/build" -b nrf52840dk/nrf52840 "$here" --pristine
shasum -a 256 "$here/build/zephyr/zephyr.hex" "$here/build/zephyr/zephyr.elf" \
  > "$here/build/SHA256SUMS"
cat "$here/build/SHA256SUMS"

