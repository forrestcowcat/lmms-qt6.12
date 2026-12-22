// Qt port 1.3.0.06, requested by Forrest Cowcat: presettypecopy instead of strcpy (C4996)
/*
  ZynAddSubFX - a software synthesizer

  PresetsStore.cpp - Presets and Clipboard store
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
#include <iostream>
#include <algorithm>
#include <cctype>
#include <stdlib.h>
#include <string.h>
#include <filesystem>
#include <system_error>

#include "PresetsStore.h"
#include "../Misc/Util.h"
#include <QDomDocument> // ZynXml.h only declares the classes -- requested by Forrest Cowcat

using namespace std;

PresetsStore presetsstore;

PresetsStore::PresetsStore()
{
    clipboard.type[0] = 0;
}

PresetsStore::~PresetsStore()
{
    clearpresets();
}

//Clipboard management

void PresetsStore::copyclipboard(const QDomDocument &doc, char *type)
{
    presettypecopy(clipboard.type, type);
    clipboard.data = zynxml::toString(doc);
}

bool PresetsStore::pasteclipboard(QDomDocument &doc)
{
    if(!clipboard.data.empty())
        zynxml::fromString(doc, clipboard.data.c_str());
    else
        return false;
    return true;
}

bool PresetsStore::checkclipboardtype(const char *type)
{
    //makes LFO's compatible
    if((strstr(type,
               "Plfo") != NULL) && (strstr(clipboard.type, "Plfo") != NULL))
        return true;
    return strcmp(type, clipboard.type) == 0;
}

//Presets management
void PresetsStore::clearpresets()
{
    presets.clear();
}

//a helper function that compares 2 presets[]
bool PresetsStore::presetstruct::operator<(const presetstruct &b) const
{
    return name < b.name;
}


void PresetsStore::rescanforpresets(const string &type)
{
    //std::cout << "Scanning For Presets" << std::endl;
    //std::cout << "Of Type: " << type << std::endl;

    clearpresets();
    string ftype = "." + type.substr(1) + ".xpz";

    for(int i = 0; i < MAX_BANK_ROOT_DIRS; ++i) {
        if(config.cfg.presetsDirList[i].empty())
            continue;

        //open directory
        string dirname = config.cfg.presetsDirList[i];
        // std::filesystem::directory_iterator instead of opendir/readdir -- requested by Forrest Cowcat
        std::error_code ec;
        std::filesystem::directory_iterator dir(std::filesystem::path(std::u8string(dirname.begin(), dirname.end())), ec);
        if(ec)
            continue;

        //check all files in directory
        for(std::filesystem::directory_iterator it = dir; !ec && it != std::filesystem::directory_iterator(); it.increment(ec)) {
            const std::u8string fn = it->path().filename().u8string();
            string filename(fn.begin(), fn.end());
            if(filename.find(ftype) == string::npos)
                continue;

            //ensure proper path is formed
            char tmpc = dirname[dirname.size() - 1];
            const char *tmps;
            if((tmpc == '/') || (tmpc == '\\'))
                tmps = "";
            else
                tmps = "/";

            string location = "" + dirname + tmps + filename;

            //trim file type off of name
            string name = filename.substr(0, filename.find(ftype));

            //put on list
            presets.push_back(presetstruct(location, name));
        }
    }

    //sort the presets
    sort(presets.begin(), presets.end());
}


void PresetsStore::copypreset(const QDomDocument &doc, char *type, string name)
{
    if(config.cfg.presetsDirList[0].empty())
        return;

    //make the filenames legal
    name = legalizeFilename(name);

    //make path legal
    const string dirname = config.cfg.presetsDirList[0];
    char tmpc = dirname[dirname.size() - 1];
    const char *tmps;
    if((tmpc == '/') || (tmpc == '\\'))
        tmps = "";
    else
        tmps = "/";

    string filename("" + dirname + tmps + name + "." + &type[1] + ".xpz");

    zynxml::save(doc, filename);
}

bool PresetsStore::pastepreset(QDomDocument &doc, unsigned int npreset)
{
    npreset--;
    if(npreset >= presets.size())
        return false;
    string filename = presets[npreset].file;
    if(filename.empty())
        return false;
    bool result = (zynxml::load(doc, filename) >= 0);
    return result;
}

void PresetsStore::deletepreset(unsigned int npreset)
{
    npreset--;
    if(npreset >= presets.size())
        return;
    string filename = presets[npreset].file;
    if(filename.empty())
        return;
    std::error_code ec; // std::filesystem instead of remove() -- requested by Forrest Cowcat
    std::filesystem::remove(std::filesystem::path(std::u8string(filename.begin(), filename.end())), ec);
}
