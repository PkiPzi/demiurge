#!/bin/bash
# usage: tools/cut_sprite.sh <name> <generated image file>
# Cuts a sprite from its plain white background (flood fill from the edges), trims it, and saves assets/sprites/<name>.png.
# <name> is one of the files listed in tools/SPRITES.md; the game paints that species from the file the next time it starts.
cd "$(dirname "$0")/.."
f="$2"
magick "$f" -alpha set -bordercolor white -border 2 -fuzz 8% -fill none -floodfill +0+0 white -floodfill +1000+0 white -floodfill +0+1000 white -shave 2 -trim +repage -resize '480x480>' assets/sprites/$1.png
echo "$1 $(magick identify -format '%wx%h' assets/sprites/$1.png)"
