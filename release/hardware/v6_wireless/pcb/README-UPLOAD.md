# AgentPad13 v6 PCBWay order runbook

**Status: EXPERIMENTAL. No v6 board has ever been fabricated or assembled.**
Schematic/connectivity, electrical corner calculations, routed-PCB checks,
DFM, firmware-adapter host emulation, target builds and package
reproducibility pass, but none of that proves the hardware works. If you order
these files you are building the first article: budget for rework, and treat
the transient, thermal, RF, battery and connector checks in the evidence
section as your job. Device-transient PSpice decks were not run: vendor models
do not cover the complete system and TI's TPS2116 model is defective for a
required startup case.

Create **two separate PCBWay PCBA orders**: the preferred `main-translucent`
variant and `aux`. Use `main-opaque` instead only for an opaque 3D-printed
enclosure. The two main variants use byte-identical Gerbers and differ only in
population: translucent includes LED15–LED24 and C40–C49; opaque omits them.
Never mix a BOM or CPL between variants. v5.8 remains the canonical public
board until assembled v6 prototypes pass qualification; the v6 main board is
v5.8 (including its 4.0 mm TP5 touch landing and exact encoder) with ten added
bottom-side parts and their routing, plus three front-silkscreen texts and a
1.64 mm dangling `VBUS` F.Cu stub that carries no current.

The field names below match PCBWay's current
[Standard PCB quote form](https://www.pcbway.com/orderonline.aspx). PCBWay's
[published standard capability](https://www.pcbway.com/capabilities.html) is
at least 4/4 mil with 0.15 mm minimum CNC drill; these orders deliberately use
the boards' less-demanding 6/6 mil selection and their actual minimum drills.

## Order 1 — main board

Preferred upload set: `main-translucent/`.

| PCBWay upload | File |
|---|---|
| `Gerbers file` | `main-translucent/UPLOAD-GERBERS.zip` |
| Assembly `BOM` | `main-translucent/UPLOAD-BOM.csv` |
| Assembly `Pick and Place/CPL` | `main-translucent/UPLOAD-CPL.csv` |
| CAM/assembly message attachment | `main-translucent/PCBWAY-ASSEMBLY-NOTES.md` |

For an opaque enclosure, use all four files from `main-opaque/` instead.

### Main PCB form

| PCBWay field | Select or enter |
|---|---|
| `Board type` | `Single pieces` |
| `Different design` | `1` |
| `Size (single)` | `84.2 x 100.0 mm` |
| `Quantity (single)` | `5 pcs` |
| `Layers` | `2 Layers` |
| `Material` | `FR-4` |
| `FR4-TG` | Standard/default `TG 130-140` |
| `Thickness` | `1.6 mm` |
| `Min track/spacing` | `6/6mil` |
| `Min hole size` | `0.2mm` |
| `Solder mask` | `Green` |
| `Silkscreen` | `White` |
| `Surface finish` | `HASL with lead` |
| Accept PCBWay's discretionary free `HASL` to `ENIG` upgrade | **No / unchecked**; keep the proven leaded-HASL process fixed |
| `Via process` | `Tenting vias` for ordinary vias; Gerbers remain authoritative |
| `Finished copper` | `1 oz Cu` |
| `Remove product No.` | `Yes (extra+$1.5)` |
| Additional Options — `Via in pad` | **Yes / checked** |
| Additional Options — `All vias filled with resin and capped` | **No / unchecked** |
| SMD-Stencil `Order together with PCB` | **No / unchecked**; PCBWay still uses its production stencil for turnkey assembly |

Leave `Other special request` blank. Attach the main assembly-notes file to the
order's message/assembly thread.

### Main assembly form

| PCBWay field | Select or enter |
|---|---|
| `Assembly Service` | **Yes / checked** |
| Service option | `Turnkey` — PCBWay supplies parts |
| `Board type` | `Single pieces` |
| `Assembly side(s)` | `Both sides` — bottom-side SMD plus top-side `JS1` and `RE1` THT |
| `Quantity` | `5 pcs` |
| `Do you accept alternatives/substitutes made in China?` | `Yes`; only for BOM rows marked `Substitution=YES` |
| `Through-Hole Parts` | `2` |
| `Function test` | `No` |
| `Conformal coating` | `No` |
| `Firmware loading` | `No` |

Leave the optional Unique/SMT/BGA estimate fields blank; PCBWay explicitly
allows that and will price from the uploaded files. Expected CPL placements
are 121 translucent or 101 opaque. `C25`, `D1`, and `J2` remain DNP. In
`Detailed information of assembly`, enter: `Standard PCBWay assembly process.
Use exact manufacturer/MPN for BOM rows marked Substitution=NO. For rows marked
YES, use the cheapest part meeting the full Approved_Alternates contract and
footprint. Follow attached MAIN assembly notes.`

These are the same standard via selections PCBWay used for the fabricated v5
board. The v6 ECO adds no via-in-pad geometry. Do not submit a custom hole
allowlist.

## Order 2 — auxiliary board

| PCBWay upload | File |
|---|---|
| `Gerbers file` | `aux/UPLOAD-GERBERS.zip` |
| Assembly `BOM` | `aux/UPLOAD-BOM.csv` |
| Assembly `Pick and Place/CPL` | `aux/UPLOAD-CPL.csv` |
| CAM/assembly message attachment | `aux/PCBWAY-ASSEMBLY-NOTES.md` |

### Auxiliary PCB form

| PCBWay field | Select or enter |
|---|---|
| `Board type` | `Single pieces` |
| `Different design` | `1` |
| `Size (single)` | `50.0 x 31.0 mm` rectangle |
| `Quantity (single)` | `5 pcs` |
| `Layers` | `2 Layers` |
| `Material` | `FR-4` |
| `FR4-TG` | Standard/default `TG 130-140` |
| `Thickness` | `1.6 mm` |
| `Min track/spacing` | `6/6mil` |
| `Min hole size` | `0.25mm` |
| `Solder mask` | `Green` |
| `Silkscreen` | `White` |
| `Surface finish` | `HASL with lead` |
| Accept PCBWay's discretionary free `HASL` to `ENIG` upgrade | **No / unchecked**; keep the selected leaded-HASL process fixed |
| `Via process` | `Tenting vias` for ordinary vias; Gerbers remain authoritative |
| `Finished copper` | `1 oz Cu` |
| `Remove product No.` | `Yes (extra+$1.5)` |
| Additional Options — `Via in pad` | **Yes / checked** |
| Additional Options — `All vias filled with resin and capped` | **No / unchecked** |
| SMD-Stencil `Order together with PCB` | **No / unchecked**; PCBWay still uses its production stencil for turnkey assembly |

Leave `Other special request` blank. Attach the auxiliary assembly-notes file
to the order's message/assembly thread.

### Auxiliary assembly form

| PCBWay field | Select or enter |
|---|---|
| `Assembly Service` | **Yes / checked** |
| Service option | `Turnkey` — PCBWay supplies parts |
| `Board type` | `Single pieces` |
| `Assembly side(s)` | `Top side` |
| `Quantity` | `5 pcs` |
| `Do you accept alternatives/substitutes made in China?` | `Yes`; only for BOM rows marked `Substitution=YES` |
| `Through-Hole Parts` | `0` |
| `Function test` | `No` |
| `Conformal coating` | `No` |
| `Firmware loading` | `No` |

Leave the optional Unique/SMT/BGA estimate fields blank. Expected CPL
placements are 29. `J2`, `J4`, and remote pouch thermistor `TH1` remain DNP.
In `Detailed information of assembly`, enter: `Standard PCBWay assembly
process. Use exact manufacturer/MPN for BOM rows marked Substitution=NO. For
rows marked YES, use the cheapest part meeting the full Approved_Alternates
contract and footprint. Follow attached AUX assembly notes.`

The standard `Via in pad = Yes` selection applies to the auxiliary board's
deliberate via-in-pad and exposed-pad thermal geometry. Do not submit a custom
hole allowlist or select blanket all-via filling.

Each board folder here holds exactly its four upload files; there is nothing else to upload.

## Evidence boundary

- Main ERC: 0 errors; 338 embedded-symbol/library mismatches and 24
  library-symbol issues. Auxiliary ERC: 0 errors; 65 embedded-symbol/library
  mismatches, nine library-link issues, and two intentional
  `PWR_FLAG`-to-VBAT pin-type warnings. These warning counts are preserved,
  not filtered into a false zero-warning claim.
- Both PCB DRCs have 0 errors and 0 unconnected items, and both boards'
  zones are freshly filled (no isolated copper). The main PCB is public v5.8
  plus only the audited v6 ECO: ten added parts and five changed pad nets,
  plus three front-silkscreen texts and the 1.64 mm `VBUS` stub. The two main
  population variants share the same Gerbers.
- BOM rows marked `Substitution=NO` include every fit- or function-critical
  part that v5.8 locked: RE1 Bourns `PEC11R-4215F-S0024`, JS1, the Kailh
  sockets, the BOOT/RESET tacts, both LED types, F1 and the QSPI flash, each
  as the exact part v5.8 used, with no alternates. Do not let a substitution
  policy override them.
- The six-wire magnetic base connector is wired after PCBA. Follow the exact
  contact order and magnet polarity in `../mechanical/BOM.csv` and
  `../mechanical/README.md`. The connector sits off the
  rotation centre, so a tray seated rotated 180 degrees touches no contact,
  and the contact order keeps the connector itself from putting 5 V on a logic
  pin or ground. That does not protect the boards' J2 solder pads: 5 V sits
  2.54 mm from raw RP2040 GPIOs (main J2.7 `GP28` between J2.6 and J2.8;
  auxiliary pad 4 `MAIN_SCL` next to pad 6), so one solder bridge puts 5 V on
  the RP2040. **Before the first attach, check both boards with a
  multimeter:** no continuity between any two adjacent harness pads
  (explicitly main J2.6-J2.7, J2.7-J2.8 and auxiliary 4-6) and none between
  each 5 V pad and GND. Keep the contact faces clean: the magnets attract steel
  debris, and a bridge across P5-P6 of the detached base makes it wake-cycle
  and drain its battery.
- The host-compiled production policy core and HID map pass 278 direct
  functional checks and 36 boundary cases. The actual QMK adapter passes 81
  host-emulation checks and the actual nRF adapter passes 155, with only their
  QMK/Zephyr platform APIs mocked. Both frozen RP2040 UF2s execute under
  `rp2040js` and pass 110/110 real-binary checks. The production core also
  executes under Zephyr/Twister/QEMU ARM and passes all 278 checks. Pinned
  builds produce both RP2040 QMK UF2 variants and the nRF52840 Zephyr HEX.
  This proves compile/link integration and the shared C policy, including
  dead-pack charging authorization independent of nRF readiness; neither
  target has been flashed, paired, or exercised on the actual hardware.
- Two on-paper risks to check first on hardware: with no base attached, the
  main board drops out when `USB_FUSED` falls below the TPS2116 threshold
  (3.505–4.245 V), earlier than v5.8; and a fully loaded base startup may
  exceed the AP22653A's 2 ms minimum fault-blanking time and latch the base
  output off. Details are under "Known limits" in `../README.md`.
- The electrical sweeps are schematic/connectivity, data-sheet-corner, state,
  and fault-contract checks. Invalid ngspice waveforms are excluded. The
  optional PSpice decks remain unexecuted because they are incomplete for the
  system and cannot replace first-article measurements.
- The required pack class is a protected two-wire 1S 103450, at least 2000mAh,
  4.2V charge, fixed verified PH2 polarity, 0–45°C charge rating, and at least
  a 2A PCM/leads/connector path. Exact purchased-pack PCM behavior, polarity,
  dimensions, leads, and NTC bond require incoming/first-article qualification.
- Detached auxiliary battery drain has not been measured. The CAD's +7mm
  wedge increase and 14N closing-force target are provisional first-article
  choices, not verified requirements.
- Both PCB orders use `HASL with lead`; the finished PCBAs are therefore not
  lead-free or RoHS-compliant. ENIG is not required by any selected footprint
  and is not part of this order contract.
- The exact package inputs were hash-reviewed before publication. PCBWay's CAM
  confirmations and your own first-article qualification still come after
  upload and fabrication.
