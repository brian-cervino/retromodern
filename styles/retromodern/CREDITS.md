# RetroModern: what its own engines and pictures are made from

**TAPES** (`eng_tapes.c`) is our own code (GPL-3.0). Its flute, strings, cellos and horns are a model learned from four notes of
[VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE) by Versilian Studios, recorded by Sam Gossner and Simon Dalzell,
**CC0 1.0** (its LICENSE read at the source, Dec 22, 2026). The firmware holds the model, not the recordings. The four notes were taken as
[FMTRON](https://github.com/Tower0fSilence/FMtron) had prepared them (`tapes/recordings.json`; `tapes/gen_tapes.py` makes the model).
CC0 asks for no credit; we give it anyway. The choir comes from no recording.

**PIANO** (`eng_piano.c`) is our own code (GPL-3.0). GRAND and UPRITE are a model learned from five notes of the grand piano in
[VCSL](https://github.com/sgossner/VCSL) by Versilian Studios (Sam Gossner), **CC0 1.0** (`assets/samples-cc0/ATTRIBUTION.txt`;
`piano/gen_piano.py` makes the model). The firmware holds the model, not the recordings. HARPSI and CLAV come from no recording.

**ETHER** (`eng_strings.c`) follows the STRINGS engine of [ETHER 1.9](https://github.com/lelacnoir-lab/Ether-FM1), Copyright (C) 2026 3dSam
(Clipper), **GPL-3.0-only**: its three swayed copies of each register, its six voicings and its drive, on our own base and with our own knobs.

**SHINE** (`eng_strings.c`) follows [Shine On 3.5](https://github.com/zvenson/shineon) by zvenson, **GPL-3.0-only**: its registers, ensemble and
phaser, rewritten in floating point for this firmware.

**PHASE, LOFI and WHEEL** are from [Felucca-Engines](https://github.com/hugelton/Felucca-Engines), Copyright (C) 2026 Leo Kuroshita
(@kurogedelic), Hügelton Instruments, **MIT**; **VOICE** is Felucca's (GPL-3.0). `eng_lofi.c` and `eng_wheel.c` are our copies, their changes
noted at the top. Every sound they play here is ours (`library.py`).

**Its visuals** (`look/`) are our own code (GPL-3.0). They use the small maths functions (sines, square roots, rounding) of
[h1](https://github.com/jakehandy/h1), Copyright (c) 2026 Jake Handy, **MIT** (`LICENSES/MIT-h1.txt`), from `firmware/src/ow_gfx.c`. The rest
of that file, h1's vector drawing, is in the shared source for Hyperlands' worlds and is left out of RetroModern's firmware.
