#!/bin/sh
# The overview video: home/make_video.sh WORKDIR SITE (after make_songs.sh WORKDIR PLUCKER; SITE: the built site, served from this computer; about 2 minutes) -> docs/retromodern/overview.mp4 and its pictures
#   video.c plays the song on the firmware, video_seq.py films the web sequencer, video.py makes the film in Docker (hl-video)
cd "$(dirname "$0")/../../.." || exit 1
R=$PWD; S=$(cd "${1:?a work folder}/songs" && pwd); W=$1/video; mkdir -p "$W/take" "$W/seq"; W=$(cd "$W" && pwd)
I="-Ifirmware/hal -Ifirmware/bsp/chip -Ifirmware/bsp/boards/fm1 -Ifirmware/src -Ibuild/style_retromodern/gen -Itests"
cc -O2 -w $I '-DSTYLE_H="../../styles/retromodern/style.h"' -o "$W/video" styles/retromodern/home/video.c -lm || exit 1
"$W/video" "$W/take" "$S/plucker.out" || exit 1
python3 -c 'import base64, json, sys; json.dump({"format": "hyperlands-song", "version": 1, "name": "PLUCKER", "data": base64.b64encode(open(sys.argv[1], "rb").read()).decode()}, open(sys.argv[2], "w"))' "$S/plucker.out" "$W/PLUCKER.hlsong"
python3 styles/retromodern/home/video_seq.py "$2" "$W/PLUCKER.hlsong" "$W/seq" || exit 1
film() { docker run --rm -v "$W":/w -v "$R":/r:ro hl-video python3 /r/styles/retromodern/home/video.py /w/take /w/seq "$@"; }
film /w/overview.mp4 && film x --poster /w && cp "$W/overview.mp4" "$W/overview.jpg" "$W/overview-play.jpg" docs/retromodern/
