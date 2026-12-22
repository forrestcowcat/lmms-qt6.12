/*
  ZynAddSubFX - a software synthesizer

  SUBnoteParameters.cpp - Parameters for SUBnote (SUBsynth)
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

#include "../globals.h"
#include "SUBnoteParameters.h"
#include <stdio.h>
#include <cmath>
#include <QDomDocument> // ZynXml.h only declares the classes -- requested by Forrest Cowcat

SUBnoteParameters::SUBnoteParameters():Presets()
{
    setpresettype("Psubsynth");
    AmpEnvelope = new EnvelopeParams(64, 1);
    AmpEnvelope->ADSRinit_dB(0, 40, 127, 25);
    FreqEnvelope = new EnvelopeParams(64, 0);
    FreqEnvelope->ASRinit(30, 50, 64, 60);
    BandWidthEnvelope = new EnvelopeParams(64, 0);
    BandWidthEnvelope->ASRinit_bw(100, 70, 64, 60);

    GlobalFilter = new FilterParams(2, 80, 40);
    GlobalFilterEnvelope = new EnvelopeParams(0, 1);
    GlobalFilterEnvelope->ADSRinit_filter(64, 40, 64, 70, 60, 64);

    defaults();
}


void SUBnoteParameters::defaults()
{
    PVolume  = 96;
    PPanning = 64;
    PAmpVelocityScaleFunction = 90;

    Pfixedfreq   = 0;
    PfixedfreqET = 0;
    Pnumstages   = 2;
    Pbandwidth   = 40;
    Phmagtype    = 0;
    Pbwscale     = 64;
    Pstereo      = 1;
    Pstart = 1;

    PDetune = 8192;
    PCoarseDetune = 0;
    PDetuneType   = 1;
    PFreqEnvelopeEnabled      = 0;
    PBandWidthEnvelopeEnabled = 0;

    POvertoneSpread.type = 0;
    POvertoneSpread.par1 = 0;
    POvertoneSpread.par2 = 0;
    POvertoneSpread.par3 = 0;
    updateFrequencyMultipliers();

    for(int n = 0; n < MAX_SUB_HARMONICS; ++n) {
        Phmag[n]   = 0;
        Phrelbw[n] = 64;
    }
    Phmag[0] = 127;

    PGlobalFilterEnabled = 0;
    PGlobalFilterVelocityScale = 64;
    PGlobalFilterVelocityScaleFunction = 64;

    AmpEnvelope->defaults();
    FreqEnvelope->defaults();
    BandWidthEnvelope->defaults();
    GlobalFilter->defaults();
    GlobalFilterEnvelope->defaults();
}



SUBnoteParameters::~SUBnoteParameters()
{
    delete (AmpEnvelope);
    delete (FreqEnvelope);
    delete (BandWidthEnvelope);
    delete (GlobalFilter);
    delete (GlobalFilterEnvelope);
}




void SUBnoteParameters::add2XML(QDomElement &xml, bool minimal)
{
    zynxml::addpar(xml, "num_stages", Pnumstages);
    zynxml::addpar(xml, "harmonic_mag_type", Phmagtype);
    zynxml::addpar(xml, "start", Pstart);

    {
        QDomElement harmonicsXml = zynxml::addbranch(xml, "HARMONICS");
        for(int i = 0; i < MAX_SUB_HARMONICS; ++i) {
            if((Phmag[i] == 0) && (minimal))
                continue;
            {
                QDomElement harmonicXml = zynxml::addbranch(harmonicsXml, "HARMONIC", i);
                zynxml::addpar(harmonicXml, "mag", Phmag[i]);
                zynxml::addpar(harmonicXml, "relbw", Phrelbw[i]);
            }
        }
    }

    {
        QDomElement amplitudeParametersXml = zynxml::addbranch(xml, "AMPLITUDE_PARAMETERS");
        zynxml::addparbool(amplitudeParametersXml, "stereo", Pstereo);
        zynxml::addpar(amplitudeParametersXml, "volume", PVolume);
        zynxml::addpar(amplitudeParametersXml, "panning", PPanning);
        zynxml::addpar(amplitudeParametersXml, "velocity_sensing", PAmpVelocityScaleFunction);
        {
            QDomElement amplitudeEnvelopeXml = zynxml::addbranch(amplitudeParametersXml, "AMPLITUDE_ENVELOPE");
            AmpEnvelope->add2XML(amplitudeEnvelopeXml, minimal);
        }
    }

    {
        QDomElement frequencyParametersXml = zynxml::addbranch(xml, "FREQUENCY_PARAMETERS");
        zynxml::addparbool(frequencyParametersXml, "fixed_freq", Pfixedfreq);
        zynxml::addpar(frequencyParametersXml, "fixed_freq_et", PfixedfreqET);

        zynxml::addpar(frequencyParametersXml, "detune", PDetune);
        zynxml::addpar(frequencyParametersXml, "coarse_detune", PCoarseDetune);
        zynxml::addpar(frequencyParametersXml, "overtone_spread_type", POvertoneSpread.type);
        zynxml::addpar(frequencyParametersXml, "overtone_spread_par1", POvertoneSpread.par1);
        zynxml::addpar(frequencyParametersXml, "overtone_spread_par2", POvertoneSpread.par2);
        zynxml::addpar(frequencyParametersXml, "overtone_spread_par3", POvertoneSpread.par3);
        zynxml::addpar(frequencyParametersXml, "detune_type", PDetuneType);

        zynxml::addpar(frequencyParametersXml, "bandwidth", Pbandwidth);
        zynxml::addpar(frequencyParametersXml, "bandwidth_scale", Pbwscale);

        zynxml::addparbool(frequencyParametersXml, "freq_envelope_enabled", PFreqEnvelopeEnabled);
        if((PFreqEnvelopeEnabled != 0) || (!minimal)) {
            QDomElement frequencyEnvelopeXml = zynxml::addbranch(frequencyParametersXml, "FREQUENCY_ENVELOPE");
            FreqEnvelope->add2XML(frequencyEnvelopeXml, minimal);
        }

        zynxml::addparbool(frequencyParametersXml, "band_width_envelope_enabled", PBandWidthEnvelopeEnabled);
        if((PBandWidthEnvelopeEnabled != 0) || (!minimal)) {
            QDomElement bandwidthEnvelopeXml = zynxml::addbranch(frequencyParametersXml, "BANDWIDTH_ENVELOPE");
            BandWidthEnvelope->add2XML(bandwidthEnvelopeXml, minimal);
        }
    }

    {
        QDomElement filterParametersXml = zynxml::addbranch(xml, "FILTER_PARAMETERS");
        zynxml::addparbool(filterParametersXml, "enabled", PGlobalFilterEnabled);
        if((PGlobalFilterEnabled != 0) || (!minimal)) {
            {
                QDomElement filterXml = zynxml::addbranch(filterParametersXml, "FILTER");
                GlobalFilter->add2XML(filterXml, minimal);
            }

            zynxml::addpar(filterParametersXml, "filter_velocity_sensing",
                        PGlobalFilterVelocityScaleFunction);
            zynxml::addpar(filterParametersXml, "filter_velocity_sensing_amplitude",
                        PGlobalFilterVelocityScale);

            {
                QDomElement filterEnvelopeXml = zynxml::addbranch(filterParametersXml, "FILTER_ENVELOPE");
                GlobalFilterEnvelope->add2XML(filterEnvelopeXml, minimal);
            }
        }
    }
}



void SUBnoteParameters::updateFrequencyMultipliers(void) {
    float par1 = POvertoneSpread.par1 / 255.0f;
    float par1pow = powf(10.0f,
            -(1.0f - POvertoneSpread.par1 / 255.0f) * 3.0f);
    float par2 = POvertoneSpread.par2 / 255.0f;
    float par3 = 1.0f - POvertoneSpread.par3 / 255.0f;
    float result;
    float tmp = 0.0f;
    int   thresh = 0;

    for(int n = 0; n < MAX_SUB_HARMONICS; ++n) {
        float n1     = n + 1.0f;
        switch(POvertoneSpread.type) {
            case 1:
                thresh = (int)(100.0f * par2 * par2) + 1;
                if (n1 < thresh)
                    result = n1;
                else
                    result = n1 + 8.0f * (n1 - thresh) * par1pow;
                break;
            case 2:
                thresh = (int)(100.0f * par2 * par2) + 1;
                if (n1 < thresh)
                    result = n1;
                else
                    result = n1 + 0.9f * (thresh - n1) * par1pow;
                break;
            case 3:
                tmp = par1pow * 100.0f + 1.0f;
                result = powf(n / tmp, 1.0f - 0.8f * par2) * tmp + 1.0f;
                break;
            case 4:
                result = n * (1.0f - par1pow) +
                    powf(0.1f * n, 3.0f * par2 + 1.0f) *
                    10.0f * par1pow + 1.0f;
                break;

            case 5:
                result = n1 + 2.0f * sinf(n * par2 * par2 * PI * 0.999f) *
                    sqrt(par1pow);
                break;
            case 6:
                tmp    = powf(2.0f * par2, 2.0f) + 0.1f;
                result = n * powf(par1 * powf(0.8f * n, tmp) + 1.0f, tmp) +
                    1.0f;
                break;

            case 7:
                result = (n1 + par1) / (par1 + 1);
                break;
            default:
                result = n1;
        }
        float iresult = floor(result + 0.5f);
        POvertoneFreqMult[n] = iresult + par3 * (result - iresult);
    }
}

void SUBnoteParameters::getfromXML(const QDomElement &xml)
{
    Pnumstages = zynxml::getpar127(xml, "num_stages", Pnumstages);
    Phmagtype  = zynxml::getpar127(xml, "harmonic_mag_type", Phmagtype);
    Pstart     = zynxml::getpar127(xml, "start", Pstart);

    if(const QDomElement harmonicsXml = zynxml::branch(xml, "HARMONICS"); !harmonicsXml.isNull()) {
        Phmag[0] = 0;
        for(int i = 0; i < MAX_SUB_HARMONICS; ++i) {
            const QDomElement harmonicXml = zynxml::branch(harmonicsXml, "HARMONIC", i);
            if(harmonicXml.isNull())
                continue;
            Phmag[i]   = zynxml::getpar127(harmonicXml, "mag", Phmag[i]);
            Phrelbw[i] = zynxml::getpar127(harmonicXml, "relbw", Phrelbw[i]);
        }
    }

    if(const QDomElement amplitudeParametersXml = zynxml::branch(xml, "AMPLITUDE_PARAMETERS"); !amplitudeParametersXml.isNull()) {
        Pstereo  = zynxml::getparbool(amplitudeParametersXml, "stereo", Pstereo);
        PVolume  = zynxml::getpar127(amplitudeParametersXml, "volume", PVolume);
        PPanning = zynxml::getpar127(amplitudeParametersXml, "panning", PPanning);
        PAmpVelocityScaleFunction = zynxml::getpar127(amplitudeParametersXml, "velocity_sensing",
                                                   PAmpVelocityScaleFunction);
        if(const QDomElement amplitudeEnvelopeXml = zynxml::branch(amplitudeParametersXml, "AMPLITUDE_ENVELOPE"); !amplitudeEnvelopeXml.isNull()) {
            AmpEnvelope->getfromXML(amplitudeEnvelopeXml);
        }
    }

    if(const QDomElement frequencyParametersXml = zynxml::branch(xml, "FREQUENCY_PARAMETERS"); !frequencyParametersXml.isNull()) {
        Pfixedfreq   = zynxml::getparbool(frequencyParametersXml, "fixed_freq", Pfixedfreq);
        PfixedfreqET = zynxml::getpar127(frequencyParametersXml, "fixed_freq_et", PfixedfreqET);

        PDetune = zynxml::getpar(frequencyParametersXml, "detune", PDetune, 0, 16383);
        PCoarseDetune = zynxml::getpar(frequencyParametersXml, "coarse_detune", PCoarseDetune, 0, 16383);
        POvertoneSpread.type =
            zynxml::getpar127(frequencyParametersXml, "overtone_spread_type", POvertoneSpread.type);
        POvertoneSpread.par1 =
            zynxml::getpar(frequencyParametersXml, "overtone_spread_par1", POvertoneSpread.par1, 0, 255);
        POvertoneSpread.par2 =
            zynxml::getpar(frequencyParametersXml, "overtone_spread_par2", POvertoneSpread.par2, 0, 255);
        POvertoneSpread.par3 =
            zynxml::getpar(frequencyParametersXml, "overtone_spread_par3", POvertoneSpread.par3, 0, 255);
        updateFrequencyMultipliers();
        PDetuneType   = zynxml::getpar127(frequencyParametersXml, "detune_type", PDetuneType);

        Pbandwidth = zynxml::getpar127(frequencyParametersXml, "bandwidth", Pbandwidth);
        Pbwscale   = zynxml::getpar127(frequencyParametersXml, "bandwidth_scale", Pbwscale);

        PFreqEnvelopeEnabled = zynxml::getparbool(frequencyParametersXml, "freq_envelope_enabled",
                                               PFreqEnvelopeEnabled);
        if(const QDomElement frequencyEnvelopeXml = zynxml::branch(frequencyParametersXml, "FREQUENCY_ENVELOPE"); !frequencyEnvelopeXml.isNull()) {
            FreqEnvelope->getfromXML(frequencyEnvelopeXml);
        }

        PBandWidthEnvelopeEnabled = zynxml::getparbool(frequencyParametersXml, 
            "band_width_envelope_enabled",
            PBandWidthEnvelopeEnabled);
        if(const QDomElement bandwidthEnvelopeXml = zynxml::branch(frequencyParametersXml, "BANDWIDTH_ENVELOPE"); !bandwidthEnvelopeXml.isNull()) {
            BandWidthEnvelope->getfromXML(bandwidthEnvelopeXml);
        }

    }

    if(const QDomElement filterParametersXml = zynxml::branch(xml, "FILTER_PARAMETERS"); !filterParametersXml.isNull()) {
        PGlobalFilterEnabled = zynxml::getparbool(filterParametersXml, "enabled", PGlobalFilterEnabled);
        if(const QDomElement filterXml = zynxml::branch(filterParametersXml, "FILTER"); !filterXml.isNull()) {
            GlobalFilter->getfromXML(filterXml);
        }

        PGlobalFilterVelocityScaleFunction = zynxml::getpar127(filterParametersXml, 
            "filter_velocity_sensing",
            PGlobalFilterVelocityScaleFunction);
        PGlobalFilterVelocityScale = zynxml::getpar127(filterParametersXml, 
            "filter_velocity_sensing_amplitude",
            PGlobalFilterVelocityScale);

        if(const QDomElement filterEnvelopeXml = zynxml::branch(filterParametersXml, "FILTER_ENVELOPE"); !filterEnvelopeXml.isNull()) {
            GlobalFilterEnvelope->getfromXML(filterEnvelopeXml);
        }

    }
}
