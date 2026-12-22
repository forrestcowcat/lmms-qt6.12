// Qt port 1.3.0.05, requested by Forrest Cowcat: conversions that MSVC warned about (C4244 / C4305 / C4267) written out with casts or float literals; the values are the same as before
/*
	Clip.cc
	
	Copyright 2003-7 Tim Goetze <tim@quitte.de>
	
	http://quitte.de/dsp/

	simple oversampled hard clipper

*/
/*
	This program is free software; you can redistribute it and/or
	modify it under the terms of the GNU General Public License
	as published by the Free Software Foundation; either version 2
	of the License, or (at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program; if not, write to the Free Software
	Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA
	02111-1307, USA or point your web browser to http://www.gnu.org.
*/

#include "basics.h"

#include "Clip.h"
#include "Descriptor.h"

void
Clip::init()
{
	gain = 1;

	threshold[0] = static_cast<sample_t>(-.9);
	threshold[1] = static_cast<sample_t>(+.9);

	/* going a bit lower than nominal with fc */
	double f = .5 * M_PI / static_cast<double>(OVERSAMPLE); // explicit cast: C++20 deprecates enum/float arithmetic -- requested by Forrest Cowcat
	
	/* construct the upsampler filter kernel */
	DSP::sinc (f, up.c, FIR_SIZE);
	DSP::kaiser<DSP::apply_window> (up.c, FIR_SIZE, 6.4);

	/* copy upsampler filter kernel for downsampler, make sum */
	double s = 0;
	for (int i = 0; i < up.n; ++i)
		down.c[i] = up.c[i],
		s += up.c[i];
	
	/* scale downsampler kernel for unity gain */
	s = 1 / s;
	for (int i = 0; i < down.n; ++i)
		down.c[i] = static_cast<sample_t>(down.c[i] * (s));

	/* scale upsampler kernel for unity gain */
	s *= static_cast<double>(OVERSAMPLE); // explicit cast: C++20 deprecates enum/float arithmetic -- requested by Forrest Cowcat
	for (int i = 0; i < up.n; ++i)
		up.c[i] = static_cast<sample_t>(up.c[i] * (s));
}

inline sample_t
Clip::clip (sample_t a)
{
	if (a < threshold[0])
		return threshold[0];
	if (a > threshold[1])
		return threshold[1];
	return a;
}

template <sample_func_t F>
void
Clip::one_cycle (int frames)
{
	sample_t * s = ports[0];

	double g = getport (1);
	double gf;
	if (g == gain_db)
		gf = 1;
	else
	{
		gain_db = static_cast<sample_t>(g);
		sample_t g = static_cast<sample_t>(DSP::db2lin (gain_db));
		gf = pow (g / gain, 1 / (double) frames);
	}

	sample_t * d = ports[2];
	*ports[3] = OVERSAMPLE;

	for (int i = 0; i < frames; ++i)
	{
		sample_t a = gain * s[i];

		a = down.process (clip (up.upsample (a)));

		for (int o = 1; o < OVERSAMPLE; ++o)
			down.store (clip (up.pad (o)));

		F (d, i, a, static_cast<sample_t>(adding_gain));

		gain = static_cast<sample_t>(gain * (gf));
	}
}

/* //////////////////////////////////////////////////////////////////////// */

PortInfo
Clip::port_info [] = 
{
	{
		"in",
		INPUT | AUDIO,
		{BOUNDED, -1, 1}
	}, {
		"gain (dB)",
		INPUT | CONTROL,
		{BOUNDED | DEFAULT_1, -72, 72}
	}, {
		"out",
		OUTPUT | AUDIO,
		{0}
	}, {
		"latency",
		OUTPUT | CONTROL,
		{0}
	}
};

template <> void
Descriptor<Clip>::setup()
{
	UniqueID = 1771;
	Label = "Clip";
	Properties = HARD_RT;

	Name = CAPS "Clip - Hard clipper, 8x oversampled";
	Maker = "Tim Goetze <tim@quitte.de>";
	Copyright = "GPL, 2003-7";

	/* fill port info and vtable */
	autogen();
}

