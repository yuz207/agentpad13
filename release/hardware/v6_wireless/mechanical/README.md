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
  allowance. It sits at the deep far/USB end, centred at `X = +10`, broad face
  parallel to the desk plane, in a smooth non-compressive cradle. Fit the pack
  with its lead end at `-X`, toward the PH2 connector.
- The auxiliary PCB geometry (outline, holes, every part, J2, the PH2 battery
  connector and the BC840 courtyard and antenna rule area) is read from the
  final KiCad board, never retyped; see "Board geometry and transforms". The
  50 x 31 x 1.6 mm board sits at `X = -42..+8`, `Y = -20.3..+10.4`, component
  side toward the cap, on two standoffs parallel to the desk plane, with the
  antenna at the near/user edge.
- The base interior is the earlier plan mirrored about `X = 0`, because the
  real board is the earlier hand-transcribed model mirrored: the aux board,
  battery, cap screws, perimeter magnets with their poles and the cap
  inversion stops all flipped together, so every earlier internal clearance
  carries over.
- One generic no-ear six-pin magnetic pogo pair sits at the cap/tray
  interface, centred at physical `(16.5, -13)` with its 29.1 mm long axis
  front-to-back. The spring half is in the cap and the flat-target half is in
  the tray. The complete pair supplies its own magnets, polarity and published
  1.0 mm working stroke; close-fit printed pockets carry shear. The position
  sits between the SW7/SW11 and SW8/SW12 socket columns of the main board:
  every tail and post hole is at least 2.77 mm (hole edge) from any main-board
  underside pad not on GND, no part's plastic body hangs over a tail (but a
  socket's metal terminal tab sits above the P4 tail; see the checks below),
  the connector's metal is at least 41 mm from the antenna courtyard, and a
  tray seated rotated lands its contacts 35.6 mm from the nearest mating
  contact.
- The v6 tray is the released tray with every PCB support it prints as one
  body: the H5-H7 support bosses and press pins, the 14 edge supports and the
  four corner insert posts (`pcb_retention()`, `pcb_rail()` and `tray()` in
  `../../case/v2/agentpad13_case_v2.py`). Each stands on full released floor
  at least 1.0 mm from every v6 cut. The only v6 changes are the filled peg
  pockets, the perimeter magnet pockets and the connector pocket with its
  tail and magnet-post holes, all in solid floor.
- The flat half's face is recessed 0.3 mm into the tray underside, so the pad
  used without its base rests flat on its tray underside and its contacts stay
  off the desk. When mated, the spring half's housing stands 0.3 mm proud of
  the cap into that recess; the two housings meet face to face at Z = +0.3 and
  keep the full 1.0 mm stroke. With the pad lifted off, the base shows the
  spring housing 0.3 mm and its plungers 1.3 mm above the cap. Bond both halves
  to those heights: the flat half must never stand proud of the tray.
- The cap is 3.0 mm thick and is retained by four recessed M2 screws into
  M2x3 heat-set inserts at `(37, -44)`, `(0, -47)`, `(37, 8)` and `(-37, 44)`.
  The near fastener sits at `(0, -47)` for RF clearance; the rear/right one at
  `(37, 8)` because its corner position intersects the battery envelope.
- Four perimeter magnet pairs still clamp the cap/base assembly to the
  isolated v6 tray. Bond both magnet sets (tray and cap) in their pockets
  with epoxy or CA, poles per the pattern below, before final assembly: the
  tray pockets open toward the main PCB underside, so a loose magnet would
  rattle under live pads. The connector's integral magnets align only its two
  electrical halves and are not credited toward structural retention.
- The connector and both boards use direct-soldered six-wire leads (cut
  lengths in `BOM.csv`). There is no hidden plug or custom contact PCB. Put a
  heat-shrink sleeve over every tray-side tail joint, covering the tail tip.
- The auxiliary PCB is held by two M2 x 4 thread-forming screws: 1.6 mm board
  plus 2.4 mm engagement in printed pilots 2.7 mm deep, leaving 0.9 mm of
  plastic under each tip.
- The remaining interior volume is air; neither the cap nor a keeper may
  preload the battery or PCB.

## Contact order, magnet polarity and first-attach checks (assembly)

The tray can physically sit on the base rotated 180 degrees, but the connector
is off the rotation centre, so a rotated seat touches no contact: its spring
plungers land on bare tray plastic 35.6 mm from the nearest target and at least
14.6 mm from the flat-half pocket. Two further assembly rules back that up:

- **Wire the connector by contact position, not J2 pin order.** P1 is the rear
  (+Y, USB-edge) contact and P6 the near (-Y, user-edge) contact, on both
  halves. Tray lead W7-W12 from main J2: P1 J2.6 `USB5_DOWN`, P2 J2.2 GND,
  P3 J2.3 SDA, P4 J2.4 SCL, P5 J2.5 GND, P6 J2.8 `BASE5_IN`. Base lead W1-W6
  from auxiliary J2: the same J2 numbers (`MAIN_SDA`, `MAIN_SCL`,
  `BASE_ATTACH_N` at J2.3/J2.4/J2.5). Mark P1 on both ends of both leads. The
  auxiliary board has no silkscreen marking at J2: its pin-1 circle is on the
  fab layer, inside the drill. Only the square pad marks J2.2 (P2, GND), not
  P1; P1 is J2.6. If the halves ever did meet rotated, this order
  would join the two current-limited 5 V outputs to each other, the two 5 V
  inputs to each other, ground to ground and attach, and SDA to SCL, so the
  connector itself would never put 5 V on ground or a logic pin.
- **Pole the perimeter magnets** (pole facing the mating plane): tray
  `(32,-28)` and `(0,-40)` N, tray `(32,28)` and `(-32,28)` S; cap
  `(32,-28)` and `(0,-40)` S, cap `(32,28)` and `(-32,28)` N. A correct seat
  attracts all four pairs. Rotated 180 degrees, only the two diagonal
  positions overlap, N on N and S on S. Check every assembled pair with a pole
  finder, then bond every magnet (tray and cap sets) in its pocket with epoxy
  or CA before final assembly. The tray pockets open toward the main PCB
  underside; a loose magnet would rattle under live pads.

How a rotated seat feels is UNVERIFIED and is a usability point, not an
electrical one. The two repelling pairs should push the tray off, but no force
has been measured. The connector magnets play no part: rotated, they are at
least 33 mm apart. A rotated pad rests tilted on the spring housing (0.3 mm
proud of the cap) and its plungers (1.3 mm proud) instead of sitting flat.

**That protection covers the connector only, not the boards' J2 solder pads.**
On the main board, J2.7 (`GP28`, a raw RP2040 GPIO) sits 2.54 mm between J2.6
`USB5_DOWN` and J2.8 `BASE5_IN`, and J2.5 GND sits next to J2.6. On the
auxiliary board, pad 4 (`MAIN_SCL`, which is RP2040 GPIO19 once mated) is
2.54 mm from pad 6 `USB5_DOWN`. One solder bridge there puts 5 V on the
RP2040. Every tray-side tail joint gets a heat-shrink sleeve that covers the
tail tip, so a long tail or a solder blob cannot reach the main board. The
nearest non-ground pad is 2.77 mm from any tail hole edge, but the P4 (SCL)
tail sits directly under SW11's ground pad 2, where the hotswap socket's metal
terminal tab is soldered, and the P3 (SDA) hole edge is 1.24 mm from that pad:
a bare tail tip there would short I2C to ground. **Mandatory before the first
attach,** with a multimeter on both boards after the harness is soldered:

1. Measure no continuity between every pair of adjacent harness pads on both
   boards, explicitly main J2.6-J2.7 and J2.7-J2.8 and auxiliary pads 4-6.
2. Measure no continuity between each 5 V pad (J2.6 and J2.8 on each board)
   and GND (main J2.2 and J2.5; auxiliary J2.2).
3. Inspect both connector faces: no solder, flux or strand bridges between
   contacts.
4. After the main PCB is seated in the tray over the connector tails, measure
   no continuity from main J2.3 (SDA) to GND and from main J2.4 (SCL) to GND.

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

## Board geometry and transforms

All PCB geometry comes from the two final KiCad boards. In the development
repository, an extraction step run with KiCad's Python (`pcbnew`) records
outlines, holes, every footprint's position, side, courtyard and fab outline,
every pad with its net, and the antenna rule area, in raw KiCad millimetres,
with each board's SHA-256. The generator stops if either board no longer
matches. Part heights (which a KiCad board does not hold) come from the
footprint-keyed table in
[`params/agentpad13_v6_wireless_base_params.json`](params/agentpad13_v6_wireless_base_params.json).
Each entry names its primary source (the KiCad 3D model the footprint
references, or the manufacturer's package drawing) and is marked verified or
UNVERIFIED; the build reports every entry's smallest clearance margin. An
aux-board footprint without an entry stops the build; a main-board underside
part without one is allowed only if its body is at least 3 mm in plan from
every tail and post hole centre.

- **Aux board:** desk-plane `u = 8.0 - kx`, `v = v0 + ky`. The board
  underside sits 2.0 mm above the floor, and `v0` puts its KiCad `y = 0` at
  projected `Y = -14.378`. This is a 180-degree rotation of the board's top view
  (Gerber `X = kx`, `Y = -ky`), so the board is not mirrored and its antenna
  edge faces the near/user edge. Proof, run every build: the two 2.4 mm holes
  in the fabrication drill file equal the KiCad holes and land on printed
  pilots with bosses, at physical `(5.0, -11.4)` and `(-39.0, 7.4)`; the board's
  handedness matches its top view; the antenna rule area lies on the near edge.
- **Main board:** `X = kx - 42.1`, `Y = 50.0 - ky`, PCB underside at
  `Z = 7.99`, the released tray exporter's mirror plus this directory's shift.
  Proof, run every build: H5-H7 from KiCad and from the drill file land on the
  released tray's press pins to within 0.001 mm.
- PH2 (`J1`): its mouth faces `+Y`, beside the pack's `-X` lead end; a 15 mm
  plug-and-lead corridor in front of it is clear of the battery, body and cap,
  and the PH2 body is 4.75 mm from the pack.
- Aux J2 (harness termination) sits at physical `(0.0, 0.1)`.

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
   temperature rise at 1 A/contact. On the assembled base, record how a tray
   seated rotated 180 degrees behaves (repulsion force is UNVERIFIED).
   Published dimensions are not a substitute for incoming inspection of a
   generic part.
3. Assembled BLE range/RSSI qualification. Fanstel's range-performance
   recommendation (BC840 data sheet, antenna placement notes) is "For the best
   Bluetooth range performance, keep all external metal at least 30mm from the
   antenna area." The base keeps every metal part it places at least 30 mm
   (nearest edge, in plan) from the BC840 courtyard: perimeter magnets, cap
   screws, the connector and its magnets; the closest is the `(0, -40)` magnet
   at 30.686 mm. Two fixed items are closer: the aux board's own H2 M2 screw at
   12.7 mm (position fixed by the frozen board; H1 is at 30.1 mm) and the
   battery pouch at 21.5 mm (it cannot move further within the cavity). They
   may reduce Bluetooth range. They are accepted for this experimental release
   because a desk peripheral needs only a few metres, and this test covers
   them. The enclosure is plastic; Fanstel's notes also say not to use the
   module inside a metal case.
4. Exact purchased 103450 pack drawing, lead exit (must be at the `-X` end) and
   PH2 polarity. The PH2 connector height, 5.5 mm, is from JST's PH catalogue
   drawing (side-entry SMT header).
5. Printed first-article checks for connector pocket/tail access, cap fit,
   insert pilots and perimeter magnet pockets.
6. IEC-style assembled testing of the detached flat half, the detached spring
   half (housing 0.3 mm and plungers 1.3 mm proud of the cap) and the mating
   perimeter. Geometry reduces accidental contact but is not a claim of ESD
   immunity.
7. Purchased connector tail and magnet-post lengths are unknown. The tray
   floor top is 3.59 mm below the main PCB underside, and no main-board part's
   plastic body (KiCad fab outline) is within 0.5 mm in plan of any tail or
   post hole; a 2.5 mm joint and heat-shrink column above each hole clears
   every part with a height entry. Metal is closer, and the generator's pad
   check covers only non-ground pads while sockets are modelled by their
   plastic body: SW11's metal terminal tab (ground pad 2) sits directly above
   the P4 (SCL) tail, so the clear height there is 3.59 mm less the tab and its
   solder, and the P3 (SDA) hole edge is 1.24 mm from that pad. The non-plated
   side-peg holes for 5-pin switches are 0.57 mm from the P6 tail hole (SW11)
   and 0.45 mm from the `-1.7` post hole (SW7), edge to edge; there is no
   copper, but a long tail joint could meet a switch peg. Trim tails and posts
   at first article so every sleeved joint stays clear of the board underside,
   the socket tab and the switch pegs, then run the seated SDA/SCL-to-GND
   check above.

## Generated CAD and verification

The files in `stl/` are the three printable parts: the base body, the removable
cap and the v6 tray. They are exported in the physical frame above, not in a
print orientation. The battery, auxiliary-board, connector-half and magnet
models used for the fit checks are references, not prints, and are not
published here. The parametric build123d source that generates them is in the
development repository. Its dimensions, positions and part heights are in
[`params/agentpad13_v6_wireless_base_params.json`](params/agentpad13_v6_wireless_base_params.json),
the parameter file that `BOM.csv` refers to.

That build checks part validity, battery/PCB/connector clearances, exact wedge
dimensions, the published 1.0 mm connector working stroke, cap edge ligament
and deflection screens, and:

- both board transforms, proved against the fabrication drill files;
- the aux standoff pilots on the real aux holes;
- every real aux part (KiCad courtyard x height) clear of the cap, body,
  battery, spring connector and its tail reservation;
- the PH2 mouth corridor and battery lead end;
- every metal part the base places (magnets, cap screws, connector and its
  magnets) at least 30 mm from the antenna courtyard, per Fanstel's range
  recommendation; the aux board's own screws and the battery pouch, fixed by
  the board and cavity, listed with their distances;
- every part height entry's source, status and smallest clearance margin;
- tail and post holes at least 1.0 mm from non-GND main-board pads;
- real main-board underside envelopes clear of the tray, connector, tail
  columns and magnet pockets;
- every v6 tray cut in solid floor;
- harness straight runs within the BOM cut lengths minus slack;
- rotated-seat no-mate, plungers on bare plastic and magnet keying;
- the pad resting flat on its own;
- every released tray support present, on full floor, at the designed PCB
  height, and the tray otherwise equal to the released tray;
- the aux screw engagement.

STEP files re-import as valid BREP; an independent `trimesh` pass verifies
every STL is watertight with consistent winding.

These are pre-first-article CAD results. The physical release gates above
remain mandatory and are not converted into claims by a clean boolean model.
