# Use RetroModern's code in your firmware

Add tape instruments, a piano, string machines, 16 effects or a set of drum kits to your own FM-1 firmware. Everything here runs live on the FM-1, and none of it needs samples.

**On this page:** [Before you start](#before-you-start) · [Instruments](#instruments) · [RetroFi effects](#retrofi-effects) · [Drum kits](#drum-kits) · [Visuals](#visuals) · [Finding out what cut the sound](#finding-out-what-cut-the-sound) · [What we learned](#what-we-learned) · [Where everything is](#where-everything-is)

RetroModern shares its sequencer, song mode, reverb, voice budget, crash recovery and web pages with Hyperlands. [Hyperlands' developer page](https://github.com/brian-cervino/hyperlands/blob/main/DEVELOPERS.md) explains those.

Is something unclear or wrong? [Ask a question](https://github.com/brian-cervino/retromodern/issues/new?template=question.yml).

## Before you start

**License.** RetroModern is GPL-3.0-only. You can use its code in your project if your project is GPL-3.0 too and keeps the credits. A few files have other licenses, which [LICENSING.md](LICENSING.md) lists.

**What it fits into.** The code expects [Felucca](https://github.com/hugelton/Felucca)'s tracks, voices and parameters, so it's easiest to use in a firmware built on Felucca.

**How to add a piece**

1. Take it from [a release](https://github.com/brian-cervino/retromodern/releases), so you know it has been tested.
2. Read the comment at the top of the file. It says what the code does and what each knob changes.
3. Copy the file and include it in the same place. The whole firmware is compiled as one file, so the order matters.
4. Copy its test and run it on your computer.
5. Measure it on a real FM-1. Numbers from a computer are only a guide.

## Instruments

All four are in `styles/retromodern/`, and `engines.c` includes them. `STYLE_ENGINES` and the lines around it in `style.h` add them to the firmware's list of engines, with their cost in the voice budget.

| Engine | What you get | File | One voice on the FM-1 |
| --- | --- | --- | --- |
| TAPES | Tape flute, strings, cellos, horns and a choir of four singers | `eng_tapes.c` | about 3% of the CPU |
| PIANO | Two grands, an upright, a harpsichord, a clavinet and an electric piano | `eng_piano.c` | about 6% |
| ETHER | A string machine that can drift from violins to a choir | `eng_strings.c` | about 7.5% |
| SHINE | A string machine with one ensemble and phaser for the whole track | `eng_strings.c` | about 4.5% |

We measured these with GLO > INFO on an FM-1 in build 0.7. The concert grand and the electric piano came later and haven't been measured on their own.

**How TAPES works.** It stores how loud each of a recording's first ten harmonics is, 20 times a second, and rebuilds the sound from that. A whole instrument takes a little over 1 KB. `tapes/gen_tapes.py` makes the tables.

**How PIANO works.** Each note is up to eleven groups of overtones. Each group is slightly sharp and fades at its own speed, and a hammer knock starts the note. `piano/gen_piano.py` makes the tables from five recorded notes.

**Tests:** `sh styles/retromodern/tapes/tapes_test.sh`. Add `cost` to count how much work each engine does.

ETHER and SHINE are based on the work of 3dSam and zvenson. Please [credit them](styles/retromodern/CREDITS.md) if you use these.

## RetroFi effects

`styles/retromodern/effect.c` has 16 effects, one for each track at a time.

| Kind | Effects |
| --- | --- |
| Wear the sound out | VINYL, WORN, GRAMO, TOY |
| Move it | DRIFT, DOUBLE, FLANGE, ROTARY, DEEP |
| Play in time with the song | THROB, SWEEP, CHOP, SLAP, BACK, GATE, SKIP |

- They use 8 KB of memory for each track.
- They sit where Felucca has its SLICER. `firmware/src/effect_slot.h` lists the functions the firmware calls, so you can write your own set and put it in the same place.
- Changing from one effect to another fades, so it doesn't click.
- VINYL and GRAMO never repeat exactly. Each scratch lasts a few turns, comes round a little early or late, and fades away.

**Tests:** `sh tests/style_test.sh retromodern` runs `tests/effect_test.c`, which works for any set of effects.

## Drum kits

`styles/retromodern/kits.py` describes eight kits of our own: BIG ROOM, DEAD ROOM, THRIFT, RHYTHM BOX, POSTCARD, CLICKS, SKIPPING and PAPER. ANALOG 80, RHYTHM 78, ELECTRO 09, NEON 84 and SK-ONE come from Hyperlands.

Each drum is a short recipe of tones, noise and filters that the FM-1 plays live. `tools/gen_kv_tables.py` turns the recipes into tables for `firmware/src/kv_voice.c`.

A firmware can hold 12 of these kits beside SK-ONE.

## Visuals

`styles/retromodern/look/` draws the five visuals, the track list and the menus.

- `pictures.h` draws the visuals. Each pixel is one byte, either one of ten colors or a mix of two, so shapes have clean edges and a frame is quick to send. The FM-1 has no memory for a full-color frame.
- `colours.h` gives every visual its own colors, which the menus use too.
- `contrast.py` checks that all the lettering is easy to read.
- The visuals react to 48 frequency bands, to each track's notes and to the keys you press.

**Tests:** `sh styles/retromodern/look/look_test.sh` draws every menu in every visual.

## Finding out what cut the sound

An average CPU number won't tell you why the sound dropped out for a few milliseconds. `firmware/src/ow_cuts.c` keeps a record of the worst moments, with the time each track, the effects and the screen took. You read it on the FM-1 in GLO > INFO with KNOB 3. Turn it on with `STYLE_CUT_LOG`.

**Test:** `tests/cuts_test.c`.

## What we learned

- **Divide the work by measured time.** The FM-1 has two processor cores. We used to share the tracks between them by estimated cost, and one core could run late while the other had time left. Now `mix_split` in `firmware/src/fx.c` uses the time each track really took.
- **Bigger pieces of sound leave more room for a busy moment.** RetroModern makes sound 5.8 ms at a time, where Hyperlands uses 2.9 ms. Keys respond 3 to 6 ms later, and we couldn't feel it. The setting is `STYLE_HALF_FRAMES`.
- **Keep drive off pure sounds that play chords.** It distorts all of a track's notes together, so an organ chord turns rough.
- **Rounding makes hiss.** Two places in the stereo path dropped a few bits, which added noise to the sides only. Keep those bits until the end.
- **Test with quick, overlapping notes.** Some engines only misbehaved when a note started while the last one was still ringing. See `STYLE_FRESH_NOTES`.
- **Watch for stray knob clicks.** A click that arrived in the middle of a screen update could change a hidden setting. `tests/knob_late_test.c` checks for it.

## Where everything is

| Folder | What's in it |
| --- | --- |
| `styles/retromodern/` | Everything that makes it RetroModern. Start with `style.h`. |
| `styles/retromodern/memory.json` | How it splits the FM-1's memory between code and sound. Without the file, it's Hyperlands' split. |
| `styles/retromodern/sounds/` | Tables made by the tools. Change `library.py`, not these. |
| `styles/retromodern/guide/` | The manual, and the tool that takes its pictures from the firmware |
| `styles/retromodern/home/` | The home page's songs, and the tool that records them |
| `firmware/src/` | The parts shared with Hyperlands, on top of Felucca |
| `firmware/src/smk_*` | What the SMK-37 has and the FM-1 doesn't: its keys, pads, faders, wheels, pedal and MIDI OUT. `store_map.h` says where each keyboard keeps its songs. |
| `styles/hyperlands/` | Hyperlands' own files. RetroModern uses what it doesn't replace. |
| `web/` | The install page, editor, sequencer and browser version |
| `tests/`, `tools/` | The tests, and the tools that build everything |

## Credits

RetroModern is built on Hyperlands and on Felucca by Leo Kuroshita (Hügelton Instruments). [README.md](README.md#credits-and-license), [THIRD_PARTY.md](THIRD_PARTY.md) and [CREDITS.md](CREDITS.md) name everyone whose work is in it.
