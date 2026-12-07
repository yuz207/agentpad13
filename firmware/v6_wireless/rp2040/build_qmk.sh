#!/bin/sh
set -eu

here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
repo=$(CDPATH= cd -- "$here/../../.." && pwd)
qmk_home=${QMK_HOME:?set QMK_HOME to a vial-qmk checkout at commit 00fc4627cd038ac9b7e9b8bf2b40b50e9e88aecb}
# The keyboard tree to build on. Defaults to this repository's current tree;
# see ../BUILD.md for building on the v5.8 tree the published UF2s used.
keyboard_src=${LOUDEST_MICRO_DIR:-$repo/firmware/loudest_micro}
toolchain_root=${ARM_GNU_15_2_ROOT:?set ARM_GNU_15_2_ROOT to the extracted official Arm GNU Toolchain 15.2.Rel1 root}
keyboard="$qmk_home/keyboards/loudest_micro"
backup="$qmk_home/keyboards/.loudest_micro.v6-backup.$$"
host_source="$qmk_home/tmk_core/protocol/host.c"
host_backup="$qmk_home/tmk_core/protocol/.host.c.v6-backup.$$"
via_c="$qmk_home/quantum/via.c"
via_h="$qmk_home/quantum/via.h"
via_c_backup="$qmk_home/quantum/.via.c.v6-backup.$$"
via_h_backup="$qmk_home/quantum/.via.h.v6-backup.$$"
via_patch="$repo/firmware/patches/0001-via-command-kb-backport.patch"
out="$here/build"

test -f "$qmk_home/Makefile"
test -f "$keyboard_src/keyboard.json"
test "$(git -C "$qmk_home" rev-parse HEAD)" = 00fc4627cd038ac9b7e9b8bf2b40b50e9e88aecb
test -x "$toolchain_root/bin/arm-none-eabi-gcc"
export PATH="$toolchain_root/bin:$PATH"
test "$(arm-none-eabi-gcc -dumpfullversion)" = 15.2.1
arm-none-eabi-gcc --version | grep -q 'Arm GNU Toolchain 15.2.Rel1'
test -f "$via_patch"
test ! -e "$backup"
test ! -e "$host_backup"
test ! -e "$via_c_backup"
test ! -e "$via_h_backup"

restore() {
    rm -rf "$keyboard"
    if [ -d "$backup" ]; then mv "$backup" "$keyboard"; fi
    if [ -f "$host_backup" ]; then mv "$host_backup" "$host_source"; fi
    if [ -f "$via_c_backup" ]; then mv "$via_c_backup" "$via_c"; fi
    if [ -f "$via_h_backup" ]; then mv "$via_h_backup" "$via_h"; fi
}
trap restore EXIT HUP INT TERM

if [ -d "$keyboard" ]; then mv "$keyboard" "$backup"; fi
cp "$host_source" "$host_backup"
cp "$via_c" "$via_c_backup"
cp "$via_h" "$via_h_backup"

if git -C "$qmk_home" apply --check "$via_patch" 2>/dev/null; then
    git -C "$qmk_home" apply "$via_patch"
elif git -C "$qmk_home" apply --reverse --check "$via_patch" 2>/dev/null; then
    : # The pinned checkout already carries this exact backport.
else
    echo "pinned QMK tree is incompatible with the packaged VIA backport" >&2
    exit 1
fi
git -C "$qmk_home" diff -- quantum/via.c quantum/via.h > "$out.via-patch.$$"
cmp "$via_patch" "$out.via-patch.$$"
rm "$out.via-patch.$$"

cp -R "$keyboard_src" "$keyboard"
cp "$here/agentpad_v6_qmk.c" "$keyboard/agentpad_v6_qmk.c"
cp "$here/../common/agentpad_wireless.c" "$keyboard/agentpad_wireless.c"
cp "$here/../common/agentpad_wireless.h" "$keyboard/agentpad_wireless.h"
cp "$here/v6_config.h" "$keyboard/v6_config.h"

python3 - "$keyboard" <<'PY'
import json
import pathlib
import sys

root = pathlib.Path(sys.argv[1])
info = json.loads((root / "keyboard.json").read_text())
info["usb"]["max_power"] = 500
# 140 mA conservative main+OLED allowance + 24*36 mA*56/255 = 329.7 mA.
info["rgb_matrix"]["max_brightness"] = 56
(root / "keyboard.json").write_text(json.dumps(info, indent=4) + "\n")
with (root / "config.h").open("a") as f:
    f.write('\n#include "v6_config.h"\n')
with (root / "rules.mk").open("w") as f:
    f.write("I2C_DRIVER_REQUIRED = yes\n")
    f.write("SRC += agentpad_v6_qmk.c agentpad_wireless.c\n")
PY

python3 - "$host_source" <<'PY'
import pathlib
import sys

path = pathlib.Path(sys.argv[1])
text = path.read_text()
signature = "void host_joystick_send(joystick_t *joystick) {"
call = "    send_joystick(&report);"
assert text.count(signature) == 1 and text.count(call) == 1
text = text.replace(signature,
                    "void agentpad_v6_send_joystick(report_joystick_t *report);\n\n" + signature)
text = text.replace(call, "    agentpad_v6_send_joystick(&report);")
path.write_text(text)
PY

mkdir -p "$out"
make -C "$qmk_home" -j2 loudest_micro:default
cp "$qmk_home/loudest_micro_default.uf2" "$out/agentpad13-v6-default.uf2"
make -C "$qmk_home" -j2 loudest_micro:vial
cp "$qmk_home/loudest_micro_vial.uf2" "$out/agentpad13-v6-vial.uf2"
grep '^#define BUILD_ID ' "$qmk_home/.build/obj_loudest_micro_vial/src/version.h" > "$out/VIAL-BUILD-ID.txt"
shasum -a 256 "$out"/*.uf2 > "$out/SHA256SUMS"
cat "$out/SHA256SUMS"
cat "$out/VIAL-BUILD-ID.txt"
