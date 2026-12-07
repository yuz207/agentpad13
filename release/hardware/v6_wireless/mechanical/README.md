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
- One generic no-ear six-pin magnetic pogo pair is centered at the cap/tray
  interface, with its 29.1 mm long axis front-to-back. The spring half is in
  the cap and the flat-target half is in the tray. The complete pair supplies
  its own magnets, polarity and published 1.0 mm working stroke; close-fit
  printed pockets carry shear.
- The cap is 3.0 mm thick and is retained by four recessed M2 screws into
  M2x3 heat-set inserts. The near/right fastener is relocated to `(0, -47)`
  for RF clearance; the rear/left fastener is relocated to `(-37, 8)` because
  its corner position intersects the fixed battery envelope.
- Four perimeter magnet pairs still clamp the cap/base assembly to the
  isolated v6 tray. The connector's integral magnets align only its two
  electrical halves and are not credited toward structural retention.
- The connector and auxiliary PCB use a short direct-soldered six-wire service
  loop. There is no hidden plug or custom contact PCB.
- The remaining interior volume is air; neither the cap nor a keeper may
  preload the battery or PCB.

## Contact order and magnet polarity (assembly)

The pocket is symmetric, so the tray can be seated rotated 180 degrees. Two
assembly rules make that safe and make it hard to do:

- **Wire the connector by contact position, not J2 pin order.** P1 is the rear
  (+Y, USB-edge) contact and P6 the near (-Y, user-edge) contact, on both
  halves. Tray lead W7-W12 from main J2: P1 J2.6 `USB5_DOWN`, P2 J2.2 GND,
  P3 J2.3 SDA, P4 J2.4 SCL, P5 J2.5 GND, P6 J2.8 `BASE5_IN`. Base lead W1-W6
  from auxiliary J2: the same J2 numbers (`MAIN_SDA`, `MAIN_SCL`,
  `BASE_ATTACH_N` at J2.3/J2.4/J2.5). Mark P1 on both ends of both leads.
  Seated rotated, this order joins the two current-limited 5 V outputs to each
  other, the two 5 V inputs to each other, ground to ground and attach, and SDA
  to SCL: 5 V never reaches ground or a logic pin. The base will still switch
  on and may back-feed the macropad's USB rail, which is why the magnets
  below reject the rotated seat.
- **Pole the perimeter magnets** (pole facing the mating plane): tray
  `(-32,-28)` and `(0,-40)` N, tray `(-32,28)` and `(32,28)` S; cap
  `(-32,-28)` and `(0,-40)` S, cap `(-32,28)` and `(32,28)` N. A correct seat
  attracts all four pairs. Rotated 180 degrees, only the two diagonal
  positions overlap, N on N and S on S, so the tray is pushed off. Check every
  assembled pair with a pole finder before closing the cap.

Whether the connector's own two magnets also repel a rotated seat is
unverified; record it at incoming inspection.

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
  strain relief, leading to the centered connector's six solder tails.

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
6. IEC-style assembled testing of the detached flat half, detached recessed
   spring half and mating perimeter. Geometry reduces accidental contact but
   is not a claim of ESD immunity.

## Generated CAD and verification

The files in `stl/` are the three printable parts: the base body, the removable
cap and the v6 tray. They are exported in the physical frame above, not in a
print orientation. The battery, auxiliary-board, connector-half and magnet
models used for the fit checks are references, not prints, and are not
published here. The parametric build123d source that generates them is in the
development repository.

That build checks part validity, battery/PCB/connector clearances, exact wedge
dimensions, the published 1.0 mm connector working stroke, cap edge ligament
and deflection screens, perimeter-metal RF clearance and explicit
integral-magnet distance. STEP files re-import as valid BREP; an independent
`trimesh` pass verifies every STL is watertight with consistent winding.

These are pre-first-article CAD results. The physical release gates above
remain mandatory and are not converted into claims by a clean boolean model.
