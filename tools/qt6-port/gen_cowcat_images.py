#!/usr/bin/env python3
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
# requested by Forrest Cowcat (1.3.0.04): the default theme's pictures that are
# LMMS green get the Cowcat Blue colour of their role (Ardour Florida Edition),
# made from the ORIGINAL pictures. Only the green pixels change: each takes the
# target's hue and saturation, and keeps its own light / dark shading (its
# lightness scaled so the picture's average green lands on the target's).
# Kept green, on purpose: the LCD digits (Ardour's clocks are green,
# theme:contrasting clock #78CD2F) and the green LEDs (Ardour's "led active",
# alert:green #3DCC4C). Not touched: the LMMS logo pictures (icon, splash).
#
# usage: python3 tools/qt6-port/gen_cowcat_images.py <original lmms source> <port>
# needs Pillow (pip install pillow)
import colorsys
import re
import sys

from PIL import Image

ORIG, PORT = sys.argv[1], sys.argv[2]
C = {}
for m in re.finditer(r"constexpr QRgb (\w+)\s*=\s*0x([0-9a-fA-F]{8});", open(PORT + "/include/CowcatBlue.h", encoding="utf-8").read()):
    C[m.group(1)] = "#" + m.group(2)[2:].upper()

IMAGES = {
    # knob bodies: Ardour's knob fill (widget:bg)
    "knob01.png": "WidgetBg", "knob02.png": "WidgetBg", "knob03.png": "WidgetBg", "knob05.png": "WidgetBg",
    # a pressed piano key (instrument window keyboard): Ardour's piano key highlight
    "black_key_pressed.png": "AlertRuddy", "white_key_pressed.png": "AlertRuddy",
    # "on" labels: selected
    "mixer_send_on.png": "Selection", "lfo_x1_active.png": "Selection", "lfo_x100_active.png": "Selection",
    "lfo_d100_active.png": "Selection",
    # slider grips: no state, so no colour - the dimmer text grey
    "main_slider.png": "Foreground2", "horizontal_slider.png": "Foreground2",
}
SVGS = {
    # the mixer fader's handle: its green gradient -> the dimmer text grey (Foreground2) and one step darker
    "fader_knob.svg": {"#0bd556": "Foreground2", "#08a342": "Midground"},
}
GREEN_HUE = (95, 165)


def hls(hexcolor):
    return colorsys.rgb_to_hls(int(hexcolor[1:3], 16) / 255, int(hexcolor[3:5], 16) / 255, int(hexcolor[5:7], 16) / 255)


def is_green(r, g, b):
    h, l, s = colorsys.rgb_to_hls(r / 255, g / 255, b / 255)
    return s > 0.25 and GREEN_HUE[0] <= h * 360 <= GREEN_HUE[1] and l > 0.03


for name, role in IMAGES.items():
    im = Image.open(ORIG + "/data/themes/default/" + name).convert("RGBA")
    px = im.load()
    w, hgt = im.size
    greens = [(x, y) for y in range(hgt) for x in range(w) if px[x, y][3] > 0 and is_green(*px[x, y][:3])]
    assert greens, name
    ref = sum(colorsys.rgb_to_hls(*(c / 255 for c in px[x, y][:3]))[1] for x, y in greens) / len(greens)
    th, tl, ts = hls(C[role])
    for x, y in greens:
        r, g, b, a = px[x, y]
        l = colorsys.rgb_to_hls(r / 255, g / 255, b / 255)[1]
        nr, ng, nb = colorsys.hls_to_rgb(th, min(1.0, l * tl / ref), ts)
        px[x, y] = (round(nr * 255), round(ng * 255), round(nb * 255), a)
    im.save(PORT + "/data/themes/default/" + name, optimize=True)
    print("%-26s %4d green pixels -> %s %s" % (name, len(greens), role, C[role]))

for name, colours in SVGS.items():
    s = open(ORIG + "/data/themes/default/" + name, encoding="utf-8").read()
    for old, role in colours.items():
        assert re.search(re.escape(old), s, re.I), (name, old)
        s = re.sub(re.escape(old), C[role], s, flags=re.I)
    open(PORT + "/data/themes/default/" + name, "w", encoding="utf-8", newline="\n").write(s)
    print("%-26s %s" % (name, ", ".join("%s -> %s" % (o, C[r]) for o, r in colours.items())))
