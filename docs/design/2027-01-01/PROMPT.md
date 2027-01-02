# Funky Moose depth concept v1

Generated with the built-in Imagegen tool on 2027-01-01. Concept only; the rendered metal, lighting and knobs are not implemented in the plugin.

Reference: `docs/verification/2026-12-31-release-1.42.0/classic-1440.png`.
Output: `funky-moose-depth-mockup-v1.png`.

## Prompt

Use case: ui-mockup. Make ONE polished full-interface design mockup for the existing 'FUNKY MOOSE' bass amplifier VST plugin. The supplied screenshot is the reference for product identity, signal chain, complete control inventory and overall layout, not a request to reproduce its flat material finish. Evolve it into a distinctive premium boutique bass head with much more convincing physical depth and character while remaining a practical readable audio-plugin UI. Wide landscape roughly 16:9, perfectly straight front-facing, full UI visible edge to edge, no laptop, no DAW frame, no perspective mockup, no surrounding commentary. Keep brushed dark gunmetal, charcoal, cyan accents and warm amber accents, with an etched moose-antler emblem. Think substantial machined faceplate, restrained chamfered module frames, recessed glass displays, tactile knurled dark knobs with readable pointers and bright ticks, quiet static shadows and warm amber mechanical rocker switches, subtle fine metal grain, a few precise fasteners; avoid smeared bloom, excess neon, distressed grunge or ornamental clutter. Much stronger visual hierarchy and generous spacing. Clear sharp industrial sans-serif typography. Header: FUNKY MOOSE / BASS STRATEGY, compact LIVE, SOUND REFINED, preset Default, SAVE and Skin controls. Second row retains signal-chain nodes IN > GATE > COMP > OCT > ENV > AMP > PHASER > CHORUS > CAB > OUT. Main row: large AMP panel on left with GAIN BASS MID TREBLE VOLUME knobs, SAG and LOW CUT / TUBE / SLAP / GATE switches; CABINET / IR panel on right with an inset cyan frequency-response display and an UNMISTAKABLE dedicated always-visible selection strip labelled OFF | 4x10 | 1x15 | CUSTOM IR, 4x10 highlighted, plus separate LOAD IR button and IR MIX knob. No menus drawn over the interface. Compressor row below: INPUT, THRESH, MAKEUP, ATTACK, RELEASE, DRY/WET, RATIO and amber PUNCH. Lower row of four clear compact effect bays OCTAVER, ENVELOPE, PHASER, CHORUS matching the reference controls. Bottom master strip with crisp INPUT and OUTPUT meters, THICK, MONO, DI / AMP BLEND, large MASTER knob and MOJO LO / MOJO HI. Do not invent extra processors, microphones or acoustic-room features. Do not claim phase correction is already implemented, no performance numbers or version claim. The design is a concept, preserve the existing functions. Make a coherent, beautifully tactile, credible high-end instrument rather than a generic futuristic dashboard.

## Implementation constraints

If approved, cache static material/shadow artwork; do not add per-frame rotary blur work. Keep parameter IDs, keyboard/host access, clear state highlights and readable contrast at 1024 and 1440 widths. The engineering cabinet-selector repair is separate from implementing this visual concept.

## Subsequent approval

Uwe approved this direction in the same session: “ok mach weiter , und ja so soll der amp aussehen!!”. Native implementation follows its material direction while retaining the existing host controls. See `../../BASS_CAB_DESIGN_2027-01-01.md` for engineering status and actual editor screenshots; this generated PNG remains a concept artifact.
