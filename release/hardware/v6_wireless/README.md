# AgentPad13 v6 wireless — experimental, untested

> **Nothing in this folder has been built.** No v6 board has been fabricated, no v6 firmware has
> been flashed, and nothing here has been powered. The design has passed its CAD, layout and
> software checks, and that is all. We are publishing it so the first builders can test it, the
> same way people tested earlier AgentPad13 parts before we did. If you build one, you are building
> the first article: budget for rework.
>
> **Want a pad that works?** Build v5.8, the canonical wired AgentPad13:
> [`../../HOW-TO-ORDER.md`](../../HOW-TO-ORDER.md).

## What's here

| Folder | Contents |
|---|---|
| [`pcb/`](pcb/README-UPLOAD.md) | PCBWay turnkey order files for the main board (two variants) and the auxiliary board, and the order runbook |
| [`mechanical/`](mechanical/README.md) | The three printable parts (base body, cap, v6 tray), the base bill of materials, the CAD parameters and the base design notes |
| [`firmware/`](firmware/SHA256SUMS) | Two v6 RP2040 UF2s, the base radio's `.hex`, and their SHA-256 sums |

## What v6 is

- **The main board is v5.8 with ten added bottom-side parts.** Everything on v5.8 stays, including
  its 4.0 mm TP5 touch landing and the exact Bourns encoder. The additions are a TI TPS2116 power
  selector (U7), which picks USB or the base's 5 V; a TI TPS2553-1 protected switch (U8), which
  feeds charging current down to the base; four resistors (R13–R16); and four capacitors
  (C50–C53). Both connect through the board's existing eight-pin J2 pads. **With no base attached,
  v6 runs from USB alone.**
- **The base is optional:** a detachable magnetic wedge that carries:
  - a 50 × 31 mm auxiliary board with a Fanstel BC840M-p module (Nordic nRF52840, built-in
    antenna) for Bluetooth LE;
  - a protected 1S 103450 2000 mAh lithium pouch cell;
  - a Microchip MCP73871 charger, which charges at 100 mA;
  - a TI TPS61023 boost converter and a Diodes AP22653A current-limited switch, which send 5 V at
    up to 500 mA back up to the main board.
- **No power switch.** Attaching the base powers its radio. The radio turns the 5 V output on once
  its supply reaches 3.6 V and turns it off below 3.3 V; after that cut-off it stays off until USB
  charging resumes and the supply is back to 3.6 V. Detaching the base cuts the radio and the
  output.
- **The RP2040 is still the keyboard.** While the base's radio reports ready, the pad sends its
  key, encoder and joystick reports over Bluetooth, even with USB plugged in and even if no
  Bluetooth host is connected. Otherwise it uses USB. Vial still talks to the pad over USB.

## What changes from v5.8

The main-board package is public v5.8 with the ten added parts above and their routing, plus
three front-silkscreen texts and a 1.64 mm dangling `VBUS` copper stub that carries no current.
Five existing pads change net; no existing part moves. The eight-pin J2 pads change as follows:

| J2 pin | v5.8 | v6 |
|---:|---|---|
| 1 | +3V3 | +3V3, for the optional OLED above the plate only |
| 2 | GND | GND |
| 3 | I2C SDA | I2C SDA |
| 4 | I2C SCL | I2C SCL |
| 5 | GP20 | GND, which tells the base it is attached |
| 6 | GPIO24 (labelled GP21) | `USB5_DOWN`, the switched charging feed to the base |
| 7 | GP28 | GP28, unused by v6 |
| 8 | +5V | `BASE5_IN`, the base's 5 V back to the board |

The fit- and function-critical parts stay locked, each as the exact part v5.8's uploaded BOM
names, with no alternates: the RE1 encoder (Bourns `PEC11R-4215F-S0024`), JS1, the Kailh sockets,
the BOOT/RESET buttons, both LED types, F1 and the QSPI flash (U2).

v6 needs its own firmware and its own tray, both in this folder.

## Known limits

Read these before you order anything.

1. **The v6 RP2040 firmware is v6-only. Never flash it on a v5.x pad.** It caps LED brightness
   at 56/255, against v5.8's 105, so the pad plus the charging branch stays inside USB's 500 mA.
   It also turns the charging output on whenever a computer has configured the pad over USB, base
   or no base. On a v5.x pad that output pin goes straight to the expansion header.
2. **The v6 RP2040 firmware lacks a touch-pad fix that the public source now has.** It was built
   on the v5.8 keyboard code, before public commit `0caabba` stopped the pad swallowing its own
   `TP_TOG` press. If you map `TP_TOG` onto the touch pad itself (in Vial, say) and use it to turn
   touch off, touching the pad again does nothing; touch stays off until you press `TP_TOG` on
   another key or unplug and replug the pad. The default keymaps keep `TP_TOG` on a key (layer 1,
   second key), so they are not affected. Building from this repository's current source
   includes the fix; see [`firmware/v6_wireless/BUILD.md`](../../../firmware/v6_wireless/BUILD.md).
3. **The charging contact is live whenever the pad is plugged into a computer**, even with no base
   attached. That is contact P1 on the tray's connector half. U8 limits it to 110–150 mA and
   latches off on a sustained short.
4. **USB-only shutoff is higher than v5.8.** With no base attached, v6 shuts off when the USB supply
   after the fuse falls to about 3.87 V (3.505–4.245 V worst case). v5.8 kept running down to
   about 3.4 V. Weak ports, hubs or cables that v5.8 tolerated may reset v6, and because the
   threshold has no hysteresis, a sagging supply may make it cycle on and off. The cause is the
   TPS2116 power selector: its threshold must stay below valid USB voltage even at its high
   corner, and its wide reference tolerance spreads that threshold across 3.505–4.245 V.
5. **The base's 5 V output may latch off at power-up.** The AP22653A's minimum fault-blanking time
   is 2 ms. A first-order calculation puts a fully loaded startup at up to 2.75 ms, so it could
   trip the latch. This has not been measured.
6. **A rotated seat can't mate.** The tray still fits on the base rotated 180 degrees, but the
   connector sits off-centre at (16.5, −13), so its spring plungers land on bare tray plastic
   35.6 mm from the nearest target. The perimeter magnets are poled so a rotated seat meets two
   repelling pairs. The contact order is a second layer: it keeps the connector itself from
   putting 5 V on ground or a logic pin. It does not protect the boards' J2 solder pads, which is
   why the continuity checks below are mandatory.
7. **Two things are unverified.** The first is how a rotated seat feels. The two repelling magnet
   pairs should push the tray off, but no force has been measured, and a rotated pad rests tilted
   on the spring housing and plungers. The connector's own magnets play no part: rotated, they are
   at least 33 mm apart. The second is whether the base shuts off cleanly when you lift the tray
   off while it runs on battery.
8. **The base charges only from a computer.** The firmware turns charging on only after a computer
   has configured the pad over USB. The board can't tell what a plain wall charger offers, so it
   never charges from one.
9. **The v6 tray is made for the v6 base.** It fills the four peg pockets, so the v5.8 riser,
   wedge and pedestal bases don't attach to it; for one of those, use the v5.8 tray. Its connector
   half is recessed 0.3 mm into its underside, so the pad sits flat on a desk without the base.
   The detached base shows its contacts: the spring housing stands 0.3 mm and its plungers
   1.3 mm above the cap.
10. **The auxiliary board needs 0.150 mm copper gaps.** Two IC land patterns, the boost converter
    (U2) and the I2C isolator (U5), have 0.150 mm pad-to-pad gaps. That is just under the
    runbook's 6/6 mil (0.152 mm) setting and inside PCBWay's published 4/4 mil capability. If
    PCBWay's engineering review asks about them, they are intentional.
11. **The BC840M-p is sourced by the assembler (turnkey).** It must be Engineering B silicon or
    later: on Engineering A silicon the battery-voltage input it relies on doesn't work.
12. **The magnetic connector and the battery are unqualified generic parts.** The connector has no
    stable part number; the design treats it as 1 A per contact. The battery is specified, not a
    tested part. The auxiliary board's battery socket (J1) has pin 1 = pack +, pin 2 = GND, and
    hobby packs are not consistent, so check your pack's polarity before you plug it in.
13. **Nothing has been fabricated, flashed or powered.** Battery drain with the base detached has
    never been measured.
14. **One solder bridge on the J2 pads puts 5 V on the RP2040.** On the main board, J2.7 (`GP28`,
    a raw RP2040 pin) sits 2.54 mm between J2.6 `USB5_DOWN` and J2.8 `BASE5_IN`. On the auxiliary
    board, pad 4 (`MAIN_SCL`, an RP2040 pin once mated) is 2.54 mm from pad 6 `USB5_DOWN`. Do the
    [continuity check](#check-before-the-first-attach-mandatory) before the first attach.
15. **Keep the contact faces clean.** The magnets attract steel debris. A conductive bridge
    across P5–P6 of the detached base joins `BASE_ATTACH_N` to `BASE5_IN`, so the base keeps
    waking up and drains its battery while it sits on the desk.
16. **Bluetooth range may be reduced.** Fanstel recommends keeping all external metal at least
    30 mm from the antenna. Every metal part the base places meets that, but the auxiliary
    board's own H2 screw (12.7 mm) and the battery pouch (21.5 mm) can't move further away. They
    are accepted for this experimental release and covered by the range test (open item 13).

## Order the boards

Follow [`pcb/README-UPLOAD.md`](pcb/README-UPLOAD.md). In short:

- Place **two separate PCBWay turnkey orders**: one for the main board and one for the auxiliary
  board. The runbook gives every form field. The quantity is 5 boards each.
- For the main board, upload `pcb/main-translucent/` (121 placements) for a translucent case, or
  `pcb/main-opaque/` (101 placements) only for an opaque printed case. **Never mix a BOM or CPL
  between the two.** The auxiliary board is `pcb/aux/` (29 placements).
- Each folder holds exactly four files: the Gerber zip, the BOM, the CPL and the assembly notes to
  attach to the order.
- Both orders use leaded HASL, so the boards are not lead-free or RoHS-compliant.

## Print the base

[`mechanical/stl/`](mechanical/stl/) holds the three printed parts: the base body
(`agentpad13_v6_body.stl`), its removable cap (`agentpad13_v6_cap.stl`) and the v6 tray
(`agentpad13_v6_tray.stl`).

- **Orientation:** the files are in the assembled position, not laid out for printing. Choose your
  own orientation.
- **Material:** the design does not specify one. The tray takes the v5.8 M3 heat-set inserts and
  the body takes the cap's M2 inserts, so print both in PETG like the v5.8 tray (resin can't take
  inserts). The CAD's cap stiffness check assumed PETG.
- **Magnet pockets** are 6.3 mm for 6 mm discs. The design calls for a print coupon to check them
  on your filament; none is published, so check the fit on your first print.
- **The v6 tray is the v5.8 tray**, including all 24 of its PCB supports, with its peg pockets
  filled and with pockets and holes added for the magnets and the connector. The plate, band,
  switches, keycaps, toppers and the tray's M3 inserts and screws are built and bought as in
  [`../../HOW-TO-ORDER.md`](../../HOW-TO-ORDER.md).

## Parts you buy

From [`mechanical/BOM.csv`](mechanical/BOM.csv):

- 1 × protected two-wire 1S 103450 pouch cell: at least 2000 mAh, 4.2 V charge, JST PH 2-pin,
  0–45 °C charge range, at least 2 A through its protection circuit, leads and connector. Its
  leads must leave the pack's −X short face, toward the PH2 connector.
- 1 × no-ear six-pin magnetic pogo connector pair, 2.54 mm pitch, 29.1 × 5.1 mm. The design is
  based on AliExpress product 1005009322755856; there is no stable part number.
- 12 × insulated wires: six for the base harness and six for the tray harness (lengths under
  [Wire the harnesses](#wire-the-harnesses))
- 6 × heat-shrink sleeves, one over each tray-side tail joint, covering the tail tip (mandatory)
- 8 × 6 × 2 mm disc magnets, axially magnetized, N45 or better (four opposing pairs)
- 4 × M2 × 3.0 heat-set inserts (CNC Kitchen TC-M2x3.0) for the cap
- 4 × M2 cap screws, length to suit. The cap's counterbores are 4.2 mm wide and 2.1 mm deep.
- 2 × M2 × 4 thread-forming screws for plastics, holding the auxiliary board on its two printed
  standoffs (no inserts)

Also needed, though not in that BOM:

- 1 × TDK B57861S0103F045 10 kΩ NTC thermistor (TH1). PCBWay leaves it off the auxiliary board;
  you solder it to the two TH1 pads and bond the bead to the broad face of the pouch.
- Epoxy or CA glue to bond the magnets in their pockets.
- A Tag-Connect TC2030-IDC-NL cable and an SWD probe that works with Nordic's `nrfjprog`, for
  the base radio (see Flash).

## Wire the harnesses

Wire the connector **by contact position, not J2 pin order.** On both connector halves, P1 is the
rear contact (the USB edge) and P6 the near contact (the user edge).

| Contact | Tray lead W7–W12, from the main board's J2 | Base lead W1–W6, from the auxiliary board's J2 |
|---|---|---|
| P1 (rear) | J2.6 `USB5_DOWN` | J2.6 `USB5_DOWN` |
| P2 | J2.2 GND | J2.2 GND |
| P3 | J2.3 SDA | J2.3 `MAIN_SDA` |
| P4 | J2.4 SCL | J2.4 `MAIN_SCL` |
| P5 | J2.5 GND | J2.5 `BASE_ATTACH_N` |
| P6 (near) | J2.8 `BASE5_IN` | J2.8 `BASE5_IN` |

- **Mark P1 at both ends of both leads.** The auxiliary board has no silkscreen marking at J2;
  only the square pad marks it, and that pad is J2.2 (P2, GND), not P1. P1 is J2.6.
- **Cut lengths.** Base lead: P1 36, P2 34, P3 37, P4 38, P5 42 and P6 45 mm (the straight-line
  run from the board pads plus 15 mm of slack). Tray lead: P1 57, P2 49, P3 53, P4 56, P5 60 and
  P6 68 mm (the run plus 20 mm, to route around the H5 support boss between the socket rows and
  to lift the main board off its supports).
- The tray lead goes on the underside of the main board's J2 pads. J2.1 and J2.7 stay off it.
  The optional OLED uses the top side of pins 1–4.
- The spring half of the connector goes in the cap and the flat half in the tray. Bond both at
  the heights given in [`mechanical/README.md`](mechanical/README.md): the flat half's face sits
  0.3 mm inside the tray's underside and must never stand proud of it.
- **Sleeve every tray-side tail joint with heat-shrink that covers the tail tip.** This is
  mandatory. The P4 (SCL) tail sits directly under SW11's ground pad, where the hotswap socket's
  metal tab is soldered, and the P3 (SDA) hole edge is 1.24 mm from it. A bare tail tip there
  would short I2C to ground.
- Nobody knows the purchased connector's tail and magnet-post lengths yet. Above each hole the
  tray floor is 3.59 mm below the main board's underside, less SW11's tab over the P4 tail. The
  side-peg holes for 5-pin switches are 0.57 mm from the P6 tail hole (SW11) and 0.45 mm from a
  magnet-post hole (SW7). Trim tails and posts so every sleeved joint clears the board, the
  socket tab and the switch pegs.

## Check before the first attach (mandatory)

One solder bridge on the J2 pads puts 5 V on the RP2040. After you solder both harnesses, and
before the tray first touches the base, check both boards with a multimeter:

1. No continuity between any two adjacent harness pads on either board, explicitly main J2.6–J2.7
   and J2.7–J2.8, and auxiliary pads 4 and 6.
2. No continuity between each 5 V pad (J2.6 and J2.8 on each board) and GND (main J2.2 and J2.5;
   auxiliary J2.2).
3. Look at both connector faces: no solder, flux or wire-strand bridges between contacts.
4. After the main board is seated in the tray over the connector tails: no continuity from main
   J2.3 (SDA) to GND or from main J2.4 (SCL) to GND.

## Magnet polarity

Set each magnet with the stated pole facing the mating plane (coordinates in mm, as in
[`mechanical/README.md`](mechanical/README.md)):

| Position | Tray | Cap |
|---|---|---|
| (32, −28) | N | S |
| (0, −40) | N | S |
| (32, 28) | S | N |
| (−32, 28) | S | N |

A correct seat attracts all four pairs. Seated rotated 180 degrees, only the two diagonal
positions meet, N to N and S to S; how hard they push is unverified. **Check every pair with a pole
finder, then bond every magnet, tray and cap, in its pocket with epoxy or CA before final
assembly.** The tray pockets open toward the main board's underside, so a loose magnet would
rattle under live pads. At incoming inspection, also record the connector's tail and post lengths,
and whether its own two magnets repel when the halves are held face to face rotated 180 degrees.

## Flash

The firmware files are in [`firmware/`](firmware/). Check them first, from that folder:

```sh
shasum -a 256 -c SHA256SUMS
```

**Main board (RP2040).** Hold BOOTSEL and plug in, as in
[`../../firmware/BRING-UP.md`](../../firmware/BRING-UP.md), but drag a v6 file instead of the
v5.8 one:

- `agentpad13_v6_wireless.uf2` — the Vial build, for remapping keys in Vial;
- `agentpad13_v6_wireless_reference.uf2` — the plain-QMK default keymap.

The rest of `BRING-UP.md` is written for v5.8 and has never been run on v6.

**Base radio (BC840).** Program `agentpad13_v6_wireless_bc840.hex` over SWD through the auxiliary
board's J4 Tag-Connect pads, before you close the base:

```sh
nrfjprog --family NRF52 --recover
nrfjprog --family NRF52 --program agentpad13_v6_wireless_bc840.hex --verify
nrfjprog --family NRF52 --memwr 0x10001304 --val 0xFFFFFFFC  # REGOUT0 = 3.0 V
nrfjprog --family NRF52 --memwr 0x10001200 --val 0x00000012  # reset pin = P0.18
nrfjprog --family NRF52 --memwr 0x10001204 --val 0x00000012  # reset pin = P0.18
nrfjprog --family NRF52 --reset
nrfjprog --family NRF52 --memrd 0x10001304 --n 4  # expect FFFFFFFC
nrfjprog --family NRF52 --memrd 0x10001200 --n 4  # expect 00000012
nrfjprog --family NRF52 --memrd 0x10001204 --n 4  # expect 00000012
```

J4's VTREF only senses voltage; it does not power the module. Your fixture must ground the
auxiliary board's J2.5 (`BASE_ATTACH_N`) and power the board from the battery or from 5 V on its
J2.6 (`USB5_DOWN`).

None of this has been run on hardware, and neither has Bluetooth pairing. The v6 firmware source,
including a script that runs the steps above (`provision_bc840.sh`), is in
[`../../../firmware/v6_wireless/`](../../../firmware/v6_wireless/BUILD.md).

## Known open items for testers

Every one of these needs assembled hardware. None has been measured.

**Main board and system**

1. USB priority at minimum receptacle voltage, 500 mA and maximum board temperature: the USB
   supply after the fuse must stay above 4.245 V.
2. Reverse current and source handoff between USB and the base, with the base already running:
   no reset, LED glitch or cross-feed.
3. Boost startup, ripple, 0–500 mA load steps, stability, current-limit and latch behaviour, and
   the voltage drop and temperature across the six contacts, including the 0.696 A limit corner.
4. The exact battery: protection circuit, 2 A path, polarity, PH2 wiring, leads and the
   pouch-bonded thermistor, including thermistor open/short and both temperature cutoffs.
5. The full 100 mA charge profile and charger temperature on the two-layer board; termination,
   recharge, thermal regulation, and the charge-enable logic across reset, suspend,
   deconfiguration, USB loss, dead-pack attach and radio-not-ready.
6. Shared I2C bus rise time and leakage with the OLED and base combinations; the switched-off base
   must not disturb the OLED.
7. BC840 silicon revision, SWD programming and recovery, antenna clearance and RF performance,
   current draw, the +4 dBm transmit cap, battery-band calibration and every USB/Bluetooth
   transition.
8. With no base attached, sweep the USB receptacle from 4.6 V down to 3.4 V at 100, 330 and
   500 mA, and record where the board drops out and whether it cycles.
9. Seat the tray rotated 180 degrees: confirm that no contact touches, and record how hard the
   magnets push it off. Lift the tray from each end while running on battery and confirm the base
   shuts off cleanly.
10. Attaching and detaching: contact bounce, overshoot and latch recovery when the base mates with
    USB live; continuity through compression, misalignment and repeated mating; and, once
    detached, battery drain, leakage and radio-rail discharge.

**Base mechanics**

11. Magnet closing force at the final printed gap. 14 N is a provisional target, not a verified
    requirement.
12. The purchased connector pair: housing and tail geometry, pitch, polarity, 1.0 mm stroke,
    retention, seating, contact resistance and temperature rise at 1 A per contact.
13. Bluetooth range and signal strength, assembled. Fanstel's data sheet says: "For the best
    Bluetooth range performance, keep all external metal at least 30mm from the antenna area."
    Every metal part the base places is at least 30.686 mm away. Two fixed items are closer: the
    auxiliary board's own H2 M2 screw (12.7 mm) and the battery pouch (21.5 mm). They may reduce
    range; they are accepted for this experimental release, and this test covers them.
14. The exact battery's drawing, lead exit (at the pack's −X end) and PH2 polarity against the
    54 × 36 × 11 mm cradle.
15. First prints: connector pocket and tail access, cap fit, insert pilots and magnet pockets.
16. ESD testing of the detached connector halves and the mating edge.

## Report what you find

Open an issue at <https://github.com/yuz207/agentpad13/issues>. Say what you built, what you
measured, and what happened, pass or fail.
