# The work of others in RetroModern

RetroModern is built on [Hyperlands](https://github.com/brian-cervino/hyperlands), which is built on [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments). Both are GPL-3.0. Each engine below keeps its own license and copyright notice in its files.

## Engines in the firmware

| Engine | From | Author | License | Files |
| --- | --- | --- | --- | --- |
| PROPHET | [Guru-600](https://github.com/MarcGoudy/guru-600) | Marc Massé | GPL-3.0 | `firmware/src/eng_p600.c` |
| JUNO | [FM-106](https://github.com/PatttF/fm-106) | PatttF | GPL-3.0 | `firmware/src/fm106/`, `eng_juno.c` |
| SUPERSAW | [M-vance / JT-80x0](https://github.com/bk40-home/M-vance) | bk40-home | GPL-3.0 | `firmware/src/eng_jp.c` |
| FMINI | [FMini-1](https://github.com/ruppert/fmini-1) | ruppert | GPL-3.0 | `firmware/src/eng_fmini.c`, `fmini/` |
| OBERVAVE | [OberVave](https://github.com/zvenson/obervave) | zvenson | GPL-3.0 | `firmware/src/eng_obv.c` |
| ETHER | [Ether 1.9](https://github.com/lelacnoir-lab/Ether-FM1), its STRINGS engine | 3dSam (Clipper) | GPL-3.0 | `styles/retromodern/eng_strings.c` |
| SHINE | [Shine On 3.5](https://github.com/zvenson/shineon) | zvenson | GPL-3.0 | `styles/retromodern/eng_strings.c` |
| PHASE, LOFI, WHEEL | [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) | Leo Kuroshita | MIT | `firmware/engines/`, and our changed copies `styles/retromodern/eng_lofi.c`, `eng_wheel.c` |
| VOICE | Felucca | Leo Kuroshita | GPL-3.0 | `firmware/src/eng_formant.c` |
| FM6 | Felucca, with msfa from [Dexed](https://github.com/asb2m10/dexed) | Leo Kuroshita, Google Inc. and Pascal Gauthier | GPL-3.0, msfa Apache-2.0 | `firmware/src/eng_fm6.c`, `fm6_core.c` |

TAPES and PIANO are RetroModern's own engines (GPL-3.0).

## Sounds

RetroModern's 235 sounds are in `styles/retromodern/library.py`. Many of the PROPHET, JUNO, SUPERSAW, FMINI and OBERVAVE sounds started from those projects' factory sounds and were changed. The others are RetroModern's own.

## Recordings that TAPES and PIANO were modeled on

Both are by [Versilian Studios](https://versilian-studios.com/) and free to use (CC0 1.0).

- TAPES learned its flute, strings, cellos and horns from four notes of [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE), recorded by Sam Gossner and Simon Dalzell and prepared by [FMTRON](https://github.com/Tower0fSilence/FMtron).
- PIANO learned its grands and upright from five notes of the grand piano in [VCSL](https://github.com/sgossner/VCSL).

The firmware holds what was learned from them, not the recordings. [RetroModern's credits](styles/retromodern/CREDITS.md) have the details.

## Drawing

The visuals are RetroModern's own. They use math functions from [h1](https://github.com/jakehandy/h1) by Jake Handy (MIT, `firmware/src/ow_gfx.c`, license in `LICENSES/MIT-h1.txt`). The lettering is [Inter Tight](https://github.com/rsms/inter-tight) (SIL OFL 1.1).

## The SMK-37

| What | From | Author | License |
| --- | --- | --- | --- |
| The keyboard's hardware layer and its update loader, `firmware/bsp-smk37/` | [felucca-bsp](https://github.com/hugelton/felucca-bsp), branch `smk37-inhouse` | charlesvestal, keremimo and the authors in its `NOTICE` | MPL-2.0 |
| The screen's voltages and brightness curves, in `firmware/src/lcd.c` | [smk37_open](https://github.com/m-vave/smk37_open) | M-VAVE | GPL-3.0 |
| The order of the pads' lights, checked against it | [Felucca for the SMK-37](https://github.com/genkigenki/Felucca/tree/smk37) | makkuro (genkigenki) | GPL-3.0 |

makkuro's guide [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) (CC BY-NC 4.0) told us how the two keyboards differ. None of its text is here.

## In this repository but not in the firmware

These are part of the source shared with Hyperlands and Felucca. RetroModern's firmware leaves them out.

| What | From | Author | License | Files |
| --- | --- | --- | --- | --- |
| MONO | [MONODRONE](https://github.com/monoeater/FM-1_Monodrone) | Michael (monoeater) | MPL-2.0 | `firmware/src/monodrone/`, `eng_mono.c` (GPL-3.0) |
| DRONE, ENSEMB | [Caravel](https://github.com/bonszaimusic/caravel) | bonszaimusic | GPL-3.0 | `firmware/src/caravel/`, `eng_caravel.c` |

[CREDITS.md](CREDITS.md) lists everything that is in Felucca, and [LICENSING.md](LICENSING.md) says which license covers what.
