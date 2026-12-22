/*
 * FontHelper.h - Header function to help with fonts
 *
 * Copyright (c) 2005-2008 Tobias Doerffel <tobydox/at/users.sourceforge.net>
 *
 * This file is part of LMMS - https://lmms.io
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
 *
 * You should have received a copy of the GNU General Public
 * License along with this program (see COPYING); if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301 USA.
 *
 */

/* Qt port (1.3.0.04), requested by Forrest Cowcat: the font rules of Ardour
 * Florida Edition (Original Mix 9.10.0.31, gtkmm2ext/ytk_text.cc
 * system_font), so that LMMS's text looks like Ardour's:
 *  - one family, the system's own (Segoe UI on Windows) - Qt's default font,
 *    nothing to set; no fonts of the program's own;
 *  - four sizes from the system's own size N: small N - 1, normal N,
 *    large 1.5 N, huge 3 N (Windows at 100 %: 8 / 9 / 13.5 / 27 pt);
 *  - digits of one width ("tnum", Qt 6.7 and later), so numbers do not jump.
 * LMMS's three named sizes (in pixels) are the original's design sizes: they
 * pick the size, as Ardour's original point sizes do. Any other pixel size
 * is made to fit a shape (a key, a note, a graph) and stays as it is, as in
 * Ardour ("a size in pixels is left as it is").
 * The original had only adjustedToPixelSize (set the pixel size).
 */

#ifndef LMMS_GUI_FONT_HELPER_H
#define LMMS_GUI_FONT_HELPER_H

#include <QApplication>
#include <QFont>
#include <QFontDatabase>

constexpr int DEFAULT_FONT_SIZE = 12;
constexpr int SMALL_FONT_SIZE = 10;
constexpr int LARGE_FONT_SIZE = 14;

namespace lmms::gui
{

//! Ardour's four sizes (system_font_tier) -- requested by Forrest Cowcat
enum class FontTier { Small, Normal, Large, Huge };

//! the size an original size picks, in points (96 dpi: 1 px = 0.75 pt). Ardour's limits; 7.5 pt itself is
//! small here, because LMMS's SMALL_FONT_SIZE is exactly 10 px = 7.5 pt -- requested by Forrest Cowcat
inline FontTier fontTier(double points)
{
	if (points <= 7.5) { return FontTier::Small; }
	if (points < 10.5) { return FontTier::Normal; }
	if (points < 17.5) { return FontTier::Large; }
	return FontTier::Huge;
}

//! the system's own size N in points (9 on Windows), if the system says none -- requested by Forrest Cowcat
inline double systemFontPointSize()
{
	const double n = QFontDatabase::systemFont(QFontDatabase::GeneralFont).pointSizeF();
	return n > 0 ? n : 9.0;
}

//! small N - 1, normal N, large 1.5 N, huge 3 N -- requested by Forrest Cowcat
inline double fontTierPointSize(FontTier tier)
{
	const double n = systemFontPointSize();
	switch (tier)
	{
		case FontTier::Small: return n - 1.0;
		case FontTier::Normal: return n;
		case FontTier::Large: return n * 1.5;
		case FontTier::Huge: return n * 3.0;
	}
	return n;
}

//! digits of one width (OpenType "tnum") -- requested by Forrest Cowcat
inline QFont withTabularDigits(QFont font)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	font.setFeature(QFont::Tag("tnum"), 1);
#endif
	return font;
}

//! the font at one of the four sizes, with one-width digits -- requested by Forrest Cowcat
inline QFont adjustedToFontTier(QFont font, FontTier tier)
{
	font.setPointSizeF(fontTierPointSize(tier));
	return withTabularDigits(font);
}

// Convenience method to set the font size in pixels
// Qt port: LMMS's named sizes -> the four sizes; other pixel sizes stay -- requested by Forrest Cowcat
inline QFont adjustedToPixelSize(QFont font, int size)
{
	if (size == SMALL_FONT_SIZE || size == DEFAULT_FONT_SIZE || size == LARGE_FONT_SIZE)
	{
		return adjustedToFontTier(font, fontTier(size * 0.75));
	}
	font.setPixelSize(size);
	return withTabularDigits(font);
}

} // namespace lmms::gui

#endif // LMMS_GUI_FONT_HELPER_H
