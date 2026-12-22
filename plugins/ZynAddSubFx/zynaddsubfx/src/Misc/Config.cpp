/*
  ZynAddSubFX - a software synthesizer

  Config.cpp - Configuration file functions
  Copyright (C) 2003-2005 Nasca Octavian Paul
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
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>


#include "Config.h"
#include "ZynXml.h"
#include <QDomDocument> // ZynXml.h only declares the classes -- requested by Forrest Cowcat
#include <QtGlobal> // qEnvironmentVariable instead of getenv (C4996) -- Qt port 1.3.0.06, requested by Forrest Cowcat

using namespace std;

Config::Config()
{}
void Config::init()
{
    maxstringsize = MAX_STRING_SIZE; //for ui
    //defaults
    cfg.SampleRate      = 44100;
    cfg.SoundBufferSize = 256;
    cfg.OscilSize  = 1024;
    cfg.SwapStereo = 0;

    cfg.LinuxOSSWaveOutDev = new char[MAX_STRING_SIZE];
    snprintf(cfg.LinuxOSSWaveOutDev, MAX_STRING_SIZE, "/dev/dsp");
    cfg.LinuxOSSSeqInDev = new char[MAX_STRING_SIZE];
    snprintf(cfg.LinuxOSSSeqInDev, MAX_STRING_SIZE, "/dev/sequencer");

    cfg.DumpFile = "zynaddsubfx_dump.txt";

    cfg.WindowsWaveOutId = 0;
    cfg.WindowsMidiInId  = 0;

    cfg.BankUIAutoClose = 0;
    cfg.DumpNotesToFile = 0;
    cfg.DumpAppend      = 1;

    cfg.GzipCompression = 3;

    cfg.Interpolation = 0;
    cfg.CheckPADsynth = 1;
    cfg.IgnoreProgramChange = 0;

    cfg.UserInterfaceMode = 0;
    cfg.VirKeybLayout     = 1;
    winwavemax = 1;
    winmidimax = 1;
    //try to find out how many input midi devices are there
    winmididevices = new winmidionedevice[winmidimax];
    for(int i = 0; i < winmidimax; ++i) {
        winmididevices[i].name = new char[MAX_STRING_SIZE];
        for(int j = 0; j < MAX_STRING_SIZE; ++j)
            winmididevices[i].name[j] = '\0';
    }


//get the midi input devices name
    cfg.currentBankDir = "./testbnk";

    char filename[MAX_STRING_SIZE];
    getConfigFileName(filename, MAX_STRING_SIZE);
    readConfig(filename);

    if(cfg.bankRootDirList[0].empty()) {
        //banks
        cfg.bankRootDirList[0] = "~/banks";
        cfg.bankRootDirList[1] = "./";
        cfg.bankRootDirList[2] = "/usr/share/zynaddsubfx/banks";
        cfg.bankRootDirList[3] = "/usr/local/share/zynaddsubfx/banks";
#ifdef __APPLE__
        cfg.bankRootDirList[4] = "../Resources/banks";
#else
        cfg.bankRootDirList[4] = "../banks";
#endif
        cfg.bankRootDirList[5] = "banks";
    }

    if(cfg.presetsDirList[0].empty()) {
        //presets
        cfg.presetsDirList[0] = "./";
#ifdef __APPLE__
        cfg.presetsDirList[1] = "../Resources/presets";
#else
        cfg.presetsDirList[1] = "../presets";
#endif
        cfg.presetsDirList[2] = "presets";
        cfg.presetsDirList[3] = "/usr/share/zynaddsubfx/presets";
        cfg.presetsDirList[4] = "/usr/local/share/zynaddsubfx/presets";
    }
    cfg.LinuxALSAaudioDev = "default";
    cfg.nameTag = "";
}

Config::~Config()
{
    delete [] cfg.LinuxOSSWaveOutDev;
    delete [] cfg.LinuxOSSSeqInDev;

    for(int i = 0; i < winmidimax; ++i)
        delete [] winmididevices[i].name;
    delete [] winmididevices;
}


void Config::save()
{
    char filename[MAX_STRING_SIZE];
    getConfigFileName(filename, MAX_STRING_SIZE);
    saveConfig(filename);
}

void Config::clearbankrootdirlist()
{
    for(int i = 0; i < MAX_BANK_ROOT_DIRS; ++i)
        cfg.bankRootDirList[i].clear();
}

void Config::clearpresetsdirlist()
{
    for(int i = 0; i < MAX_BANK_ROOT_DIRS; ++i)
        cfg.presetsDirList[i].clear();
}

void Config::readConfig(const char *filename)
{
    // QDomDocument + zynxml instead of the XMLwrapper object -- requested by Forrest Cowcat
    QDomDocument doc;
    if(zynxml::load(doc, filename) < 0)
        return;
    const QDomElement xml = zynxml::root(doc);
    if(const QDomElement configurationXml = zynxml::branch(xml, "CONFIGURATION"); !configurationXml.isNull()) {
        cfg.SampleRate = zynxml::getpar(configurationXml, "sample_rate",
                                       cfg.SampleRate,
                                       4000,
                                       1024000);
        cfg.SoundBufferSize = zynxml::getpar(configurationXml, "sound_buffer_size",
                                            cfg.SoundBufferSize,
                                            16,
                                            8192);
        cfg.OscilSize = zynxml::getpar(configurationXml, "oscil_size",
                                      cfg.OscilSize,
                                      MAX_AD_HARMONICS * 2,
                                      131072);
        cfg.SwapStereo = zynxml::getpar(configurationXml, "swap_stereo",
                                       cfg.SwapStereo,
                                       0,
                                       1);
        cfg.BankUIAutoClose = zynxml::getpar(configurationXml, "bank_window_auto_close",
                                            cfg.BankUIAutoClose,
                                            0,
                                            1);

        cfg.DumpNotesToFile = zynxml::getpar(configurationXml, "dump_notes_to_file",
                                            cfg.DumpNotesToFile,
                                            0,
                                            1);
        cfg.DumpAppend = zynxml::getpar(configurationXml, "dump_append",
                                       cfg.DumpAppend,
                                       0,
                                       1);
        cfg.DumpFile = zynxml::getparstr(configurationXml, "dump_file", "");

        cfg.GzipCompression = zynxml::getpar(configurationXml, "gzip_compression",
                                            cfg.GzipCompression,
                                            0,
                                            9);

        cfg.currentBankDir = zynxml::getparstr(configurationXml, "bank_current", "");
        cfg.Interpolation  = zynxml::getpar(configurationXml, "interpolation",
                                           cfg.Interpolation,
                                           0,
                                           1);

        cfg.CheckPADsynth = zynxml::getpar(configurationXml, "check_pad_synth",
                                          cfg.CheckPADsynth,
                                          0,
                                          1);

        cfg.IgnoreProgramChange = zynxml::getpar(configurationXml, "ignore_program_change",
                                          cfg.IgnoreProgramChange,
                                          0,
                                          1);


        cfg.UserInterfaceMode = zynxml::getpar(configurationXml, "user_interface_mode",
                                              cfg.UserInterfaceMode,
                                              0,
                                              2);
        cfg.VirKeybLayout = zynxml::getpar(configurationXml, "virtual_keyboard_layout",
                                          cfg.VirKeybLayout,
                                          0,
                                          10);

        //get bankroot dirs
        for(int i = 0; i < MAX_BANK_ROOT_DIRS; ++i)
            if(const QDomElement bankrootXml = zynxml::branch(configurationXml, "BANKROOT", i); !bankrootXml.isNull()) {
                cfg.bankRootDirList[i] = zynxml::getparstr(bankrootXml, "bank_root", "");
            }

        //get preset root dirs
        for(int i = 0; i < MAX_BANK_ROOT_DIRS; ++i)
            if(const QDomElement presetsrootXml = zynxml::branch(configurationXml, "PRESETSROOT", i); !presetsrootXml.isNull()) {
                cfg.presetsDirList[i] = zynxml::getparstr(presetsrootXml, "presets_root", "");
            }

        //linux stuff
        zynxml::getparstr(configurationXml, "linux_oss_wave_out_dev",
                         cfg.LinuxOSSWaveOutDev,
                         MAX_STRING_SIZE);
        zynxml::getparstr(configurationXml, "linux_oss_seq_in_dev",
                         cfg.LinuxOSSSeqInDev,
                         MAX_STRING_SIZE);

        //windows stuff
        cfg.WindowsWaveOutId = zynxml::getpar(configurationXml, "windows_wave_out_id",
                                             cfg.WindowsWaveOutId,
                                             0,
                                             winwavemax);
        cfg.WindowsMidiInId = zynxml::getpar(configurationXml, "windows_midi_in_id",
                                            cfg.WindowsMidiInId,
                                            0,
                                            winmidimax);

    }

    cfg.OscilSize = (int) powf(2, ceil(logf(cfg.OscilSize - 1.0f) / logf(2.0f)));
}

void Config::saveConfig(const char *filename)
{
    // QDomDocument + zynxml instead of the XMLwrapper object -- requested by Forrest Cowcat
    QDomDocument doc = zynxml::newDocument();
    QDomElement xml = zynxml::root(doc);

    {
        QDomElement configurationXml = zynxml::addbranch(xml, "CONFIGURATION");

        zynxml::addpar(configurationXml, "sample_rate", cfg.SampleRate);
        zynxml::addpar(configurationXml, "sound_buffer_size", cfg.SoundBufferSize);
        zynxml::addpar(configurationXml, "oscil_size", cfg.OscilSize);
        zynxml::addpar(configurationXml, "swap_stereo", cfg.SwapStereo);
        zynxml::addpar(configurationXml, "bank_window_auto_close", cfg.BankUIAutoClose);

        zynxml::addpar(configurationXml, "dump_notes_to_file", cfg.DumpNotesToFile);
        zynxml::addpar(configurationXml, "dump_append", cfg.DumpAppend);
        zynxml::addparstr(configurationXml, "dump_file", cfg.DumpFile);

        zynxml::addpar(configurationXml, "gzip_compression", cfg.GzipCompression);

        zynxml::addpar(configurationXml, "check_pad_synth", cfg.CheckPADsynth);
        zynxml::addpar(configurationXml, "ignore_program_change", cfg.IgnoreProgramChange);

        zynxml::addparstr(configurationXml, "bank_current", cfg.currentBankDir);

        zynxml::addpar(configurationXml, "user_interface_mode", cfg.UserInterfaceMode);
        zynxml::addpar(configurationXml, "virtual_keyboard_layout", cfg.VirKeybLayout);


        for(int i = 0; i < MAX_BANK_ROOT_DIRS; ++i)
            if(!cfg.bankRootDirList[i].empty()) {
                QDomElement bankrootXml = zynxml::addbranch(configurationXml, "BANKROOT", i);
                zynxml::addparstr(bankrootXml, "bank_root", cfg.bankRootDirList[i]);
            }

        for(int i = 0; i < MAX_BANK_ROOT_DIRS; ++i)
            if(!cfg.presetsDirList[i].empty()) {
                QDomElement presetsrootXml = zynxml::addbranch(configurationXml, "PRESETSROOT", i);
                zynxml::addparstr(presetsrootXml, "presets_root", cfg.presetsDirList[i]);
            }

        zynxml::addpar(configurationXml, "interpolation", cfg.Interpolation);

        //linux stuff
        zynxml::addparstr(configurationXml, "linux_oss_wave_out_dev", cfg.LinuxOSSWaveOutDev);
        zynxml::addparstr(configurationXml, "linux_oss_seq_in_dev", cfg.LinuxOSSSeqInDev);

        //windows stuff
        zynxml::addpar(configurationXml, "windows_wave_out_id", cfg.WindowsWaveOutId);
        zynxml::addpar(configurationXml, "windows_midi_in_id", cfg.WindowsMidiInId);

    }


    int tmp = cfg.GzipCompression;
    cfg.GzipCompression = 0;
    zynxml::save(doc, filename);
    cfg.GzipCompression = tmp;

}

void Config::getConfigFileName(char *name, int namesize)
{
    name[0] = 0;
	if( !workingDir.empty() )
	{
		snprintf(name, namesize, "%s%s", workingDir.c_str(), ".zynaddsubfxXML.cfg");
	}
	else
	{
		// an unset HOME gave snprintf a null pointer for %s before (undefined; Windows often has no HOME)
		const QByteArray home = qEnvironmentVariable("HOME").toLocal8Bit();
    	snprintf(name, namesize, "%s%s", home.constData(), "/.zynaddsubfxXML.cfg");
	}
}
