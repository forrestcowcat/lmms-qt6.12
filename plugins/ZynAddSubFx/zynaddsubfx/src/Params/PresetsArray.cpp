// Qt port 1.3.0.06, requested by Forrest Cowcat: presettypecopy instead of strcpy / strcat (C4996)
/*
  ZynAddSubFX - a software synthesizer

  PresetsArray.cpp - PresetsArray and Clipboard management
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

#include "PresetsArray.h"
#include <string.h>
#include <QDomDocument> // ZynXml.h only declares the classes -- requested by Forrest Cowcat


PresetsArray::PresetsArray()
{
    type[0]  = 0;
    nelement = -1;
}

PresetsArray::~PresetsArray()
{}

void PresetsArray::setpresettype(const char *type)
{
    presettypecopy(this->type, type);
}

void PresetsArray::copy(const char *name)
{
    // QDomDocument + zynxml instead of the XMLwrapper object -- requested by Forrest Cowcat
    QDomDocument doc = zynxml::newDocument();
    QDomElement root = zynxml::root(doc);

    //used only for the clipboard: everything is saved, not only what differs from the defaults
    const bool minimal = (name != NULL);

    char type[MAX_PRESETTYPE_SIZE];
    presettypecopy(type, this->type, (nelement != -1) ? "n" : "");
    if(name == NULL)
        if(strstr(type, "Plfo") != NULL)
            presettypecopy(type, "Plfo");
    ;

    {
        QDomElement branchXml = zynxml::addbranch(root, type);
        if(nelement == -1)
            add2XML(branchXml, minimal);
        else
            add2XMLsection(branchXml, nelement, minimal);
    }

    if(name == NULL)
        presetsstore.copyclipboard(doc, type);
    else
        presetsstore.copypreset(doc, type, name);

    nelement = -1;
}

void PresetsArray::paste(int npreset)
{
    char type[MAX_PRESETTYPE_SIZE];
    presettypecopy(type, this->type, (nelement != -1) ? "n" : "");
    if(npreset == 0)
        if(strstr(type, "Plfo") != NULL)
            presettypecopy(type, "Plfo");
    ;

    // (the early return after a missing branch leaked the XMLwrapper before)
    QDomDocument doc;
    if(npreset == 0) {
        if(!checkclipboardtype()) {
            nelement = -1;
            return;
        }
        if(!presetsstore.pasteclipboard(doc)) {
            nelement = -1;
            return;
        }
    }
    else
    if(!presetsstore.pastepreset(doc, npreset)) {
        nelement = -1;
        return;
    }

    const QDomElement branchXml = zynxml::branch(zynxml::root(doc), type);
    if(branchXml.isNull()) {
        nelement = -1;
        return;
    }
    if(nelement == -1) {
        defaults();
        getfromXML(branchXml);
    }
    else {
        defaults(nelement);
        getfromXMLsection(branchXml, nelement);
    }

    nelement = -1;
}

bool PresetsArray::checkclipboardtype()
{
    char type[MAX_PRESETTYPE_SIZE];
    presettypecopy(type, this->type, (nelement != -1) ? "n" : "");

    return presetsstore.checkclipboardtype(type);
}

void PresetsArray::rescanforpresets()
{
    char type[MAX_PRESETTYPE_SIZE];
    presettypecopy(type, this->type, (nelement != -1) ? "n" : "");

    presetsstore.rescanforpresets(type);
}

void PresetsArray::setelement(int n)
{
    nelement = n;
}
