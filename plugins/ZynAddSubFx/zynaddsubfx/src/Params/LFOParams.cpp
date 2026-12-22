/*
  ZynAddSubFX - a software synthesizer

  LFOParams.cpp - Parameters for LFO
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

#include <math.h>
#include <stdio.h>
#include "../globals.h"
#include "LFOParams.h"
#include <QDomDocument> // ZynXml.h only declares the classes -- requested by Forrest Cowcat

int LFOParams::time;

LFOParams::LFOParams(char Pfreq_,
                     char Pintensity_,
                     char Pstartphase_,
                     char PLFOtype_,
                     char Prandomness_,
                     char Pdelay_,
                     char Pcontinous_,
                     char fel_):Presets()
{
    switch(fel_) {
        case 0:
            setpresettype("Plfofrequency");
            break;
        case 1:
            setpresettype("Plfoamplitude");
            break;
        case 2:
            setpresettype("Plfofilter");
            break;
    }
    Dfreq       = Pfreq_;
    Dintensity  = Pintensity_;
    Dstartphase = Pstartphase_;
    DLFOtype    = PLFOtype_;
    Drandomness = Prandomness_;
    Ddelay      = Pdelay_;
    Dcontinous  = Pcontinous_;
    fel  = fel_;
    time = 0;

    defaults();
}

LFOParams::~LFOParams()
{}

void LFOParams::defaults()
{
    Pfreq       = Dfreq / 127.0f;
    Pintensity  = Dintensity;
    Pstartphase = Dstartphase;
    PLFOtype    = DLFOtype;
    Prandomness = Drandomness;
    Pdelay      = Ddelay;
    Pcontinous  = Dcontinous;
    Pfreqrand   = 0;
    Pstretch    = 64;
}


void LFOParams::add2XML(QDomElement &xml, bool minimal)
{
    zynxml::addparreal(xml, "freq", Pfreq);
    zynxml::addpar(xml, "intensity", Pintensity);
    zynxml::addpar(xml, "start_phase", Pstartphase);
    zynxml::addpar(xml, "lfo_type", PLFOtype);
    zynxml::addpar(xml, "randomness_amplitude", Prandomness);
    zynxml::addpar(xml, "randomness_frequency", Pfreqrand);
    zynxml::addpar(xml, "delay", Pdelay);
    zynxml::addpar(xml, "stretch", Pstretch);
    zynxml::addparbool(xml, "continous", Pcontinous);
}

void LFOParams::getfromXML(const QDomElement &xml)
{
    Pfreq       = zynxml::getparreal(xml, "freq", Pfreq, 0.0f, 1.0f);
    Pintensity  = zynxml::getpar127(xml, "intensity", Pintensity);
    Pstartphase = zynxml::getpar127(xml, "start_phase", Pstartphase);
    PLFOtype    = zynxml::getpar127(xml, "lfo_type", PLFOtype);
    Prandomness = zynxml::getpar127(xml, "randomness_amplitude", Prandomness);
    Pfreqrand   = zynxml::getpar127(xml, "randomness_frequency", Pfreqrand);
    Pdelay      = zynxml::getpar127(xml, "delay", Pdelay);
    Pstretch    = zynxml::getpar127(xml, "stretch", Pstretch);
    Pcontinous  = zynxml::getparbool(xml, "continous", Pcontinous);
}
