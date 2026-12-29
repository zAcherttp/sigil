#!/bin/sh
# shot.sh NAME [args]: renders one frame offscreen to build/shots/NAME.png
n=$1; shift
./build/sigil "$@" --headless-render "build/shots/$n.png" --frames ${FRAMES:-16} && sips -Z 1180 "build/shots/$n.png" >/dev/null
