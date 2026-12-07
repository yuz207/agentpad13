# Test coupons — print these before the real parts

Small prints that check, on your own printer, the fits that depend on your printer or that this
release has not yet proven on a printed part. The two that matter most are the tray's **1.40 mm
heat-set insert wall** and the **touch-key contact**.

| File | What it tests | Print in |
|---|---|---|
| `coupon_insert_ladder.stl` | Which insert hole size your printer needs | PETG |
| `coupon_corner_tray.stl` | The tray's thinnest insert wall, 1.40 mm | PETG |
| `coupon_corner_band.stl` + `coupon_corner_plate_standin.stl` | With the tray corner: the whole corner screw joint | PETG |
| `coupon_usb_wall_chip.stl` | A USB-C plug through the band's port | PETG |
| `coupon_touch_jig.stl` | The touch-key contact at the plate's height | PETG |
| `stick_socket_fit_coupon_TPU95A_0p4.stl` | The joystick topper's socket on your printer | TPU 95A |

Every file is already in print orientation: load it, don't rotate it, don't scale it. The corner
coupons sit at their assembled heights, so your slicer drops them to the bed.

The six case coupons come from the model in `../agentpad13_case_v2.py`, the same script that makes
the published tray, band and plate. Four are crops of the real parts; the insert ladder and touch
jig are built from its dimensions. The TPU coupon is built on the published puck topper's shell.
A printability check flags overhangs on the tray-corner, band-corner and USB coupons, plus a
0.8 mm section on the USB coupon. Those come from the real parts, which is the point.

## Insert ladder

**Tests:** which hole size grips a standard Voron-style M3×4×5 heat-set insert on your printer.
It is a 42 × 12 × 8 mm block with four blind holes, Ø4.5 / 4.6 / 4.7 / 4.8 mm, each 5.0 mm deep.
The chamfered corner marks the Ø4.5 end. **The tray uses Ø4.7.**

**Print:** PETG on the printer, filament and settings you will use for the tray (upright,
0.16–0.20 mm layers). You need one insert per hole. Press them in hot, about 245 °C.

**Pass:** the Ø4.7 hole takes the insert straight and flush, and the insert doesn't turn when you
tighten an M3 screw into it. **Fail:** at Ø4.7 the insert won't go in, goes in crooked, or spins.
If another hole size works and Ø4.7 doesn't, please report it (see the end of this page). The
tray ships with one hole size.

## Corner joint: tray, band and plate

**Tests:** the corner that carries the tray's thinnest insert wall, and the whole screw joint
around it.

- `coupon_corner_tray` is the tray's notched corner boss: a Ø9.5 post with a Ø4.7 × 5.7 mm insert
  hole. The notch clears the board's corner, and it leaves **1.40 mm** of wall beside the insert
  (calculated). That wall has passed the CAD check but has not yet been tested on a real print.
- `coupon_corner_band` is the matching corner of the default 5.4 mm-wall band: the Ø10.0 socket
  the tray post slides into, the cap the plate rests on, and the ledge under the plate's edge.
- `coupon_corner_plate_standin` is a printed, 1.6 mm-thick copy of the plate corner. It stands in
  for the FR4 plate.

All three are cut from the design model, so together they are the mirror image of that corner of
the printed tray. Every fit and wall is the same. The tray coupon leaves out a small board-support
pad that plays no part in this joint.

**Print:** PETG, as exported. Print the tray corner like the tray. For the band corner, the
band's FDM settings are 0.4 mm nozzle, 0.12–0.16 mm layers, elephant-foot compensation on, and no
supports. If your band will be resin, a PETG band corner checks the tray side of the joint, not
the resin fit.

**Test:** press one insert into the tray corner. Slide the band corner over the post, drop the
plate stand-in into the pocket, and drive one M3×8 button-head screw.

**Pass:** the insert goes in straight and flush, and the 1.40 mm wall doesn't crack, split or
bulge. The post slides into the socket by hand, without forcing; the design leaves 0.25 mm per
side. The plate stand-in sits flat, level with the band's top edge. The screw pulls the stack
tight and the insert holds. **Fail:** the wall cracks or bulges, the insert tilts or spins, the
post jams in the socket, or the plate stands proud or rocks.

## USB wall chip

**Tests:** whether your USB-C cable fits through the band's port. This is the band wall around the
opening at the default 5.4 mm wall. The cable's plastic overmold sits in a 13.0 × 7.0 mm pocket.
The metal shell passes a 10.0 mm-wide opening through the last 2.4 mm of wall. The chip keeps only
the innermost 0.8 mm of the 3.0 mm-deep pocket, including the floor where the overmold stops.

**Print:** PETG, as exported, with the band corner's settings.

**Pass:** pushed in from the pocket side, the plug's metal shell passes the opening and the
overmold reaches the pocket floor without forcing. **Fail:** the shell binds in the opening, or
the overmold won't enter the pocket. The pocket is sized for the USB standard's largest overmold,
12.35 × 6.5 mm.

## Touch jig

**Tests:** whether your touch contact works at the plate's height, before you commit to an
electrode plate. This is a 24 × 24 × 5.1 mm frame with an open 18 × 18 mm window and a recess on
top. It stands on the bare top of the board, centred on TP5's 14 × 14 mm touch pad, with its legs
outside the pad. It holds a 20 × 20 mm, 1.6 mm FR4 square with its underside 3.5 mm above the
board. Through the window, fit the contact you plan to use between TP5 and the copper on the
square's underside: spring, wire or conductive foam. Or fit nothing, to test through air.

- **The jig is 0.1 mm taller than the real stack.** The real plate's underside is 3.4 mm above the
  board; the jig predates the 1.6 mm plate.
- **This release has no order file for the 20 × 20 mm electrode square.** You need one to use the
  jig.
- On the v5.8 board, every factory-placed part within 17 mm of TP5 is on the underside, so the
  jig rests on bare board. Its front leg overhangs the board edge by 0.85 mm, and its back leg
  crosses the LED14 light opening. Both legs still rest on the board along most of their length.
  Remove the switch directly behind TP5 first, because its housing can reach the back leg.

**Print:** PETG, as exported.

**Pass:** with the release firmware flashed and the LEDs running, the touch key acts while a
finger rests on the square and releases when you lift (`../../../../firmware/BRING-UP.md`, Step
4). It stays quiet with no finger. **Fail:** no response, or it fires on its own.

## TPU socket coupon

**Tests:** whether the joystick topper's socket grips the stick on your printer and filament.
Printed TPU hole sizes vary with the printer, filament, drying, extrusion settings and XY
compensation. There are eight cells, each the puck topper's shell with a 4.00 mm-deep socket of
one size. Each cell hangs off a numbered tag on a thin breakaway bridge, so keep track of which is
which.

| Cell | Socket, long × short (mm) |
|---:|---:|
| 1 | 1.95 × 1.25 |
| 2 | **2.00 × 1.25 — the size every published stick topper uses** |
| 3 | 2.05 × 1.25 |
| 4 | 2.10 × 1.25 |
| 5 | 1.95 × 1.30 |
| 6 | 2.00 × 1.30 |
| 7 | 2.05 × 1.30 |
| 8 | 2.10 × 1.30 |

**Print:** dry TPU 95A, 0.4 mm nozzle, socket mouth down, as exported. Use the same layer height,
line width, wall count, speed and XY hole compensation you will use for the topper.

**Test each cell on the joystick.** Check five things: does it start onto the stick, and does it
seat the full 4 mm without tearing or hard force? Once seated, does it spin or have play you can
feel? Does it fall off when you turn the board upside down? And does any of that change after ten
removals and refits?

**Pass:** cell 2 starts, seats fully, doesn't spin or wobble, stays on upside down, and still
holds after ten refits. Print the published toppers as they are. **Fail:** cell 2 won't seat,
tears, spins or falls off. The published toppers won't fit your setup as they are, so please
report which cell works instead.

## Report what you find

Open an issue at <https://github.com/yuz207/agentpad13/issues>. Name the coupon and your printer,
filament and settings, and give the result, pass or fail. For the TPU coupon, also give the TPU
brand and hardness, and the cell that fits snugly. Results from other people's printers are how
these fits get proven.
