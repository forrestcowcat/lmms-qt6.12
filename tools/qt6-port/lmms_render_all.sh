#!/bin/bash
# Qt port portions Copyright (c) 2026 Forrest Cowcat.
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# Based on LMMS (GNU GPL version 2 or later).
# Third-party libraries used by this port (Qt, ...) remain
# the copyright of their original authors, under their own licenses.
#
# 如果我是dj 你会爱我吗
# If I were a DJ, would you love me?
#
# @forrestcowcat | Spotify: ... | ASOT 1251: ...
# https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
# https://www.youtube.com/watch?v=rkD7QUqlqDw
# "To John Ioannidis, your code fire burns forever in this repository."
#
# lmms_render_all.sh <lmms binary> <projects dir> <out dir> <home dir>
# Renders every .mmp/.mmpz under <projects dir> to 32-bit float WAV and prints
# one md5 line per project (or FAIL). Used to compare the original and the port.
LMMS=$1; SRC=$2; OUT=$3; H=$4
mkdir -p "$OUT" "$H"
find "$SRC" -name '*.mmp' -o -name '*.mmpz' | sort | while read -r p; do
	n=$(basename "$p"); n=${n%.*}
	if HOME="$H" QT_QPA_PLATFORM=offscreen timeout 600 "$LMMS" --allowroot render "$p" -f wav -a -o "$OUT/$n.wav" > "$OUT/$n.log" 2>&1 && [ -s "$OUT/$n.wav" ]; then
		echo "$(md5sum < "$OUT/$n.wav" | cut -c1-32) $n"
	else
		echo "FAIL $n"
	fi
done
