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
// DataAuditTest <folder>: loads every bundled data file under <folder> the way LMMS does -- samples through
// SampleDecoder, projects/templates/presets through DataFile, each .xpf into a new instrument track, images
// through QImage -- and prints what fails to load, comes out silent or loads the wrong instrument.
// Build: copy into tests/src/core/, add it to LMMS_TESTS in tests/CMakeLists.txt and add "Qt6::Gui -rdynamic"
// to that file's target_link_libraries (plugins need the exported symbols), then
//   LMMS_PLUGIN_DIR=<build>/plugins QT_QPA_PLATFORM=offscreen <build>/tests/DataAuditTest data
#include <QCoreApplication>
#include <QDirIterator>
#include <QGuiApplication>
#include <QImage>
#include <QDebug>
#include <cstdio>
#include "ConfigManager.h"
#include "Engine.h"
#include "AudioEngine.h"
#include "DataFile.h"
#include "SampleDecoder.h"
#include "InstrumentTrack.h"
#include "Instrument.h"
#include "Song.h"
using namespace lmms;
int main(int argc, char** argv)
{
	QGuiApplication app(argc, argv);
	ConfigManager::inst();
	Engine::init(true);
	setvbuf(stdout, nullptr, _IONBF, 0);
	const QString root = argv[1];
	int n[8] = {}, bad[8] = {};
	QDirIterator it(root, QDir::Files, QDirIterator::Subdirectories);
	while (it.hasNext())
	{
		const QString f = it.next();
		const QString ext = QFileInfo(f).suffix().toLower();
		if (ext == "ogg" || ext == "flac" || ext == "wav" || ext == "ds")
		{
			++n[0];
			auto r = SampleDecoder::decode(f);
			if (!r || r->data.empty()) { ++bad[0]; std::printf("SAMPLE FAIL %s\n", qPrintable(f)); }
			else
			{
				float peak = 0; double sum = 0; for (auto& fr : r->data) { peak = std::max({peak, std::abs(fr[0]), std::abs(fr[1])}); sum += std::abs(fr[0]); }
				if (ext == "ds") { std::printf("DS %zu %.6f %.3f %s\n", r->data.size(), peak, sum, qPrintable(f)); }
				if (peak == 0.f) { ++bad[0]; std::printf("SAMPLE SILENT %s (%zu frames)\n", qPrintable(f), r->data.size()); }
				if (!(peak < 1e3f)) { ++bad[0]; std::printf("SAMPLE HUGE %s peak %g\n", qPrintable(f), peak); }
			}
		}
		else if (ext == "xpf" || ext == "mpt" || ext == "mmp" || ext == "mmpz")
		{
			++n[1];
			DataFile d(f);
			if (d.content().isNull() || (d.head().isNull() && ext != "xpf")) { ++bad[1]; std::printf("DATAFILE FAIL %s\n", qPrintable(f)); }
			if (ext == "xpf")
			{
				Engine::audioEngine()->requestChangeInModel();
				auto* t = dynamic_cast<InstrumentTrack*>(Track::create(Track::Type::Instrument, Engine::getSong()));
				t->replaceInstrument(DataFile(f));
				const QString name = t->instrument() ? t->instrument()->nodeName() : QString("(none)");
				std::printf("XPF %s %s\n", qPrintable(name), qPrintable(f));
				if (!t->instrument() || name == "dummyinstrument" || name.isEmpty()) { ++bad[1]; std::printf("XPF NOT LOADED %s\n", qPrintable(f)); }
				delete t;
				Engine::audioEngine()->doneChangeInModel();
			}
		}
		else if (ext == "png" || ext == "svg")
		{
			++n[2];
			QImage img(f);
			if (img.isNull()) { ++bad[2]; std::printf("IMAGE FAIL %s\n", qPrintable(f)); }
		}
	}
	std::printf("samples %d bad %d / datafiles %d bad %d / images %d bad %d\n", n[0], bad[0], n[1], bad[1], n[2], bad[2]);
	return 0;
}
