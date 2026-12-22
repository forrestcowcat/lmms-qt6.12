// Qt port 1.3.0.05, requested by Forrest Cowcat: test tool, not part of LMMS. Renders every .ds file under a folder
// with DrumSynth (stereo, 44100 Hz) and prints frames + MD5, to compare two versions of DrumSynth.cpp.
#include <QCoreApplication>
#include <QDirIterator>
#include <QCryptographicHash>
#include <cstdio>
#include "DrumSynth.h"
int main(int argc, char** argv) {
	QCoreApplication app(argc, argv);
	QDirIterator it(argv[1], {"*.ds"}, QDir::Files, QDirIterator::Subdirectories);
	QStringList files; while (it.hasNext()) files << it.next(); files.sort();
	for (const QString& f : files) {
		lmms::DrumSynth ds; int16_t* wave = nullptr;
		int n = ds.GetDSFileSamples(f, wave, 2, 44100);
		QByteArray h = n > 0 && wave ? QCryptographicHash::hash(QByteArray(reinterpret_cast<char*>(wave), n * 4), QCryptographicHash::Md5).toHex() : QByteArray("none");
		std::printf("%d %s %s\n", n, h.constData(), qPrintable(QString(f).remove(0, QString(argv[1]).size())));
		delete[] wave;
	}
}
