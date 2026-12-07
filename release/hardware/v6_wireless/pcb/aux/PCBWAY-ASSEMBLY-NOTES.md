# AgentPad13 v6 auxiliary PCB fabrication and assembly notes

These notes apply only to the freeze-hashed v6 auxiliary-board package generated
beside this file. v6 is an experimental design that has never been fabricated;
these notes do not replace incoming inspection and bench qualification.

## Fabrication

- Two copper layers, 1.6 mm finished FR-4, 1 oz outer copper,
  HASL-with-lead finish.
- Do not alter the finished board outline.
- The extended rectangular substrate supports the complete `U4` antenna. Preserve its
  supplied copper-free antenna region; no component overhang remains.
- Use PCBWay's standard assembly process; no custom solder alloy or reflow
  profile is requested. The HASL-with-lead finish makes this PCBA non-RoHS.
- Use the supplied RS-274X/X2 Gerber ZIP and separate metric PTH/NPTH Excellon
  files within it. Gerber, drill, and CPL use the same absolute coordinate frame.
- Follow each BOM row's `Substitution` field. Rows marked `NO` require the exact
  manufacturer and MPN. Rows marked `YES` may use the cheapest part that meets
  the complete `Approved_Alternates` contract and listed footprint.
- Resolve any DFM or assembly exception against the supplied source and report;
  do not silently move copper, merge drills, or change footprints.

## Assembly

Use PCBWay's standard `Tenting vias` process with Customized Services
`Via in pad = Yes` and `All vias filled with resin and capped = No`.

- All PCBWay-populated parts are on the component side. `J2` and `J4` are
  unpopulated copper/interface features.
- `TH1` is not placed by PCBWay. After assembly, solder its insulated leads to
  the two `TH1` pads and bond the bead to the broad face of the 103450 pouch.
- The protected 103450 battery is not part of PCBA. It plugs into `J1` after
  polarity and pack-protection verification.
- Use the supplied symmetric windowed `U1` exposed-pad paste apertures; do not
  replace them with one solid stencil opening.
- `TH1`, the six-wire magnetic-contact harness, battery, magnets, enclosure, and
  mechanical fasteners are completed after PCBA.
- Load firmware through the unpopulated `J4` Tag-Connect recovery pads before
  the base is closed.
