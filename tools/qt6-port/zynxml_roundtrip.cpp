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
// zynxml_roundtrip <preset|project> <list of input files> <output dir>
// Loads every input into a fresh ZynAddSubFX (preset: into part 0; project: the whole master from an
// LMMS-embedded ZynAddSubFX-data file) and saves the master again. Built once against the original
// Zyn XML code and once against the rewritten one; the outputs must be byte-identical.
#include "LocalZynAddSubFx.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char** argv)
{
	if (argc != 4) { std::cerr << "usage: zynxml_roundtrip <preset|project> <list> <outdir>\n"; return 2; }
	const std::string mode = argv[1];
	std::ifstream list(argv[2]);
	const std::filesystem::path outdir = argv[3];
	std::filesystem::create_directories(outdir);
	std::string in;
	int n = 0;
	while (std::getline(list, in))
	{
		if (in.empty()) { continue; }
		std::cerr << "#" << n << " " << in << "\n";
		lmms::LocalZynAddSubFx z;
		z.setSampleRate(44100);
		z.setBufferSize(256);
		if (mode == "preset")
		{
			z.loadPreset(in, 0);
		}
		else
		{
			// loadXML deletes its input file (LMMS passes a temporary file)
			const std::filesystem::path tmp = outdir / "input.tmp";
			std::filesystem::copy_file(in, tmp, std::filesystem::copy_options::overwrite_existing);
			z.loadXML(tmp.string());
		}
		char name[32];
		std::snprintf(name, sizeof(name), "%05d.xml", n++);
		z.saveXML((outdir / name).string());
	}
	std::cout << n << " files\n";
	return 0;
}
