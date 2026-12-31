# Build RetroModern

You need a Mac or Linux computer with [Docker](https://www.docker.com/products/docker-desktop/). On Apple silicon, turn on Rosetta in Docker Desktop's settings. The commands below are for a terminal.

RetroModern keeps Felucca's build, so many files are still called `felucca`. To only change sounds on your FM-1, use the [editor](https://brian-cervino.github.io/retromodern/webapp/editor/). You don't need to build anything.

## 1. Get the code

```
git clone --recurse-submodules https://github.com/brian-cervino/retromodern.git
cd retromodern
```

Three folders, `firmware/engines/`, `firmware/bsp/` and `firmware/bsp-smk37/`, come from other projects. GitHub's "Download ZIP" leaves them empty, so clone the code as above. If you already cloned it without them, run `git submodule update --init`.

## 2. Get JieLi's tools

The FM-1's chip is made by JieLi. You need its compiler and three files from its AC79 SDK. Neither is part of this repository.

```
tools/get_toolchain.sh
git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git ~/fw-AC79_AIoT_SDK
```

The first command puts the compiler in `~/.jieli/toolchain`. The build only uses three files of the SDK, all in `cpu/wl82/tools/`: `uboot.boot`, `cfg_tool.bin` and `cfg/eq_cfg_hw.bin`. It checks that each one is the version it expects.

## 3. Make the build image

You only do this once. The versions matter, because Pillow and fontTools draw the FM-1's lettering and icons into the firmware.

```
docker build --platform linux/amd64 -t retromodern-build - <<'END'
FROM debian:bookworm-slim
RUN apt-get update -qq && apt-get install -y -qq python3 python3-pip libraqm0 build-essential nodejs git
RUN pip3 install -q --break-system-packages Pillow==13.0.0 fonttools==4.69.1
END
```

## 4. Build the firmware

```
docker run --rm --platform linux/amd64 -v "$PWD:/work" -v "$HOME/.jieli:/jieli:ro" -v "$HOME/fw-AC79_AIoT_SDK:/sdk:ro" -w /work \
    -e STYLE=retromodern -e JIELI_TOOLCHAIN=/jieli/toolchain -e AC79_SDK=/sdk \
    retromodern-build python3 tools/build.py --release 1.0
```

This makes `build/felucca-1.0.fwsc`, the file you install, and `build/release-1.0/` with everything a release needs. The number after `--release` is the version shown on the FM-1. Give your own builds a name such as `1.0-mine`.

**Always include `STYLE=retromodern`.** This repository also holds Hyperlands, which RetroModern is built on, and that is what you get without it.

The build stops if the firmware doesn't fit or leaves too little memory free. Please don't lower those limits, because they keep the FM-1 stable.

## 5. Install your build

Make a copy of the website with your build in it, then open its install page in Chrome or Edge.

```
STYLE=retromodern python3 web/make_site.py build/felucca-1.0.fwsc 1.0 ../my-site
python3 -m http.server -d ../my-site 8000
```

Open <http://localhost:8000/webapp/installer/>. Save a backup of your songs and sounds before you install.

You install your own builds at your own risk. If an install fails and the FM-1 won't start, you can bring it back with an [FM-1 Transporter](https://github.com/kurogedelic/FM-1-transporter).

## Build the browser version and the sequencer

These run the firmware in a web browser. Build them before step 5 if you want them in your copy of the website.

```
docker run --rm -v "$PWD:/src" -w /src -e STYLE=retromodern -e EMU_VERSION=1.0 -e EMU_PREVIEW=0 \
    -e 'EMU_CFLAGS=-DFM1SK_UI=1 -DFM1SK_SONG=1' emscripten/emsdk:3.1.74 \
    sh -c 'sh web/emu/build.sh && sh web/sequencer/build.sh'
```

## Build it for an SMK-37

Get the code and the tools as above. Then build with `BOARD=smk37`. Add `MODEL=elite` for the Elite.

```
for model in pro elite; do
  docker run --rm --platform linux/amd64 -v "$PWD:/work" -v "$HOME/.jieli:/jieli:ro" -v "$HOME/fw-AC79_AIoT_SDK:/sdk:ro" -w /work \
      -e STYLE=retromodern -e BOARD=smk37 -e MODEL=$model -e JIELI_TOOLCHAIN=/jieli/toolchain -e AC79_SDK=/sdk \
      retromodern-build python3 tools/build.py --release 1.0
done
```

Each keyboard gets its own file, in `build/smk37/` and `build/smk37-elite/`. Put both on an install page:

```
STYLE=retromodern python3 web/make_smk.py build/smk37/felucca-smk37-1.0.fwsc build/smk37-elite/felucca-smk37-elite-1.0.fwsc 1.0 ../my-site/smk37
```

[The SMK-37 page](https://brian-cervino.github.io/retromodern/smk37/#backup) shows how to back up your keyboard and how to go back. The FM-1 Transporter is not for the SMK-37.

After a change, run its tests: `sh tests/run_smk.sh retromodern`.

## Run the tests

They run on your computer without an FM-1. Build the firmware first (step 4).

**After any change to RetroModern's own files** (`styles/retromodern/`), run these on a Mac:

```
sh tests/style_test.sh retromodern
sh styles/retromodern/tapes/tapes_test.sh
sh styles/retromodern/look/look_test.sh
```

They check every sound, kit, effect and pattern, the engines, and every menu in every visual. They also press random buttons for a while to look for crashes.

**After a change to anything else,** also run the shared tests. They use Hyperlands' sounds, so they need a plain build without `STYLE`, and they take a while.

```
docker run --rm --platform linux/amd64 -v "$PWD:/work" -v "$HOME/.jieli:/jieli:ro" -v "$HOME/fw-AC79_AIoT_SDK:/sdk:ro" -w /work \
    -e JIELI_TOOLCHAIN=/jieli/toolchain -e AC79_SDK=/sdk \
    retromodern-build sh -c 'python3 tools/build.py && sh tests/run_tests.sh'
```

Build RetroModern again afterwards.

## Change sounds, kits and the manual

| To change | Edit | Then run |
| --- | --- | --- |
| Sounds | `styles/retromodern/library.py` | `STYLE=retromodern python3 tools/gen_obv_lib.py`, `STYLE=retromodern python3 tools/trim_banks.py` and a build |
| Drum kits | `styles/retromodern/kits.py` | a build |
| RetroFi effects | `styles/retromodern/effect.c` | a build |
| Patterns, and what a new song starts with | `styles/retromodern/style.h` | a build |
| The manual | `styles/retromodern/guide/guide.html` | `python3 styles/retromodern/guide/make_guide.py --pdf` |

Add new sounds, kits, effects and patterns at the end of their lists. Saved songs store their numbers.

[Hyperlands' build guide](https://github.com/brian-cervino/hyperlands/blob/main/BUILDING.md) lists the build options both share.
