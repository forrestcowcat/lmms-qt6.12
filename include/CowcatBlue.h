/*
 * Qt port portions Copyright (c) 2026 Forrest Cowcat.
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Based on LMMS (GNU GPL version 2 or later).
 * Third-party libraries used by this port (Qt, ...) remain
 * the copyright of their original authors, under their own licenses.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 */

/* NEW FILE - no original.
 * requested by Forrest Cowcat (1.3.0.04): the Cowcat Blue colours of Ardour
 * Florida Edition (Original Mix, 9.10.0.31 / .36), so that LMMS looks the
 * same. Every value is the one in Ardour's qt6_ardour/cowcat_blue_theme.cc;
 * the comment names Ardour's colour and what it is used for there.
 *
 * tools/qt6-port/gen_cowcat_blue.py reads this file to write
 * data/themes/default/style.css, so the style sheet and the C++ code take
 * their colours from one place. Keep one "constexpr QRgb name = 0xAARRGGBB;"
 * per line - the script parses that form.
 */

#ifndef LMMS_GUI_COWCAT_BLUE_H
#define LMMS_GUI_COWCAT_BLUE_H

#include <QRgb>

namespace lmms::gui::CowcatBlue
{

// the layers (Forrest 2026-11-25, sampled from his Consed screenshots)
constexpr QRgb Background    = 0xff161b24; // theme:bg / neutral:background - windows, panels, editor canvas
constexpr QRgb Backgroundest = 0xff0f131b; // neutral:backgroundest / theme:bg2 - borders, rulers, entries, tooltips
constexpr QRgb Background2   = 0xff334055; // neutral:background2 - the hover layer
constexpr QRgb TrackHeader   = 0xff304057; // theme:bg1 - track headers (Ardour 4's navy)
constexpr QRgb WidgetBg      = 0xff232b39; // widget:bg - buttons: the Cowcat blue
constexpr QRgb WidgetGray    = 0xff2b3443; // widget:gray - one step lighter than a button
constexpr QRgb BlueDarker    = 0xff1c2330; // widget:blue darker
constexpr QRgb Foreground    = 0xffe6edf5; // neutral:foreground - text
constexpr QRgb Foreground2   = 0xffb8c2cf; // neutral:foreground2 - dimmer text, minor grid lines
constexpr QRgb Midground     = 0xff68707c; // neutral:midground - grey text, insensitive text, micro grid lines
constexpr QRgb Foregroundest = 0xffffffff; // neutral:foregroundest - major grid lines
constexpr QRgb Selection     = 0xff46a0ff; // theme:contrasting selection (gtk_bg_selected) - selected
constexpr QRgb Pressed       = 0xff46a0ff; // cowcat:pressed - a button while it is pressed

// Forrest's colours (2026-11-25)
constexpr QRgb QtGreen       = 0xff41cd52; // cowcat:waveform - waveforms (here also notes and note clips)
constexpr QRgb LedAmber      = 0xffffc400; // cowcat:led amber - selected waveforms / selection; meters below -18 dB
constexpr QRgb MeterGrey     = 0xffd0d0d0; // meter color2-5 - meters from -18 to -3 dB
constexpr QRgb MeterWhite    = 0xffffffff; // meter color6-7 - meters from -3 to 0 dB, the peak hold bar
constexpr QRgb MeterRed      = 0xffff0000; // meter color8-9 - meters above 0 dB

// the original's colours that Cowcat Blue keeps, for the roles LMMS has too
constexpr QRgb AlertYellow   = 0xffe0e000; // alert:yellow - mute button: fill active
constexpr QRgb AlertGreen    = 0xff3dcc4c; // alert:green - solo button: fill active
constexpr QRgb AlertRuddy    = 0xffbb2828; // alert:ruddy - piano key highlight
constexpr QRgb WidgetBlue    = 0xff526d94; // widget:blue - transport loop rect, processor fader fill, bright colour

// Song-Editor grid, FL Studio's playlist look in the Cowcat Blue hue (Qt port 1.3.0.06, requested by
// Forrest Cowcat: "白线太抢眼了 ... 按真正的fl studio 智能适配"). FL draws its grid lines darker than the
// cells, not brighter; these keep FL's lightness and saturation and take Cowcat Blue's hue (215 deg).
constexpr QRgb GridLighter   = 0xff343f4e; // grid:lighter - every other group of 4 bars (FL #34444E)
constexpr QRgb GridDarker    = 0xff2e3948; // grid:darker - the groups between (FL #2E3E48)
constexpr QRgb GridBeat      = 0xff101b2a; // grid:beat - lines inside a bar (FL #10202A)
constexpr QRgb GridBar       = 0xff000206; // grid:bar - bar lines (FL #000006)
constexpr QRgb GridSeparator = 0xff00060f; // grid:separator - the line under each track (FL #00060F)

// Piano roll / automation editor grid in the same FL look (Qt port 1.3.0.08, requested by Forrest Cowcat:
// the two editors still had 04's white lines). Cells GridDarker, every other bar GridLighter (the editors'
// backgroundShade), beat lines GridBeat, bar lines GridBar; the quantization lines and the key-row lines,
// which the Song-Editor does not have, take the step between the cells and the beat lines.
constexpr QRgb GridStep      = 0xff1f2a39; // grid:step - quantization and key-row lines (halfway GridDarker - GridBeat)

} // namespace lmms::gui::CowcatBlue

#endif // LMMS_GUI_COWCAT_BLUE_H
