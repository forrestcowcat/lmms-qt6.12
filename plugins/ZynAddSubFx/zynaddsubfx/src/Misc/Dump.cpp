// Qt port 1.3.0.06, requested by Forrest Cowcat: the note dump writes through a std::ofstream (fopen / fprintf / ctime are MSVC C4996); same text
/*
  ZynAddSubFX - a software synthesizer

  Dump.cpp - It dumps the notes to a text file

  Copyright (C) 2002-2005 Nasca Octavian Paul
  Author: Nasca Octavian Paul

  This program is free software; you can redistribute it and/or modify
  it under the terms of version 2 of the GNU General Public License
  as published by the Free Software Foundation.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License (version 2 or later) for more details.

  You should have received a copy of the GNU General Public License (version 2)
  along with this program; if not, write to the Free Software Foundation,
  Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307 USA
*/
#include <stdlib.h>
#include <QDateTime>
#include "Util.h"
#include "Dump.h"
#include <filesystem>

Dump dump;

Dump::Dump()
{
    tick = 0;
    k    = 0;
    keyspressed = 0;
}

Dump::~Dump()
{
    if(file.is_open()) {
        int duration = static_cast<int>(tick * synth->buffersize_f / synth->samplerate_f);
        file << "\n# statistics: duration = " << duration << " seconds; keyspressed = " << keyspressed
             << "\n\n\n\n";
        file.close();
    }
}

void Dump::startnow()
{
    if(file.is_open())
        return;            //the file is already open

    if(config.cfg.DumpNotesToFile != 0) {
        // the path is UTF-8 (std::u8string), so names outside the ANSI code page open on Windows too
        const std::string &name = config.cfg.DumpFile;
        file.open(std::filesystem::path(std::u8string(name.begin(), name.end())),
                  (config.cfg.DumpAppend != 0) ? std::ios::app : std::ios::out);
        if(!file.is_open())
            return;
        if(config.cfg.DumpAppend != 0)
            file << "#************************************\n";

        // ctime()'s text, which ends with a new line
        file << "#date/time = " << QDateTime::currentDateTime().toString(Qt::TextDate).toStdString() << "\n\n";
        file << "#1 tick = " << synth->buffersize_f * 1000.0f / synth->samplerate_f << " milliseconds\n";
        file << "SAMPLERATE = " << synth->samplerate << "\n";
        file << "TICKSIZE = " << synth->buffersize << " #samples\n";
        file << "\n\nSTART\n";
    }
}

void Dump::inctick()
{
    tick++;
}


void Dump::dumpnote(char chan, char note, char vel)
{
    if(!file.is_open())
        return;
    if(note == 0)
        return;
    // the chars are numbers here (printf's %d), not characters
    if(vel == 0)
        file << "n " << tick << " -> " << int(chan) << ' ' << int(note) << " \n";    //note off
    else
        file << "N " << tick << " -> " << int(chan) << ' ' << int(note) << ' ' << int(vel) << " \n";  //note on

    if(vel != 0)
        keyspressed++;
#ifndef JACKAUDIOOUT
    if(k++ > 25) {
        file.flush();
        k = 0;
    }
#endif
}

void Dump::dumpcontroller(char chan, unsigned int type, int par)
{
    if(!file.is_open())
        return;
    switch(type) {
        case C_pitchwheel:
            file << "P " << tick << " -> " << int(chan) << ' ' << par << "\n";
            break;
        default:
            file << "C " << tick << " -> " << int(chan) << ' ' << type << ' ' << par << "\n";
            break;
    }
#ifndef JACKAUDIOOUT
    if(k++ > 25) {
        file.flush();
        k = 0;
    }
#endif
}
