// Qt port 1.3.0.06, requested by Forrest Cowcat: presettypecopy instead of strcpy (C4996)
/*
  ZynAddSubFX - a software synthesizer

  Presets.cpp - Presets and Clipboard management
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

#include "Presets.h"
#include <string.h>
#include <QDomDocument> // ZynXml.h only declares the classes -- requested by Forrest Cowcat


Presets::Presets()
{
    type[0] = 0;
}

Presets::~Presets()
{}

void Presets::setpresettype(const char *type)
{
    presettypecopy(this->type, type);
}

void Presets::copy(const char *name)
{
    // QDomDocument + zynxml instead of the XMLwrapper object -- requested by Forrest Cowcat
    QDomDocument doc = zynxml::newDocument();
    QDomElement root = zynxml::root(doc);

    //used only for the clipboard: everything is saved, not only what differs from the defaults
    const bool minimal = (name != NULL);

    char type[MAX_PRESETTYPE_SIZE];
    presettypecopy(type, this->type);
    //strcat(type, "n");
    if(name == NULL)
        if(strstr(type, "Plfo") != NULL)
            presettypecopy(type, "Plfo");

    {
        QDomElement branchXml = zynxml::addbranch(root, type);
        add2XML(branchXml, minimal);
    }

    if(name == NULL)
        presetsstore.copyclipboard(doc, type);
    else
        presetsstore.copypreset(doc, type, name);
}

void Presets::paste(int npreset)
{
    char type[MAX_PRESETTYPE_SIZE];
    presettypecopy(type, this->type);
    //strcat(type, "n");

    if(npreset == 0)
        if(strstr(type, "Plfo") != NULL)
            presettypecopy(type, "Plfo");

    // (the early returns leaked the XMLwrapper before; a QDomDocument cleans up itself)
    QDomDocument doc;
    if(npreset == 0) {
        if(!checkclipboardtype())
            return;
        if(!presetsstore.pasteclipboard(doc))
            return;
    }
    else
    if(!presetsstore.pastepreset(doc, npreset))
        return;

    const QDomElement branchXml = zynxml::branch(zynxml::root(doc), type);
    if(branchXml.isNull())
        return;

    defaults();
    getfromXML(branchXml);
}

bool Presets::checkclipboardtype()
{
    return presetsstore.checkclipboardtype(type);
}

void Presets::rescanforpresets()
{
    presetsstore.rescanforpresets(type);
}


void Presets::deletepreset(int npreset)
{
    presetsstore.deletepreset(npreset);
}
