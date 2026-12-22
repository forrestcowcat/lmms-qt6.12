// Qt port 1.3.0.06, requested by Forrest Cowcat: a binary std::ofstream instead of fopen (C4996); fixes the text-mode file and the mono RIFF size
/*
  Copyright (C) 2006 Nasca Octavian Paul
  Author: Nasca Octavian Paul
          Mark McCurry

  This program is free software; you can redistribute it and/or modify
  it under the terms of version 2 of the GNU General Public License
  as published by the Free Software Foundation.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License (version 2) for more details.

  You should have received a copy of the GNU General Public License (version 2)
  along with this program; if not, write to the Free Software Foundation,
  Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307 USA
*/

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include "WavFile.h"
#include <filesystem>
using namespace std;

WavFile::WavFile(string filename, int samplerate, int channels)
    :sampleswritten(0), samplerate(samplerate), channels(channels),
      // requested by Forrest Cowcat: binary (the original's fopen(..., "w") is text mode, which on Windows
      // writes 0x0D before every 0x0A byte of the samples and header), and the UTF-8 name opens as UTF-8
      file(std::filesystem::path(std::u8string(filename.begin(), filename.end())),
           std::ios::out | std::ios::binary | std::ios::trunc)

{
    if(file.is_open()) {
        cout << "INFO: Making space for wave file header" << endl;
        //making space for the header written at destruction
        char tmp[44];
        memset(tmp, 0, 44 * sizeof(char));
        file.write(tmp, 44);
    }
}

WavFile::~WavFile()
{
    if(file.is_open()) {
        cout << "INFO: Writing wave file header" << endl;

        // the header fields in the machine's byte order, as fwrite wrote them
        const auto put = [this](const void *p, std::streamsize n) {
            file.write(static_cast<const char *>(p), n);
        };
        unsigned int chunksize;
        file.seekp(0);

        put("RIFF", 4);
        // requested by Forrest Cowcat: the data size counts the real channels; the original always took 4 bytes
        // per frame (stereo), so a mono file (PADsynth's sample export) said it was twice as long
        chunksize = sampleswritten * 2 * channels + 36;
        put(&chunksize, 4);

        put("WAVEfmt ", 8);
        chunksize = 16;
        put(&chunksize, 4);
        unsigned short int formattag = 1;     //uncompresed wave
        put(&formattag, 2);
        unsigned short int nchannels = channels;     //stereo
        put(&nchannels, 2);
        unsigned int samplerate_ = samplerate;         //samplerate
        put(&samplerate_, 4);
        unsigned int bytespersec = samplerate * 2 * channels;         //bytes/sec
        put(&bytespersec, 4);
        unsigned short int blockalign = 2 * channels;    //2 channels * 16 bits/8
        put(&blockalign, 2);
        unsigned short int bitspersample = 16;
        put(&bitspersample, 2);

        put("data", 4);
        chunksize = sampleswritten * blockalign;
        put(&chunksize, 4);

        file.close();
    }
}

bool WavFile::good() const
{
    return file.is_open();
}

void WavFile::writeStereoSamples(int nsmps, short int *smps)
{
    if(file.is_open()) {
        file.write(reinterpret_cast<const char *>(smps), std::streamsize(nsmps) * 4);
        sampleswritten += nsmps;
    }
}

void WavFile::writeMonoSamples(int nsmps, short int *smps)
{
    if(file.is_open()) {
        file.write(reinterpret_cast<const char *>(smps), std::streamsize(nsmps) * 2);
        sampleswritten += nsmps;
    }
}
