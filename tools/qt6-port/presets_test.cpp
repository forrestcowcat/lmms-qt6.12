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
 */
// presets_test <preset list> <outdir>: for each preset, (1) Zyn's preset files: ADsynth, SUBsynth,
// PADsynth, an envelope, an ADsynth voice (array section) and the filter are copied to named presets
// (minimal XML); (2) the clipboard: each is copied (full XML) and pasted into part 1; (3) gzip:
// part 0 is saved compressed (level 9) and loaded into part 2. Master saved after each preset; the
// files written must be identical between the original and the port.
#include "LocalZynAddSubFx.h"
#include "Misc/Config.h"
#include "Misc/Util.h"
#include "Misc/Master.h"
#include "Misc/Part.h"
#include "Params/ADnoteParameters.h"
#include "Params/SUBnoteParameters.h"
#include "Params/PADnoteParameters.h"
#include "Params/EnvelopeParams.h"
#include "Params/FilterParams.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs = std::filesystem;
int main(int argc, char** argv)
{
	std::ifstream list(argv[1]);
	const fs::path out = argv[2];
	fs::remove_all(out); fs::create_directories(out / "presets");
	std::string in; int n = 0;
	while (std::getline(list, in) && n < 120)
	{
		lmms::LocalZynAddSubFx z;
		z.setSampleRate(44100); z.setBufferSize(256);
		config.cfg.presetsDirList[0] = (out / "presets").string();
		z.loadPreset(in, 0);
		Master* m = z.master();
		Part* p0 = m->part[0]; Part* p1 = m->part[1]; Part* p2 = m->part[2];
		char name[32]; std::snprintf(name, sizeof(name), "p%03d", n);
		const std::string nm = name;
		p0->kit[0].adpars->copy((nm + "ad").c_str());
		p0->kit[0].subpars->copy((nm + "sub").c_str());
		p0->kit[0].padpars->copy((nm + "pad").c_str());
		p0->kit[0].adpars->GlobalPar.AmpEnvelope->copy((nm + "env").c_str());
		p0->kit[0].adpars->GlobalPar.GlobalFilter->copy((nm + "flt").c_str());
		p0->kit[0].adpars->setelement(0); p0->kit[0].adpars->copy((nm + "voice").c_str()); // array section (voice 1)
		p0->kit[0].adpars->setelement(0); p0->kit[0].adpars->copy(NULL); p1->kit[0].adpars->setelement(0); p1->kit[0].adpars->paste(0);
		// clipboard copy/paste (full XML)
		p0->kit[0].adpars->copy(NULL);   p1->kit[0].adpars->paste(0);
		p0->kit[0].subpars->copy(NULL);  p1->kit[0].subpars->paste(0);
		p0->kit[0].padpars->copy(NULL);  p1->kit[0].padpars->paste(0);
		p0->kit[0].adpars->GlobalPar.FreqEnvelope->copy(NULL); p1->kit[0].adpars->GlobalPar.AmpEnvelope->paste(0);
		// gzip round trip
		const int gz = config.cfg.GzipCompression;
		config.cfg.GzipCompression = 9;
		const std::string gzfile = (out / (nm + ".xiz")).string();
		p0->saveXML(gzfile.c_str());
		config.cfg.GzipCompression = gz;
		p2->loadXMLinstrument(gzfile.c_str());
		fs::remove(gzfile);
		m->saveXML((out / (nm + "-master.xml")).string().c_str());
		++n;
	}
	std::cout << n << " presets\n";
	return 0;
}
