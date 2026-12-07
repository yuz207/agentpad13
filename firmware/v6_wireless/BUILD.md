# AgentPad13 v6 wireless firmware — build note

This is the source of the experimental v6 binaries in
[`release/hardware/v6_wireless/firmware/`](../../release/hardware/v6_wireless/firmware/).
No v6 firmware has been flashed, paired or powered on real hardware. The hardware guide is
[`release/hardware/v6_wireless/README.md`](../../release/hardware/v6_wireless/README.md).

| Folder | Contents |
|---|---|
| `common/` | The shared policy core (transport choice, charge enable, base power cut-off, battery bands) and the HID report map. Both targets link it. |
| `rp2040/` | The QMK side for the main board: `agentpad_v6_qmk.c`, `v6_config.h`, `build_qmk.sh`, and `emulator/`, the transport check |
| `nrf52840/` | The Zephyr application for the base's BC840: `src/`, `prj.conf`, the board overlay, `build.sh`, `provision_bc840.sh`, and `emulation/`, which runs the core under QEMU |
| `tests/` | Host tests of the core and both adapters, with stub QMK and Zephyr headers |

## RP2040 (QMK)

Set up vial-qmk at commit `00fc4627` with its submodules, and Arm GNU Toolchain 15.2.Rel1, as in
[`../BUILD.md`](../BUILD.md) §1–2. Then, from the repository root:

```sh
QMK_HOME=/path/to/vial-qmk \
ARM_GNU_15_2_ROOT=/path/to/arm-gnu-toolchain-15.2.rel1 \
firmware/v6_wireless/rp2040/build_qmk.sh
```

The script checks both pins, applies or verifies `../patches/0001-via-command-kb-backport.patch`,
and copies the keyboard tree into the QMK checkout with the v6 files added. In that copy it sets
USB power to 500 mA and LED brightness to 56/255. It also changes one line of
`tmk_core/protocol/host.c` so joystick reports go through the v6 transport. It builds `default`
and `vial`, then restores the checkout. Outputs land in `rp2040/build/`:

| Build output | Published as |
|---|---|
| `agentpad13-v6-vial.uf2` | `agentpad13_v6_wireless.uf2` |
| `agentpad13-v6-default.uf2` | `agentpad13_v6_wireless_reference.uf2` |

**Which keyboard tree.** By default the script builds on this repository's
`firmware/loudest_micro/`. The published UF2s were built on 2026-08-31 from a development copy of
that tree whose code is the same as the v5.8 release (tag `v5.8`); only comments differ.

**The published UF2s lack public commit `0caabba`.** That commit, from the Direct OAI work, lets
a `TP_TOG` mapped onto the touch pad through while touch is off (`keycode != TP_TOG` in
`process_record_kb`). Without it, the published UF2s swallow that press: if you map `TP_TOG` onto
the touch pad and turn touch off with it, the pad can't turn touch back on. Touch stays off until
you press `TP_TOG` on another key or replug the pad. The default and Vial keymaps keep `TP_TOG` on
layer 1's second key, so they are not affected. The only other change to `loudest_micro.c` since
`v5.8` is Direct OAI work: `0caabba`'s build guards and `51c10fb`'s restructured calibration LED
overlay. Read as code, neither changes the default or Vial builds; no build has confirmed this.
A build from `main` therefore includes the fix and will not match the published files. To
reproduce the published files instead, build on the v5.8 tree:

```sh
mkdir -p /tmp/agentpad13-v5.8
git archive v5.8 firmware/loudest_micro | tar -x -C /tmp/agentpad13-v5.8
LOUDEST_MICRO_DIR=/tmp/agentpad13-v5.8/firmware/loudest_micro \
QMK_HOME=/path/to/vial-qmk \
ARM_GNU_15_2_ROOT=/path/to/arm-gnu-toolchain-15.2.rel1 \
firmware/v6_wireless/rp2040/build_qmk.sh
```

**Not verified:** nobody has rebuilt the v6 firmware from this public repository and compared it
with the published hashes. The Vial build will not match byte for byte in any case, because Vial
picks a random `BUILD_ID` on every build. The published Vial UF2's ID is `0x5809E0`.

## nRF52840 (Zephyr)

The pins are Zephyr commit `10ba6d0cb38bc3d258775d27982f707599320085`, west 1.5.0, and Arm GNU
Toolchain 15.2.Rel1 as the `gnuarmemb` toolchain. The build target is `nrf52840dk/nrf52840`.
`boards/nrf52840dk_nrf52840.overlay` maps it onto the BC840's pins and disables the DK's UART,
USB, QSPI and SPI.

```sh
ZEPHYR_BASE=/path/to/zephyr \
GNUARMEMB_TOOLCHAIN_PATH=/path/to/arm-gnu-toolchain-15.2.rel1 \
firmware/v6_wireless/nrf52840/build.sh
```

The output `nrf52840/build/zephyr/zephyr.hex` is published as `agentpad13_v6_wireless_bc840.hex`.
The build also writes `zephyr.elf`, which embeds your local paths; don't publish it.
`nrf52840/provision_bc840.sh <hex>` programs a board over J4 with `nrfjprog` and writes the UICR
settings listed in the hardware guide. It has never been run on a board.

## Tests

| Command | What it checks | Run from this repository |
|---|---|---|
| `firmware/v6_wireless/tests/run_tests.sh` | The core (278 checks), the QMK adapter (81) and the nRF adapter (155), compiled for the host with `cc` | 2026-12-07: all pass |
| `firmware/v6_wireless/rp2040/emulator/run.sh [uf2 ...]` | Boots each UF2 in rp2040js with a register-level stand-in for the base radio and checks USB/Bluetooth handoff in both attach orders. With no arguments it checks the two published UF2s. Set up `firmware/tests/emulator` first (`npm ci`). | 2026-12-07, published UF2s: 14 + 8 checks each, all pass |
| `node firmware/sim/behavior.cjs <uf2>` | The v5.8 whole-pad behaviour check. The UF2 path is relative to `firmware/sim/`, e.g. `../../release/hardware/v6_wireless/firmware/agentpad13_v6_wireless.uf2`. | 2026-12-07, published UF2s: 33/33 each |
| `firmware/v6_wireless/nrf52840/emulation/run_emulation.sh` | The core as Zephyr firmware under QEMU (`qemu_cortex_m3`). Needs `ZEPHYR_BASE`, `GNUARMEMB_TOOLCHAIN_PATH` and `qemu-system-arm` | Not run |

None of these exercise real hardware. QEMU does not model the BC840's ADC, I2C target or radio,
and the emulator's base radio is only a register-level stand-in.
