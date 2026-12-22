/*
 * ValueBuffer.h - a container class for passing buffers of model values around
 *
 * Copyright (c) 2014 Vesa Kivimäki <contact/dot/diizy/at/nbl/dot/fi>
 * Copyright (c) 2008-2014 Tobias Doerffel <tobydox/at/users.sourceforge.net>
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

#ifndef LMMS_VALUE_BUFFER_H
#define LMMS_VALUE_BUFFER_H

#include <vector>

#include "lmms_export.h"

namespace lmms
{


// Qt port, requested by Forrest Cowcat: the functions defined in the .cpp are exported one by one instead of
// the whole class. A whole exported class makes MSVC ask for its standard-library members to be exported too
// (C4251); plugins only call these functions, the rest is inline.
class ValueBuffer : public std::vector<float>
{
public:
	ValueBuffer() = default;
	LMMS_EXPORT ValueBuffer(int length);

	LMMS_EXPORT void fill(float value);

	LMMS_EXPORT float value(int offset ) const;

	LMMS_EXPORT const float * values() const;
	LMMS_EXPORT float * values();
	
	LMMS_EXPORT int length() const;

	LMMS_EXPORT void interpolate(float start, float end);
};


} // namespace lmms

#endif // LMMS_VALUE_BUFFER_H
