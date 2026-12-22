// Qt port 1.3.0.05, requested by Forrest Cowcat: conversions that MSVC warned about (C4244 / C4305 / C4267) written out with casts or float literals; the values are the same as before
#include "ValueBuffer.h"

#include <algorithm>
#include <cmath>

namespace lmms
{


ValueBuffer::ValueBuffer(int length)
	: std::vector<float>(length)
{}

void ValueBuffer::fill(float value)
{
	std::ranges::fill(*this, value);
}

float ValueBuffer::value(int offset) const
{
	return at(offset % length());
}

const float *ValueBuffer::values() const
{
	return data();
}

float *ValueBuffer::values()
{
	return data();
}

int ValueBuffer::length() const
{
	return static_cast<int>(size());
}

void ValueBuffer::interpolate(float start, float end_)
{
	float i = 0;
	std::generate(begin(), end(), [&]() { return std::lerp(start, end_, i++ / length()); });
}


} // namespace lmms
