# AgentPad13 v6 wireless wedge mechanics

**State:** isolated mechanical design in progress. Nothing in this directory
changes or supersedes the released tray or base files under `../../case/v2/`.

## Current CAD contract

- Outer plan: 91.6 x 107.4 mm, corner radius 6.0 mm.
- Wedge angle: 8 degrees.
- Current CAD height: 9.4 mm at the near/user edge and 24.494 mm at the
  far/rear/USB edge. This is the released wedge plus 7.0 mm uniformly; the
  added 7.0 mm is a provisional fit target until the first article is checked.
- The flat removable cap faces and mates with the tray. The sloped face rests
  on the desk.
- The 103450 pack envelope is 54 x 36 x 11 mm including dimensional and lead
  allowance. It sits at the deep far/USB end, broad face parallel to the desk
  plane, in a smooth non-compressive cradle.
- The auxiliary PCB is a simple 50 x 31 x 1.6 mm rectangle. The added 6 mm
  along its near edge is copper-free beneath the antenna. It is single-side
  populated and mounted on minimal standoffs parallel to the desk plane.
- One generic no-ear six-pin magnetic pogo pair sits at the cap/tray
  interface, centred at physical `(0, -10)` with its 29.1 mm long axis
  front-to-back. The spring half is in the cap and the flat-target half is in
  the tray. The complete pair supplies its own magnets, polarity and published
  1.0 mm working stroke; close-fit printed pockets carry shear. The position
  is off the 180-degree rotation centre, so a tray seated rotated lands its
  contacts 7.3 mm from the nearest mating contact, and the pocket ends 2.0 mm
  short of the H5 PCB support boss at `(0, 8.75)`.
- The v6 tray is the released tray with every PCB support it prints as one
  body: the H5-H7 support bosses and press pins, the 14 edge supports and the
  four corner insert posts (`pcb_retention()`, `pcb_rail()` and `tray()` in
  `../../case/v2/agentpad13_case_v2.py`). Each stands on full released floor
  at least 1.0 mm from every v6 cut. The only v6 changes are the filled peg
  pockets, the perimeter magnet pockets and the connector pocket with its
  tail and magnet-post holes.
- The flat half's face is recessed 0.3 mm into the tray underside, so the pad
  used without its base rests flat on its tray underside and its contacts stay
  off the desk. When mated, the spring half's housing stands 0.3 mm proud of
  the cap into that recess; the two housings meet face to face at Z = +0.3 and
  keep the full 1.0 mm stroke. With the pad lifted off, the base shows the
  spring housing 0.3 mm and its plungers 1.3 mm above the cap. Bond both halves
  to those heights: the flat half must never stand proud of the tray.
- The cap is 3.0 mm thick and is retained by four recessed M2 screws into
  M2x3 heat-set inserts. The near/right fastener is relocated to `(0, -47)`
  for RF clearance; the rear/left fastener is relocated to `(-37, 8)` because
  its corner position intersects the fixed battery envelope.
- Four perimeter magnet pairs still clamp the cap/base assembly to the
  isolated v6 tray. The connector's integral magnets align only its two
  electrical halves and are not credited toward structural retention.
- The connector and auxiliary PCB use a short direct-soldered six-wire service
  loop (straight-line runs and lengths are in `BOM.csv`). There is no hidden
  plug or custom contact PCB.
- The auxiliary PCB is held by two M2 x 4 thread-forming screws: 1.6 mm board
  plus 2.4 mm engagement in printed pilots 2.7 mm deep, leaving 0.9 mm of
  plastic under each tip.
- The remaining interior volume is air; neither the cap nor a keeper may
  preload the battery or PCB.

## Contact order, magnet polarity and first-attach checks (assembly)

The tray can physically sit on the base rotated 180 degrees, but the connector
is off the rotation centre, so a rotated seat touches no contact (its contacts
land 7.3 mm from the nearest mating contact). Two further assembly rules back
that up:

- **Wire the connector by contact position, not J2 pin order.** P1 is the rear
  (+Y, USB-edge) contact and P6 the near (-Y, user-edge) contact, on both
  halves. Tray lead W7-W12 from main J2: P1 J2.6 `USB5_DOWN`, P2 J2.2 GND,
  P3 J2.3 SDA, P4 J2.4 SCL, P5 J2.5 GND, P6 J2.8 `BASE5_IN`. Base lead W1-W6
  from auxiliary J2: the same J2 numbers (`MAIN_SDA`, `MAIN_SCL`,
  `BASE_ATTACH_N` at J2.3/J2.4/J2.5). Mark P1 on both ends of both leads. On
  the auxiliary board the silkscreen dot and the square pad mark J2.2 (P2,
  GND), not P1; P1 is J2.6. If the halves ever did meet rotated, this order
  would join the two current-limited 5 V outputs to each other, the two 5 V
  inputs to each other, ground to ground and attach, and SDA to SCL, so the
  connector itself would never put 5 V on ground or a logic pin.
- **Pole the perimeter magnets** (pole facing the mating plane): tray
  `(-32,-28)` and `(0,-40)` N, tray `(-32,28)` and `(32,28)` S; cap
  `(-32,-28)` and `(0,-40)` S, cap `(-32,28)` and `(32,28)` N. A correct seat
  attracts all four pairs. Rotated 180 degrees, only the two diagonal
  positions overlap, N on N and S on S, so the tray is pushed off. Check every
  assembled pair with a pole finder before closing the cap.

Whether the connector's own two magnets also repel a rotated seat is
unverified; record it at incoming inspection.

**That protection covers the connector only, not the boards' J2 solder pads.**
On the main board, J2.7 (`GP28`, a raw RP2040 GPIO) sits 2.54 mm between J2.6
`USB5_DOWN` and J2.8 `BASE5_IN`, and J2.5 GND sits next to J2.6. On the
auxiliary board, pad 4 (`MAIN_SCL`, which is RP2040 GPIO19 once mated) is
2.54 mm from pad 6 `USB5_DOWN`. One solder bridge there puts 5 V on the
RP2040. **Mandatory before the first attach,** with a multimeter on both boards
after the harness is soldered:

1. Measure no continuity between every pair of adjacent harness pads on both
   boards, explicitly main J2.6-J2.7 and J2.7-J2.8 and auxiliary pads 4-6.
2. Measure no continuity between each 5 V pad (J2.6 and J2.8 on each board)
   and GND (main J2.2 and J2.5; auxiliary J2.2).
3. Inspect both connector faces: no solder, flux or strand bridges between
   contacts.

Keep both contact faces clean. The magnets attract steel debris. A conductive
bridge across P5-P6 of the detached base joins `BASE_ATTACH_N` to `BASE5_IN`,
so the base wake-cycles and drains its battery while it sits on the desk.

## Physical coordinate frame

This directory deliberately does not use the released source CAD's
left-handed KiCad frame or mirrored-export coordinates.

- Origin: center of the base plan, on the tray/cap mating plane.
- `+X`: right when viewed from the user position.
- `+Y`: away from the user, toward the USB/rear edge.
- `+Z`: upward, toward the macropad.
- Cap/tray mating plane: `Z = 0`.
- Near/user outer edge: `Y = -53.7`, desk face `Z = -9.4`.
- Far/rear/USB outer edge: `Y = +53.7`, desk face
  `Z = -24.494` (rounded from the exact 8-degree construction).

The desk plane therefore slopes downward as `Y` increases. Battery and
auxiliary-board local planes are parallel to that desk plane. The magnetic
connector mating faces are parallel to the cap/mating plane.

## Frozen shared PCB-placement contract

- PCB local origin: lower-left in component-side view.
- PCB local `+X` maps to physical `+X`; local `+Y` maps down-slope toward
  physical `+Y`; component side faces the cap.
- Board projection: physical `X = -8..+42`, approximately
  `Y = -20.3..+10.4`.
- Frozen two M2 holes: local `(3, 3)` and `(47, 22)`, finished diameter
  2.4 mm.
- Near (`-Y`) edge: BC840 antenna, facing at least 36 mm of empty plastic.
- Horizontal JST `S2B-PH-SM4`: local origin `(34.0, 19.9)`, rotation 0,
  mouth and cable toward local `+Y` into the open corridor beside the
  left-shifted pack.
- Center/top: direct-solder 2x3, 2.54 mm-pitch six-wire termination plus
  strain relief, leading to the connector's six solder tails at `(0, -10)`.

## Parts with primary mechanical evidence

- Prototype connector authority: generic no-ear "6Pin 2.54mm 5A" magnetic
  pair from AliExpress product `1005009322755856`. Its published drawing gives
  a 29.1 x 5.1 mm plan, 27.1 mm body span, six contacts at 2.54 mm, 3.2 mm
  reference body depth, 1.0 mm working stroke, 60 +/-20 gf per contact,
  30 milliohm maximum contact resistance, 36 V maximum, at least 20,000
  cycles, PA46 housings and two claimed N52 magnets. The current line says
  "5A/1A" without defining the split, so v6 conservatively qualifies and uses
  it as a 1 A-per-contact part. This is a prototype source, not a stable MPN.
- Cap inserts: CNC Kitchen `TC-M2x3.0`, M2 thread, 3.0 mm length, 3.6 mm
  maximum diameter, recommended 3.2 mm printed pilot, 1.3 mm minimum radial
  wall.

## Open physical release gates

1. Measured magnet closing force at the final printed gap. The mechanical
   interface is vendor-neutral: nominal 6 x 2 mm, axially magnetized,
   N45-or-better discs. The magnets4you `SM-06x02-E` drawing is dimensional
   evidence only, not BOM authority. Pocket allowance must be confirmed by a
   print coupon for the selected filament/process; pull-to-steel ratings do
   not qualify an opposing pair through printed walls.
   The current 14 N closing-force value is a provisional qualification target,
   not a verified requirement; first-article retention testing decides whether
   it should be retained or revised.
2. Purchased connector-pair measurement: housing and tail geometry, pitch,
   polarity, 1.0 mm working stroke, retention, seating, contact resistance and
   temperature rise at 1 A/contact. On the assembled pair, confirm a tray
   seated rotated 180 degrees is pushed off by the magnets. Published dimensions are not a substitute
   for incoming inspection of a generic part.
3. Assembled BLE range/RSSI qualification. The closest integral connector
   magnet edge is approximately 24.9 mm from the conservative BC840 antenna
   courtyard, below Fanstel's 30 mm ideal external-metal target.
4. Exact purchased 103450 pack drawing, lead exit and PH2 polarity.
5. Printed first-article checks for connector pocket/tail access, cap fit,
   insert pilots and perimeter magnet pockets.
6. IEC-style assembled testing of the detached flat half, the detached spring
   half (housing 0.3 mm and plungers 1.3 mm proud of the cap) and the mating
   perimeter. Geometry reduces accidental contact but is not a claim of ESD
   immunity.
7. Purchased connector tail and magnet-post lengths are unknown. Above every
   tail and post hole there is 3.59 mm of clear height from the tray floor top
   to the main PCB underside (no socket, LED or part overhead); trim tails and
   posts to fit at first article.

## Generated CAD and verification

The files in `stl/` are the three printable parts: the base body, the removable
cap and the v6 tray. They are exported in the physical frame above, not in a
print orientation. The battery, auxiliary-board, connector-half and magnet
models used for the fit checks are references, not prints, and are not
published here. The parametric build123d source that generates them is in the
development repository. Its dimensions and positions, including the connector's
`center_xy` and the cap screw centres, are in
[`params/agentpad13_v6_wireless_base_params.json`](params/agentpad13_v6_wireless_base_params.json),
the parameter file that `BOM.csv` refers to.

That build checks part validity, battery/PCB/connector clearances, exact wedge
dimensions, the published 1.0 mm connector working stroke, cap edge ligament
and deflection screens, perimeter-metal RF clearance, explicit integral-magnet
distance, that the pad on its own rests on its tray underside with the
connector face recessed, that a rotated seat cannot mate any contact, that
every released tray support is present and stands on full floor, that the v6
tray differs from the released tray only by the listed v6 edits, that the main
PCB rests on the supports at its designed height, and that the auxiliary screw
pilot gives the stated engagement. STEP files re-import as valid BREP; an
independent `trimesh` pass verifies every STL is watertight with consistent
winding.

These are pre-first-article CAD results. The physical release gates above
remain mandatory and are not converted into claims by a clean boolean model.
