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
# requested by Forrest Cowcat (1.3.0.04): "把界面风格跟ardour那边对齐" - writes
# data/themes/default/style.css in Ardour Florida Edition's Cowcat Blue, from the
# ORIGINAL LMMS style sheet, the way Ardour's tools/gen_cowcat_blue.py makes
# cowcat_blue_theme.cc from the original dark-ardour.colors. The colour values
# come from include/CowcatBlue.h (one place for the style sheet and the code).
#
# The rules, in this order, for every "selector { ... }" block:
#   1. KEEP: the instrument / effect plugins' own blocks (their knob colours go
#      with their background pictures) stay as they are - NOT PORTED YET, they
#      change when the plugins get their own look (Cowcat Bundle).
#   2. BODY: blocks whose whole body is replaced (buttons: flat Cowcat blue with
#      Ardour's rounded corners instead of LMMS's gradients).
#   3. PROPS: one property gets a new value (the role decides, not the colour:
#      LMMS's one green is "selected" in one place and "note" in another).
#   4. GREYS: every other opaque grey -> the Cowcat Blue layer of its role
#      (alpha kept). Black, white and see-through white/black overlays stay.
#   5. Other hues (automation purple, pattern teal, record red, oscilloscope
#      channels, ...) stay, as Ardour kept its alert colours. LMMS's own green
#      must be handled by rule 3 - the script stops if one is left.
#   ADD: declarations added to a block; APPEND: new blocks at the end.
# Font sizes are not touched: LmmsStyle converts them when it loads the sheet
# (FontHelper.h, the four sizes).
#
# usage: python3 tools/qt6-port/gen_cowcat_blue.py <original lmms source> <port>
import colorsys
import re
import sys

ORIG, PORT = sys.argv[1], sys.argv[2]

# ---- the colours, from include/CowcatBlue.h ---------------------------------
C = {}
for m in re.finditer(r"constexpr QRgb (\w+)\s*=\s*0x([0-9a-fA-F]{8});", open(PORT + "/include/CowcatBlue.h", encoding="utf-8").read()):
    C[m.group(1)] = "#" + m.group(2)[2:].upper()
for need in ("Background", "Backgroundest", "Background2", "TrackHeader", "WidgetBg", "WidgetGray", "BlueDarker",
             "Foreground", "Foreground2", "Midground", "Foregroundest", "Selection", "Pressed", "QtGreen", "LedAmber",
             "MeterGrey", "MeterRed", "AlertYellow", "AlertGreen", "AlertRuddy", "WidgetBlue",
             "GridLighter", "GridDarker", "GridBeat", "GridBar", "GridSeparator", "GridStep"):
    assert need in C, need
FG_SELECTED = C["Backgroundest"]  # gtk_fg_selected: text on the selection colour
# the editors' every-other-bar shade: white at this alpha over GridDarker gives GridLighter (+6 per channel)
SHADE = "rgba(255, 255, 255, 8)"
RADIUS = "3.5px"                  # Ardour's button corner (9.10.0.31); Qt's style sheets round it to whole pixels

# ---- 1. KEEP -----------------------------------------------------------------
KEEP = re.compile(r"TripleOscillatorView|KickerInstrumentView|AudioFileProcessorView|OrganicInstrumentView|Sf2InstrumentView|"
                  r"SfxrInstrumentView|OpulenzInstrumentView|SidInstrumentView|SlicerTView|WatsynView|MonstroView|"
                  r"NesInstrumentView|CompressorControlDialog|OscilloscopeGraph|FrequencyShifterControlDialog|VectorView")

# ---- 2. BODY -----------------------------------------------------------------
BUTTON = "\tborder: 1px solid {Backgroundest};\n\tborder-radius: %s;\n\tbackground: {WidgetBg};\n" % RADIUS
BODY = {
    # LMMS's "btn" push buttons
    "QPushButton#btn":
        "\tcolor: {Foreground};\n\tpadding: 2 4;\n" + BUTTON,
    "QPushButton#btn:hover":
        "\tbackground: {Background2};\n",
    "QPushButton#btn:pressed, QPushButton#btn:checked":
        "\tcolor: %s;\n\tbackground: {Pressed};\n" % FG_SELECTED,
    # the small track / stepper buttons
    "QPushButton#btn-stepper-down, QPushButton#btn-stepper-left, QPushButton#btn-stepper-right, QPushButton#btn-mute, "
    "QPushButton#btn-mute-inv:checked, QPushButton#btn-solo, lmms--gui--TrackOperationsWidget QPushButton":
        BUTTON,
    "QPushButton#btn-stepper-down:hover, QPushButton#btn-stepper-left:hover, QPushButton#btn-stepper-right:hover, "
    "QPushButton#btn-mute:hover, QPushButton#btn-solo:hover, lmms--gui--TrackOperationsWidget QPushButton:hover":
        "\tbackground: {Background2};\n",
    "QPushButton#btn-stepper-down:pressed, QPushButton#btn-stepper-left:pressed, QPushButton#btn-stepper-right:pressed, "
    "lmms--gui--TrackOperationsWidget QPushButton:pressed":
        "\tbackground: {Pressed};\n",
    # mute / solo on: Ardour's mute and solo buttons' "fill active"
    "QPushButton#btn-mute-inv, QPushButton#btn-mute:checked":
        "\timage: url(\"resources:speaker_slash.svg\");\n\tborder: 1px solid {Backgroundest};\n\tborder-radius: %s;\n"
        "\tbackground: {AlertYellow};\n" % RADIUS,
    "QPushButton#btn-solo:checked":
        "\tborder: 1px solid {Backgroundest};\n\tborder-radius: %s;\n\tbackground: {AlertGreen};\n" % RADIUS,
    # tool buttons (tool bars): flat, rounded; pressed and on (a chosen tool, an
    # open window) bright blue - "#46A0FF only for pressed / selected" (Forrest
    # 2026-11-25); a button's base is the Cowcat blue, only insensitive text is grey
    "QToolButton, QToolButton::menu-button":
        "\tmargin: 1px;\n\tpadding: 2px 2px 2px 2px;\n" + BUTTON + "\tfont-size:10px;\n\tcolor: {Foreground};\n",
    "QToolButton:hover":
        "\tborder: 1px solid {Backgroundest};\n\tborder-radius: %s;\n\tbackground: {Background2};\n" % RADIUS,
    "QToolButton:hover:checked":
        "\tborder: 1px solid {Backgroundest};\n\tborder-radius: %s;\n\tbackground: {Selection};\n\tcolor: %s;\n"
        % (RADIUS, FG_SELECTED),
    "QToolButton:pressed":
        "\tborder: 1px solid {Backgroundest};\n\tborder-radius: %s;\n\tbackground: {Pressed};\n\tcolor: %s;\n"
        % (RADIUS, FG_SELECTED),
    "QToolButton:checked":
        "\tborder: 1px solid {Backgroundest};\n\tbackground: {Selection};\n\tcolor: %s;\n" % FG_SELECTED,
    # track name buttons: the track header's navy, rounded
    "lmms--gui--TrackLabelButton":
        "\tbackground-color: {TrackHeader};\n\tborder: 1px solid {TrackHeader};\n\tborder-radius: %s;\n"
        "\tfont-size: 11px;\n\tfont-weight: normal;\n\tpadding: 2px 1px;\n" % RADIUS,
    "lmms--gui--TrackLabelButton:hover":
        "\tbackground: {TrackHeader};\n\tborder: 1px solid {Midground};\n\tborder-radius: %s;\n" % RADIUS,
    "lmms--gui--TrackLabelButton:pressed":
        "\tbackground: {Pressed};\n\tcolor: %s;\n\tborder-radius: %s;\n" % (FG_SELECTED, RADIUS),
    "lmms--gui--TrackLabelButton:checked":
        "\tborder: 1px solid {Selection};\n\tbackground: {Selection};\n\tcolor: %s;\n\tborder-radius: %s;\n" % (FG_SELECTED, RADIUS),
    "lmms--gui--TrackLabelButton:checked:pressed":
        "\tborder: 1px solid {Backgroundest};\n\tbackground: {Pressed};\n\tcolor: %s;\n\tfont-weight: solid;\n" % FG_SELECTED,
    # plugin browser entries
    "lmms--gui--PluginDescWidget":
        "\tborder: 1px solid {Backgroundest};\n\tborder-radius: %s;\n\tbackground-color: {WidgetBg};\n"
        "\tcolor: {Foreground};\n\tfont-weight: bold;\n\tmargin: 0px;\n" % RADIUS,
    "lmms--gui--PluginDescWidget:hover":
        "\tbackground: {Background2};\n\tcolor: {Foreground};\n",
}

# ---- 3. PROPS ----------------------------------------------------------------
P = {
    # selection: the bright blue, dark text (gtk_bg_selected / gtk_fg_selected)
    ("QTreeWidget::item:selected, QTreeWidget::branch:selected", "background-color"): "{Selection}",
    ("QLineEdit:focus", "border"): "1px solid {Selection}",
    ("QTextEdit, QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus", "selection-background-color"): "{Selection}",
    ("QMenu", "border-top"): "2px solid {Backgroundest}",  # colour only shows state (Forrest 2026-11-25): no green / blue line
    ("QMenu::item:selected", "color"): FG_SELECTED,
    ("QMenu::item:selected", "background-color"): "{Selection}",
    # piano roll: notes Qt green, selected notes LED amber (Forrest's waveform /
    # selected waveform colours); grid lines Ardour's major / minor / micro;
    # piano keys Ardour's piano key colours
    ("lmms--gui--PianoRoll", "qproperty-noteModeColor"): "{QtGreen}",
    ("lmms--gui--PianoRoll", "qproperty-noteColor"): "{QtGreen}",
    ("lmms--gui--PianoRoll", "qproperty-selectedNoteColor"): "{LedAmber}",
    ("lmms--gui--PianoRoll", "qproperty-ghostNoteColor"): "{WidgetGray}",
    ("lmms--gui--PianoRoll", "qproperty-barColor"): "{QtGreen}",
    # grid: FL Studio's look like the Song-Editor (08, requested by Forrest Cowcat; was 04's white lines)
    ("lmms--gui--PianoRoll", "background-color"): "{GridDarker}",
    ("lmms--gui--PianoRoll", "qproperty-backgroundShade"): SHADE,
    ("lmms--gui--PianoRoll", "qproperty-lineColor"): "{GridStep}",
    ("lmms--gui--PianoRoll", "qproperty-beatLineColor"): "{GridBeat}",
    ("lmms--gui--PianoRoll", "qproperty-barLineColor"): "{GridBar}",
    ("lmms--gui--PianoRoll", "qproperty-textColorLight"): "{QtGreen}",
    ("lmms--gui--PianoRoll", "qproperty-whiteKeyActiveBackground"): "{AlertRuddy}",
    ("lmms--gui--PianoRoll", "qproperty-blackKeyActiveBackground"): "{AlertRuddy}",
    ("lmms--gui--PianoRoll", "qproperty-whiteKeyInactiveBackground"): "{Foreground2}",
    ("lmms--gui--PianoRoll", "qproperty-blackKeyInactiveBackground"): "{Background2}",
    ("lmms--gui--PianoRoll", "qproperty-whiteKeyDisabledBackground"): "{Midground}",
    ("lmms--gui--PianoRoll", "qproperty-blackKeyDisabledBackground"): "{WidgetBg}",
    # automation editor: the same grid (08, requested by Forrest Cowcat)
    ("lmms--gui--AutomationEditor", "background-color"): "{GridDarker}",
    ("lmms--gui--AutomationEditor", "qproperty-backgroundShade"): SHADE,
    ("lmms--gui--AutomationEditor", "qproperty-lineColor"): "{GridStep}",
    ("lmms--gui--AutomationEditor", "qproperty-beatLineColor"): "{GridBeat}",
    ("lmms--gui--AutomationEditor", "qproperty-barLineColor"): "{GridBar}",
    # song editor / pattern editor tracks: FL Studio's playlist look - mid-tone cells in groups of 4 bars,
    # lines darker than the cells (06, requested by Forrest Cowcat; was white / light grey lines)
    ("lmms--gui--TrackContentWidget", "qproperty-lighterColor"): "{GridLighter}",
    ("lmms--gui--TrackContentWidget", "qproperty-darkerColor"): "{GridDarker}",
    ("lmms--gui--TrackContentWidget", "qproperty-coarseGridColor"): "{GridBar}",
    ("lmms--gui--TrackContentWidget", "qproperty-fineGridColor"): "{GridBeat}",
    ("lmms--gui--TrackContentWidget", "qproperty-horizontalColor"): "{GridSeparator}",
    # tabs: the selected tab is selected (bright blue, dark text)
    ("lmms--gui--TabWidget", "qproperty-tabSelected"): "{Selection}",
    ("lmms--gui--TabWidget", "qproperty-tabTextSelected"): FG_SELECTED,
    # a bar slider: Ardour's processor fader fill
    ("lmms--gui--BarModelEditor", "qproperty-backgroundBrush"): "{WidgetBg}",
    ("lmms--gui--BarModelEditor", "qproperty-barBrush"): "{WidgetBlue}",
    # mixer meters: below -18 dB amber, to -3 dB grey, white, red (Fader.cpp has the levels)
    ("lmms--gui--Fader", "qproperty-peakOk"): "{LedAmber}",
    ("lmms--gui--Fader", "qproperty-peakWarn"): "{MeterGrey}",
    ("lmms--gui--Fader", "qproperty-peakClip"): "{MeterRed}",
    # mixer strips: the navy behind them (Forrest 2026-11-25, "Ardour 4's navy behind mixer strips /
    # track headers"); the selected strip one layer lighter with a selected (blue) outline
    ("lmms--gui--MixerChannelView", "background"): "{TrackHeader}",
    ("lmms--gui--MixerChannelView", "qproperty-backgroundActive"): "{Background2}",
    ("lmms--gui--MixerChannelView", "qproperty-strokeOuterActive"): "{Selection}",
    ("lmms--gui--MixerChannelView", "qproperty-strokeOuterInactive"): "{WidgetGray}",
    # timeline: loop = Ardour's transport loop rect; the bar lines are ruler text
    ("lmms--gui--TimeLineWidget", "qproperty-inactiveLoopColor"): "{WidgetBg}",
    ("lmms--gui--TimeLineWidget", "qproperty-inactiveLoopBrush"): "{WidgetBg}",
    ("lmms--gui--TimeLineWidget", "qproperty-inactiveLoopInnerColor"): "{WidgetBg}",
    ("lmms--gui--TimeLineWidget", "qproperty-activeLoopColor"): "{WidgetBlue}",
    ("lmms--gui--TimeLineWidget", "qproperty-activeLoopBrush"): "{WidgetBlue}",
    ("lmms--gui--TimeLineWidget", "qproperty-activeLoopInnerColor"): "{WidgetBlue}",
    ("lmms--gui--TimeLineWidget", "qproperty-barLineColor"): "{Midground}",
    ("lmms--gui--TimeLineWidget", "qproperty-barNumberColor"): "{Foreground2}",  # Ardour's ruler text is the grey; over LMMS's loop bar it could not be read
    # clips: note clips Qt green; a selected clip LED amber
    ("lmms--gui--ClipView", "qproperty-selectedColor"): "{LedAmber}",
    ("lmms--gui--MidiClipView", "background-color"): "{QtGreen}",
    ("lmms--gui--MidiClipView", "qproperty-noteBorderColor"): "{QtGreen}",
    # sample clips: the waveform is Qt green (Ardour's waveform fill)
    ("lmms--gui--SampleClipView", "color"): "{QtGreen}",
    # envelope / LFO graphs and the main oscilloscope: LMMS's green -> Qt green
    ("lmms--gui--EnvelopeGraph", "qproperty-fullAmountColor"): "{QtGreen}",
    ("lmms--gui--LfoGraph", "qproperty-fullAmountColor"): "{QtGreen}",
    ("lmms--gui--Oscilloscope", "qproperty-leftChannelColor"): "{QtGreen}",
    # tool bars and the side bar: flat panels; the side bar's open page is selected
    ("QWidget#mainToolbar", "background"): "{Background}",
    ("QToolBar", "background"): "{Background}",
    ("lmms--gui--SideBar", "background"): "{Background}",
    ("lmms--gui--SideBar QToolButton:checked", "background"): "{Selection}",
    # windows inside the main window: the title bar in the layers
    ("lmms--gui--SubWindow", "color"):
        "qlineargradient(spread:reflect, x1:0, y1:0, x2:0, y2:1, stop:0 {Backgroundest}, stop:0.05 {WidgetBg}, stop:1 {Background})",
    ("lmms--gui--SubWindow", "qproperty-activeColor"):
        "qlineargradient(spread:reflect, x1:0, y1:0, x2:0, y2:1 stop:0 {Backgroundest}, stop:0.05 {Background2}, stop:1 {WidgetGray})",
    ("lmms--gui--SubWindow > QPushButton:hover", "border-radius"): RADIUS,
    # the program palette (Qt's own widgets): as Ardour's reset_gtk_theme
    ("lmms--gui--LmmsPalette", "qproperty-windowText"): "{Foreground}",
    ("lmms--gui--LmmsPalette", "qproperty-button"): "{Background}",
    ("lmms--gui--LmmsPalette", "qproperty-shadow"): "{Backgroundest}",
    ("lmms--gui--LmmsPalette", "qproperty-brightText"): "{WidgetBlue}",
    ("lmms--gui--LmmsPalette", "qproperty-highlight"): "{Selection}",
    ("lmms--gui--LmmsPalette", "qproperty-highlightedText"): FG_SELECTED,
}
ADD = {
    "QTreeWidget::item:selected, QTreeWidget::branch:selected": "\tcolor: %s;\n" % FG_SELECTED,
    "QTextEdit, QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus": "\tselection-color: %s;\n" % FG_SELECTED,
    # knobs: LMMS draws the pointer and the value arc in one colour - light grey, as Ardour's
    # knob pointer is light (widget:blue for them could not be read on the knob); the track
    # around in Ardour's knob arc colour (widget:blue). The original took both from the
    # palette's window text, LMMS's green
    "lmms--gui--Knob": "\tqproperty-lineActiveColor: {Foreground2};\n\tqproperty-arcActiveColor: {WidgetBlue};\n",
    # the program palette's insensitive text (Ardour 9.10.0.37)
    "lmms--gui--LmmsPalette": "\tqproperty-disabledText: {Midground};\n",
}
APPEND = ""

# ---- 4. GREYS (LMMS's grey -> the layer of its role) --------------------------
L = {k: k for k in ("Background", "Backgroundest", "Background2", "TrackHeader", "WidgetBg", "WidgetGray",
                    "BlueDarker", "Foreground", "Foreground2", "Midground")}
GREYS = {
    # entries, tooltips, the work area, borders, dark bars -> deepest
    "040506": "Backgroundest", "03060b": "Backgroundest", "080b12": "Backgroundest", "0e1218": "Backgroundest",
    "090909": "Backgroundest", "0c0d0f": "Backgroundest", "0c0e0f": "Backgroundest", "0e1012": "Backgroundest",
    "101213": "Backgroundest", "101314": "Backgroundest", "111314": "Backgroundest", "111811": "Backgroundest",
    "13161a": "Backgroundest", "181b1f": "Backgroundest", "1b1f22": "Backgroundest", "1e2226": "Backgroundest",
    # windows, panels, editor canvas, menus -> the panel layer
    "14151a": "Background", "141616": "Background", "14161a": "Background", "14171a": "Background",
    "15191c": "Background", "1d2122": "Background", "22252c": "Background", "262b30": "Background",
    "373f47": "Background", "434b57": "Background",
    # buttons and boxes on panels
    "1c1f24": "BlueDarker", "1e2326": "WidgetBg", "2a333b": "WidgetBg", "2e343b": "WidgetBg", "3d454f": "WidgetBg",
    "3f4750": "WidgetBg", "22262c": "WidgetBg", "292d33": "WidgetBg",
    "2f353b": "WidgetGray", "323940": "WidgetGray", "343840": "WidgetGray", "373d48": "WidgetGray",
    "3e474f": "WidgetGray", "4a515e": "WidgetGray",
    # track headers, the selected mixer strip
    "3b424a": "TrackHeader",
    # hover
    "3c444e": "Background2", "21272b": "Background2", "636c7a": "Background2", "7c8799": "Background2",
    # grey text, outlines, scroll bar handles, inactive knob lines
    "3c444c": "Midground", "485059": "Midground", "515459": "Midground", "515b66": "Midground",
    "5c6b7a": "Midground", "5d6b77": "Midground", "605b60": "Midground", "646464": "Midground",
    "778394": "Midground", "787878": "Midground", "7d7d7d": "Midground",
    # dimmer text, hovered scroll bar handle
    "909eb3": "Foreground2", "b8c4d1": "Foreground2", "c0c0c0": "Foreground2", "c8c8c8": "Foreground2",
    # text
    "d1d8e4": "Foreground",
}
LMMS_GREEN_HUE = (95, 165)  # LMMS's greens: hue in degrees; rule 3 must have taken them

COLOR = re.compile(r"#[0-9a-fA-F]{8}\b|#[0-9a-fA-F]{6}\b|#[0-9a-fA-F]{3}\b|rgba?\(\s*\d+\s*,\s*\d+\s*,\s*\d+\s*(?:,\s*[\d.]+%?\s*)?\)")


def parse(tok):
    t = tok.lower()
    if t.startswith("#"):
        h = t[1:]
        if len(h) == 3:
            h = "".join(c * 2 for c in h)
        return int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), (int(h[6:8], 16) if len(h) == 8 else 255), True
    n = re.findall(r"[\d.]+%?", t)
    a = 255
    if len(n) > 3:
        x = n[3]
        a = round(float(x[:-1]) * 2.55) if x.endswith("%") else (round(float(x) * 255) if "." in x and float(x) <= 1 else int(float(x)))
    return int(n[0]), int(n[1]), int(n[2]), a, False


def fill(s):
    return re.sub(r"\{(\w+)\}", lambda m: C[m.group(1)], s)


used = set()
problems = []


def map_color(tok, where):
    r, g, b, a, _ = parse(tok)
    key = "%02x%02x%02x" % (r, g, b)
    if key in ("000000", "ffffff", "f8f8ff"):
        return tok  # black and white (shadows, overlays, text on keys, the automation ghost notes) stay
    if key in GREYS:
        used.add(("grey", key))
        new = C[L[GREYS[key]]]
        if a == 255:
            return new
        return "rgba(%d, %d, %d, %d)" % (int(new[1:3], 16), int(new[3:5], 16), int(new[5:7], 16), a)
    h, l, s = colorsys.rgb_to_hls(r / 255, g / 255, b / 255)
    grey = max(r, g, b) - min(r, g, b) < 24 or s < 0.25
    if grey:
        problems.append("grey %s with no role (%s)" % (tok, where))
    elif LMMS_GREEN_HUE[0] <= h * 360 <= LMMS_GREEN_HUE[1] and s > 0.4:
        problems.append("LMMS green %s with no role (%s)" % (tok, where))
    return tok


src = open(ORIG + "/data/themes/default/style.css", encoding="utf-8").read()
out = []
pos = 0
for m in re.finditer(r"([^{}]*)\{([^{}]*)\}", src):
    out.append(src[pos:m.start()])
    pos = m.end()
    head, body = m.group(1), m.group(2)
    # the selector without the comments in front of it
    sel = " ".join(re.sub(r"/\*.*?\*/", "", head, flags=re.S).split())
    if KEEP.search(sel):
        out.append(m.group(0))
        continue
    if sel in BODY:
        used.add(("body", sel))
        body = "\n" + fill(BODY[sel])
    else:
        def decl(d):
            p = d.group(1).strip()
            k = (sel, p)
            if k in P:
                used.add(("prop", k))
                return d.group(1) + ": " + fill(P[k]) + d.group(3)
            return d.group(1) + ":" + COLOR.sub(lambda c: map_color(c.group(0), sel + " | " + p), d.group(2)) + d.group(3)
        # declarations only outside the comments (the comments have "Name: text" in them)
        parts = re.split(r"(/\*.*?\*/)", body, flags=re.S)
        body = "".join(x if x.startswith("/*") else re.sub(r"([\w-]+)\s*:(?!:)([^;{}]*?)(;|\n\s*(?=\}))", decl, x)
                       for x in parts)
    if sel in ADD:
        used.add(("add", sel))
        body = body.rstrip("\t ") + fill(ADD[sel])
    out.append(head + "{" + body + "}")
out.append(src[pos:])
css = "".join(out)

for k in BODY:
    if ("body", k) not in used:
        problems.append("BODY selector not found: " + k)
for k in P:
    if ("prop", k) not in used:
        problems.append("PROPS entry not found: %s | %s" % k)
for k in ADD:
    if ("add", k) not in used:
        problems.append("ADD selector not found: " + k)
if problems:
    sys.exit("gen_cowcat_blue.py:\n  " + "\n  ".join(problems))

note = ("/* Cowcat Blue (requested by Forrest Cowcat, 1.3.0.04): Ardour Florida Edition's colours.\n"
        " * GENERATED by tools/qt6-port/gen_cowcat_blue.py from the original LMMS style sheet and\n"
        " * include/CowcatBlue.h - do not edit; change the script and run it again. */\n\n")
css = css.replace("/********************\n * LMMS style sheet *\n ********************/\n",
                  "/********************\n * LMMS style sheet *\n ********************/\n" + note, 1) + APPEND
open(PORT + "/data/themes/default/style.css", "w", encoding="utf-8", newline="\n").write(css)
n_after = len({parse(t)[:4] for t in COLOR.findall(css)})
n_before = len({parse(t)[:4] for t in COLOR.findall(src)})
print("style.css: %d colours before, %d after (with the plugins' own %s)" % (n_before, n_after, "kept"))
