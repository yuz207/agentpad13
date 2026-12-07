#!/bin/sh
set -eu

here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
out="$here/build"
mkdir -p "$out"

cc -std=c11 -Wall -Wextra -Werror -pedantic \
  -I"$here/../common" \
  "$here/../common/agentpad_wireless.c" "$here/test_wireless.c" \
  -o "$out/test_wireless"
"$out/test_wireless"

cc -std=c11 -Wall -Wextra -Werror -pedantic \
  -I"$here/qmk_stubs" -I"$here/../common" \
  "$here/../common/agentpad_wireless.c" "$here/test_qmk_adapter.c" \
  -o "$out/test_qmk_adapter"
"$out/test_qmk_adapter"

cc -std=c11 -Wall -Wextra -Werror -pedantic \
  -I"$here/zephyr_stubs" -I"$here/../common" -I"$here/../nrf52840/src" \
  "$here/../common/agentpad_wireless.c" "$here/test_nrf_adapter.c" \
  -o "$out/test_nrf_adapter"
"$out/test_nrf_adapter"
