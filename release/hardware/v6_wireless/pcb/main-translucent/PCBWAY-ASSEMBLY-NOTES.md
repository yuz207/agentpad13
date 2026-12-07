# AgentPad13 v6 main PCB fabrication and assembly notes

These notes apply only to the freeze-hashed v6 main-board package generated
beside this file. v6 is an experimental design that has never been fabricated;
these notes do not replace incoming inspection and bench qualification.

## Fabrication

- Two copper layers, 1.6 mm finished FR-4, 1 oz outer copper, green
  solder mask, HASL-with-lead finish.
- Do not alter the finished board outline.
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
`Via in pad = Yes` and `All vias filled with resin and capped = No`, matching
the successfully fabricated v5 order. The v6 ECO adds no via-in-pad geometry.

- Mixed assembly: bottom-side SMD plus top-side `RE1` and `JS1` through-hole
  parts. Use the applicable opaque or translucent BOM/CPL pair, not both.
- `J2` is not populated by PCBWay. It remains the eight-hole electrical
  interface for the optional top OLED wiring and underside base wiring.
- Board-only fiducials, mounting holes, and stabilizer geometry are not BOM
  parts. Preserve them exactly.
- `TP5` is an intentionally exposed 4.0 mm copper landing inside the touch
  pour. Place nothing on it; leave it bare.
- The `J2` wiring and magnetic-contact harness are completed after PCBA.
