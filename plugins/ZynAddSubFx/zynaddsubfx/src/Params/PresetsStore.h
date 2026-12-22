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

#ifndef PRESETSTORE_H
#define PRESETSTORE_H

#include <string>
#include <vector>
#include "../Misc/ZynXml.h"
#include "../Misc/Config.h"

#define MAX_PRESETTYPE_SIZE 30

// Qt port 1.3.0.06, requested by Forrest Cowcat: copies a preset type (and an optional suffix, "n" for an
// array element) into a char[MAX_PRESETTYPE_SIZE], cut to fit. It replaces strcpy/strcat (C4996), which
// would have run past the array for a type of 30 characters or more.
inline void presettypecopy(char (&dst)[MAX_PRESETTYPE_SIZE], const char *src, const char *suffix = "")
{
    size_t n = 0;
    for(; n < MAX_PRESETTYPE_SIZE - 1 && src[n] != 0; ++n)
        dst[n] = src[n]; // dst may be src: each character is read before it is written
    for(; n < MAX_PRESETTYPE_SIZE - 1 && *suffix != 0; ++n, ++suffix)
        dst[n] = *suffix;
    dst[n] = 0;
}

class PresetsStore
{
    public:
        PresetsStore();
        ~PresetsStore();

        //Clipboard stuff
        // QDomDocument instead of XMLwrapper -- requested by Forrest Cowcat
        void copyclipboard(const QDomDocument &doc, char *type);
        bool pasteclipboard(QDomDocument &doc);
        bool checkclipboardtype(const char *type);

        //presets stuff
        void copypreset(const QDomDocument &doc, char *type, std::string name);
        bool pastepreset(QDomDocument &doc, unsigned int npreset);
        void deletepreset(unsigned int npreset);

        struct presetstruct {
            presetstruct(std::string _file, std::string _name)
                :file(_file), name(_name) {}
            bool operator<(const presetstruct &b) const;
            std::string file;
            std::string name;
        };
        std::vector<presetstruct> presets;

        void rescanforpresets(const std::string &type);

    private:
        struct {
            // std::string: the text came from new[] (qstrdup) and was released with free() -- bug fixed -- requested by Forrest Cowcat
            std::string data;
            char  type[MAX_PRESETTYPE_SIZE];
        } clipboard;

        void clearpresets();
};

extern PresetsStore presetsstore;
#endif
