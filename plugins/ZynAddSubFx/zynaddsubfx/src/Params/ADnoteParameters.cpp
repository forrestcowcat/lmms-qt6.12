/*
  ZynAddSubFX - a software synthesizer

  ADnoteParameters.cpp - Parameters for ADnote (ADsynth)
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
#include <stdio.h>
#include <math.h>

#include "ADnoteParameters.h"
#include "EnvelopeParams.h"
#include "LFOParams.h"
#include "../Misc/ZynXml.h"
#include "../DSP/FFTwrapper.h"
#include "../Synth/OscilGen.h"
#include "../Synth/Resonance.h"
#include "FilterParams.h"
#include <QDomDocument> // ZynXml.h only declares the classes -- requested by Forrest Cowcat

int ADnote_unison_sizes[] =
{1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 20, 25, 30, 40, 50, 0};

ADnoteParameters::ADnoteParameters(FFTwrapper *fft_)
    :PresetsArray()
{
    setpresettype("Padsynth");
    fft = fft_;


    for(int nvoice = 0; nvoice < NUM_VOICES; ++nvoice)
        EnableVoice(nvoice);

    defaults();
}

ADnoteGlobalParam::ADnoteGlobalParam()
{
    FreqEnvelope = new EnvelopeParams(0, 0);
    FreqEnvelope->ASRinit(64, 50, 64, 60);
    FreqLfo = new LFOParams(70, 0, 64, 0, 0, 0, 0, 0);

    AmpEnvelope = new EnvelopeParams(64, 1);
    AmpEnvelope->ADSRinit_dB(0, 40, 127, 25);
    AmpLfo = new LFOParams(80, 0, 64, 0, 0, 0, 0, 1);

    GlobalFilter   = new FilterParams(2, 94, 40);
    FilterEnvelope = new EnvelopeParams(0, 1);
    FilterEnvelope->ADSRinit_filter(64, 40, 64, 70, 60, 64);
    FilterLfo = new LFOParams(80, 0, 64, 0, 0, 0, 0, 2);
    Reson     = new Resonance();
}

void ADnoteParameters::defaults()
{
    //Default Parameters
    GlobalPar.defaults();

    for(int nvoice = 0; nvoice < NUM_VOICES; ++nvoice)
        defaults(nvoice);

    VoicePar[0].Enabled = 1;
}

void ADnoteGlobalParam::defaults()
{
    /* Frequency Global Parameters */
    PStereo = 1; //stereo
    PDetune = 8192; //zero
    PCoarseDetune = 0;
    PDetuneType   = 1;
    FreqEnvelope->defaults();
    FreqLfo->defaults();
    PBandwidth = 64;

    /* Amplitude Global Parameters */
    PVolume  = 90;
    PPanning = 64; //center
    PAmpVelocityScaleFunction = 64;
    AmpEnvelope->defaults();
    AmpLfo->defaults();
    PPunchStrength = 0;
    PPunchTime     = 60;
    PPunchStretch  = 64;
    PPunchVelocitySensing = 72;
    Hrandgrouping = 0;

    /* Filter Global Parameters*/
    PFilterVelocityScale = 64;
    PFilterVelocityScaleFunction = 64;
    GlobalFilter->defaults();
    FilterEnvelope->defaults();
    FilterLfo->defaults();
    Reson->defaults();
}

/*
 * Defaults a voice
 */
void ADnoteParameters::defaults(int n)
{
    VoicePar[n].defaults();
}

void ADnoteVoiceParam::defaults()
{
    Enabled = 0;

    Unison_size = 1;
    Unison_frequency_spread = 60;
    Unison_stereo_spread    = 64;
    Unison_vibratto = 64;
    Unison_vibratto_speed = 64;
    Unison_invert_phase   = 0;
    Unison_phase_randomness = 127;

    Type = 0;
    Pfixedfreq    = 0;
    PfixedfreqET  = 0;
    Presonance    = 1;
    Pfilterbypass = 0;
    Pextoscil     = -1;
    PextFMoscil   = -1;
    Poscilphase   = 64;
    PFMoscilphase = 64;
    PDelay                    = 0;
    PVolume                   = 100;
    PVolumeminus              = 0;
    PPanning                  = 64; //center
    PDetune                   = 8192; //8192=0
    PCoarseDetune             = 0;
    PDetuneType               = 0;
    PFreqLfoEnabled           = 0;
    PFreqEnvelopeEnabled      = 0;
    PAmpEnvelopeEnabled       = 0;
    PAmpLfoEnabled            = 0;
    PAmpVelocityScaleFunction = 127;
    PFilterEnabled            = 0;
    PFilterEnvelopeEnabled    = 0;
    PFilterLfoEnabled         = 0;
    PFMEnabled                = 0;

    //I use the internal oscillator (-1)
    PFMVoice = -1;

    PFMVolume       = 90;
    PFMVolumeDamp   = 64;
    PFMDetune       = 8192;
    PFMCoarseDetune = 0;
    PFMDetuneType   = 0;
    PFMFreqEnvelopeEnabled   = 0;
    PFMAmpEnvelopeEnabled    = 0;
    PFMVelocityScaleFunction = 64;

    OscilSmp->defaults();
    FMSmp->defaults();

    AmpEnvelope->defaults();
    AmpLfo->defaults();

    FreqEnvelope->defaults();
    FreqLfo->defaults();

    VoiceFilter->defaults();
    FilterEnvelope->defaults();
    FilterLfo->defaults();

    FMFreqEnvelope->defaults();
    FMAmpEnvelope->defaults();
}



/*
 * Init the voice parameters
 */
void ADnoteParameters::EnableVoice(int nvoice)
{
    VoicePar[nvoice].enable(fft, GlobalPar.Reson);
}

void ADnoteVoiceParam::enable(FFTwrapper *fft, Resonance *Reson)
{
    OscilSmp = new OscilGen(fft, Reson);
    FMSmp    = new OscilGen(fft, NULL);

    AmpEnvelope = new EnvelopeParams(64, 1);
    AmpEnvelope->ADSRinit_dB(0, 100, 127, 100);
    AmpLfo = new LFOParams(90, 32, 64, 0, 0, 30, 0, 1);

    FreqEnvelope = new EnvelopeParams(0, 0);
    FreqEnvelope->ASRinit(30, 40, 64, 60);
    FreqLfo = new LFOParams(50, 40, 0, 0, 0, 0, 0, 0);

    VoiceFilter    = new FilterParams(2, 50, 60);
    FilterEnvelope = new EnvelopeParams(0, 0);
    FilterEnvelope->ADSRinit_filter(90, 70, 40, 70, 10, 40);
    FilterLfo = new LFOParams(50, 20, 64, 0, 0, 0, 0, 2);

    FMFreqEnvelope = new EnvelopeParams(0, 0);
    FMFreqEnvelope->ASRinit(20, 90, 40, 80);
    FMAmpEnvelope = new EnvelopeParams(64, 1);
    FMAmpEnvelope->ADSRinit(80, 90, 127, 100);
}

/*
 * Get the Multiplier of the fine detunes of the voices
 */
float ADnoteParameters::getBandwidthDetuneMultiplier()
{
    float bw = (GlobalPar.PBandwidth - 64.0f) / 64.0f;
    bw = powf(2.0f, bw * powf(fabs(bw), 0.2f) * 5.0f);

    return bw;
}

/*
 * Get the unison spread in cents for a voice
 */

float ADnoteParameters::getUnisonFrequencySpreadCents(int nvoice) {
    float unison_spread = VoicePar[nvoice].Unison_frequency_spread / 127.0f;
    unison_spread = powf(unison_spread * 2.0f, 2.0f) * 50.0f; //cents
    return unison_spread;
}

/*
 * Kill the voice
 */
void ADnoteParameters::KillVoice(int nvoice)
{
    VoicePar[nvoice].kill();
}

void ADnoteVoiceParam::kill()
{
    delete OscilSmp;
    delete FMSmp;

    delete AmpEnvelope;
    delete AmpLfo;

    delete FreqEnvelope;
    delete FreqLfo;

    delete VoiceFilter;
    delete FilterEnvelope;
    delete FilterLfo;

    delete FMFreqEnvelope;
    delete FMAmpEnvelope;
}


ADnoteGlobalParam::~ADnoteGlobalParam()
{
    delete FreqEnvelope;
    delete FreqLfo;
    delete AmpEnvelope;
    delete AmpLfo;
    delete GlobalFilter;
    delete FilterEnvelope;
    delete FilterLfo;
    delete Reson;
}

ADnoteParameters::~ADnoteParameters()
{
    for(int nvoice = 0; nvoice < NUM_VOICES; ++nvoice)
        KillVoice(nvoice);
}

int ADnoteParameters::get_unison_size_index(int nvoice) {
    int index = 0;
    if(nvoice >= NUM_VOICES)
        return 0;
    int unison = VoicePar[nvoice].Unison_size;

    while(1) {
        if(ADnote_unison_sizes[index] >= unison)
            return index;

        if(ADnote_unison_sizes[index] == 0)
            return index - 1;

        index++;
    }
    return 0;
}

void ADnoteParameters::set_unison_size_index(int nvoice, int index) {
    int unison = 1;
    for(int i = 0; i <= index; ++i) {
        unison = ADnote_unison_sizes[i];
        if(unison == 0) {
            unison = ADnote_unison_sizes[i - 1];
            break;
        }
    }

    VoicePar[nvoice].Unison_size = unison;
}



void ADnoteParameters::add2XMLsection(QDomElement &xml, int n, bool minimal)
{
    int nvoice = n;
    if(nvoice >= NUM_VOICES)
        return;

    int oscilused = 0, fmoscilused = 0; //if the oscil or fmoscil are used by another voice

    for(int i = 0; i < NUM_VOICES; ++i) {
        if(VoicePar[i].Pextoscil == nvoice)
            oscilused = 1;
        if(VoicePar[i].PextFMoscil == nvoice)
            fmoscilused = 1;
    }

    zynxml::addparbool(xml, "enabled", VoicePar[nvoice].Enabled);
    if(((VoicePar[nvoice].Enabled == 0) && (oscilused == 0)
        && (fmoscilused == 0)) && (minimal))
        return;

    VoicePar[nvoice].add2XML(xml, fmoscilused, minimal);
}

void ADnoteVoiceParam::add2XML(QDomElement &xml, bool fmoscilused, bool minimal)
{
    zynxml::addpar(xml, "type", Type);

    zynxml::addpar(xml, "unison_size", Unison_size);
    zynxml::addpar(xml, "unison_frequency_spread",
                Unison_frequency_spread);
    zynxml::addpar(xml, "unison_stereo_spread", Unison_stereo_spread);
    zynxml::addpar(xml, "unison_vibratto", Unison_vibratto);
    zynxml::addpar(xml, "unison_vibratto_speed", Unison_vibratto_speed);
    zynxml::addpar(xml, "unison_invert_phase", Unison_invert_phase);
    zynxml::addpar(xml, "unison_phase_randomness", Unison_phase_randomness);

    zynxml::addpar(xml, "delay", PDelay);
    zynxml::addparbool(xml, "resonance", Presonance);

    zynxml::addpar(xml, "ext_oscil", Pextoscil);
    zynxml::addpar(xml, "ext_fm_oscil", PextFMoscil);

    zynxml::addpar(xml, "oscil_phase", Poscilphase);
    zynxml::addpar(xml, "oscil_fm_phase", PFMoscilphase);

    zynxml::addparbool(xml, "filter_enabled", PFilterEnabled);
    zynxml::addparbool(xml, "filter_bypass", Pfilterbypass);

    zynxml::addpar(xml, "fm_enabled", PFMEnabled);

    {
        QDomElement oscilXml = zynxml::addbranch(xml, "OSCIL");
        OscilSmp->add2XML(oscilXml, minimal);
    }


    {
        QDomElement amplitudeParametersXml = zynxml::addbranch(xml, "AMPLITUDE_PARAMETERS");
        zynxml::addpar(amplitudeParametersXml, "panning", PPanning);
        zynxml::addpar(amplitudeParametersXml, "volume", PVolume);
        zynxml::addparbool(amplitudeParametersXml, "volume_minus", PVolumeminus);
        zynxml::addpar(amplitudeParametersXml, "velocity_sensing", PAmpVelocityScaleFunction);

        zynxml::addparbool(amplitudeParametersXml, "amp_envelope_enabled",
                        PAmpEnvelopeEnabled);
        if((PAmpEnvelopeEnabled != 0) || (!minimal)) {
            QDomElement amplitudeEnvelopeXml = zynxml::addbranch(amplitudeParametersXml, "AMPLITUDE_ENVELOPE");
            AmpEnvelope->add2XML(amplitudeEnvelopeXml, minimal);
        }
        zynxml::addparbool(amplitudeParametersXml, "amp_lfo_enabled", PAmpLfoEnabled);
        if((PAmpLfoEnabled != 0) || (!minimal)) {
            QDomElement amplitudeLfoXml = zynxml::addbranch(amplitudeParametersXml, "AMPLITUDE_LFO");
            AmpLfo->add2XML(amplitudeLfoXml, minimal);
        }
    }

    {
        QDomElement frequencyParametersXml = zynxml::addbranch(xml, "FREQUENCY_PARAMETERS");
        zynxml::addparbool(frequencyParametersXml, "fixed_freq", Pfixedfreq);
        zynxml::addpar(frequencyParametersXml, "fixed_freq_et", PfixedfreqET);
        zynxml::addpar(frequencyParametersXml, "detune", PDetune);
        zynxml::addpar(frequencyParametersXml, "coarse_detune", PCoarseDetune);
        zynxml::addpar(frequencyParametersXml, "detune_type", PDetuneType);

        zynxml::addparbool(frequencyParametersXml, "freq_envelope_enabled",
                        PFreqEnvelopeEnabled);
        if((PFreqEnvelopeEnabled != 0) || (!minimal)) {
            QDomElement frequencyEnvelopeXml = zynxml::addbranch(frequencyParametersXml, "FREQUENCY_ENVELOPE");
            FreqEnvelope->add2XML(frequencyEnvelopeXml, minimal);
        }
        zynxml::addparbool(frequencyParametersXml, "freq_lfo_enabled", PFreqLfoEnabled);
        if((PFreqLfoEnabled != 0) || (!minimal)) {
            QDomElement frequencyLfoXml = zynxml::addbranch(frequencyParametersXml, "FREQUENCY_LFO");
            FreqLfo->add2XML(frequencyLfoXml, minimal);
        }
    }


    if((PFilterEnabled != 0) || (!minimal)) {
        QDomElement filterParametersXml = zynxml::addbranch(xml, "FILTER_PARAMETERS");
        {
            QDomElement filterXml = zynxml::addbranch(filterParametersXml, "FILTER");
            VoiceFilter->add2XML(filterXml, minimal);
        }

        zynxml::addparbool(filterParametersXml, "filter_envelope_enabled",
                        PFilterEnvelopeEnabled);
        if((PFilterEnvelopeEnabled != 0) || (!minimal)) {
            QDomElement filterEnvelopeXml = zynxml::addbranch(filterParametersXml, "FILTER_ENVELOPE");
            FilterEnvelope->add2XML(filterEnvelopeXml, minimal);
        }

        zynxml::addparbool(filterParametersXml, "filter_lfo_enabled",
                        PFilterLfoEnabled);
        if((PFilterLfoEnabled != 0) || (!minimal)) {
            QDomElement filterLfoXml = zynxml::addbranch(filterParametersXml, "FILTER_LFO");
            FilterLfo->add2XML(filterLfoXml, minimal);
        }
    }

    if((PFMEnabled != 0) || (fmoscilused != 0)
       || (!minimal)) {
        {
            QDomElement fmParametersXml = zynxml::addbranch(xml, "FM_PARAMETERS");
            zynxml::addpar(fmParametersXml, "input_voice", PFMVoice);

            zynxml::addpar(fmParametersXml, "volume", PFMVolume);
            zynxml::addpar(fmParametersXml, "volume_damp", PFMVolumeDamp);
            zynxml::addpar(fmParametersXml, "velocity_sensing",
                        PFMVelocityScaleFunction);

            zynxml::addparbool(fmParametersXml, "amp_envelope_enabled",
                            PFMAmpEnvelopeEnabled);
            if((PFMAmpEnvelopeEnabled != 0) || (!minimal)) {
                QDomElement amplitudeEnvelopeXml = zynxml::addbranch(fmParametersXml, "AMPLITUDE_ENVELOPE");
                FMAmpEnvelope->add2XML(amplitudeEnvelopeXml, minimal);
            }
            {
                QDomElement modulatorXml = zynxml::addbranch(fmParametersXml, "MODULATOR");
                zynxml::addpar(modulatorXml, "detune", PFMDetune);
                zynxml::addpar(modulatorXml, "coarse_detune", PFMCoarseDetune);
                zynxml::addpar(modulatorXml, "detune_type", PFMDetuneType);

                zynxml::addparbool(modulatorXml, "freq_envelope_enabled",
                                PFMFreqEnvelopeEnabled);
                if((PFMFreqEnvelopeEnabled != 0) || (!minimal)) {
                    QDomElement frequencyEnvelopeXml = zynxml::addbranch(modulatorXml, "FREQUENCY_ENVELOPE");
                    FMFreqEnvelope->add2XML(frequencyEnvelopeXml, minimal);
                }

                {
                    QDomElement oscilXml = zynxml::addbranch(modulatorXml, "OSCIL");
                    FMSmp->add2XML(oscilXml, minimal);
                }

            }
        }
    }
}

void ADnoteGlobalParam::add2XML(QDomElement &xml, bool minimal)
{
    zynxml::addparbool(xml, "stereo", PStereo);

    {
        QDomElement amplitudeParametersXml = zynxml::addbranch(xml, "AMPLITUDE_PARAMETERS");
        zynxml::addpar(amplitudeParametersXml, "volume", PVolume);
        zynxml::addpar(amplitudeParametersXml, "panning", PPanning);
        zynxml::addpar(amplitudeParametersXml, "velocity_sensing", PAmpVelocityScaleFunction);
        zynxml::addpar(amplitudeParametersXml, "punch_strength", PPunchStrength);
        zynxml::addpar(amplitudeParametersXml, "punch_time", PPunchTime);
        zynxml::addpar(amplitudeParametersXml, "punch_stretch", PPunchStretch);
        zynxml::addpar(amplitudeParametersXml, "punch_velocity_sensing", PPunchVelocitySensing);
        zynxml::addpar(amplitudeParametersXml, "harmonic_randomness_grouping", Hrandgrouping);

        {
            QDomElement amplitudeEnvelopeXml = zynxml::addbranch(amplitudeParametersXml, "AMPLITUDE_ENVELOPE");
            AmpEnvelope->add2XML(amplitudeEnvelopeXml, minimal);
        }

        {
            QDomElement amplitudeLfoXml = zynxml::addbranch(amplitudeParametersXml, "AMPLITUDE_LFO");
            AmpLfo->add2XML(amplitudeLfoXml, minimal);
        }
    }

    {
        QDomElement frequencyParametersXml = zynxml::addbranch(xml, "FREQUENCY_PARAMETERS");
        zynxml::addpar(frequencyParametersXml, "detune", PDetune);

        zynxml::addpar(frequencyParametersXml, "coarse_detune", PCoarseDetune);
        zynxml::addpar(frequencyParametersXml, "detune_type", PDetuneType);

        zynxml::addpar(frequencyParametersXml, "bandwidth", PBandwidth);

        {
            QDomElement frequencyEnvelopeXml = zynxml::addbranch(frequencyParametersXml, "FREQUENCY_ENVELOPE");
            FreqEnvelope->add2XML(frequencyEnvelopeXml, minimal);
        }

        {
            QDomElement frequencyLfoXml = zynxml::addbranch(frequencyParametersXml, "FREQUENCY_LFO");
            FreqLfo->add2XML(frequencyLfoXml, minimal);
        }
    }


    {
        QDomElement filterParametersXml = zynxml::addbranch(xml, "FILTER_PARAMETERS");
        zynxml::addpar(filterParametersXml, "velocity_sensing_amplitude", PFilterVelocityScale);
        zynxml::addpar(filterParametersXml, "velocity_sensing", PFilterVelocityScaleFunction);

        {
            QDomElement filterXml = zynxml::addbranch(filterParametersXml, "FILTER");
            GlobalFilter->add2XML(filterXml, minimal);
        }

        {
            QDomElement filterEnvelopeXml = zynxml::addbranch(filterParametersXml, "FILTER_ENVELOPE");
            FilterEnvelope->add2XML(filterEnvelopeXml, minimal);
        }

        {
            QDomElement filterLfoXml = zynxml::addbranch(filterParametersXml, "FILTER_LFO");
            FilterLfo->add2XML(filterLfoXml, minimal);
        }
    }

    {
        QDomElement resonanceXml = zynxml::addbranch(xml, "RESONANCE");
        Reson->add2XML(resonanceXml, minimal);
    }
}

void ADnoteParameters::add2XML(QDomElement &xml, bool minimal)
{
    GlobalPar.add2XML(xml, minimal);
    for(int nvoice = 0; nvoice < NUM_VOICES; ++nvoice) {
        QDomElement voiceXml = zynxml::addbranch(xml, "VOICE", nvoice);
        add2XMLsection(voiceXml, nvoice, minimal);
    }
}


void ADnoteGlobalParam::getfromXML(const QDomElement &xml)
{
    PStereo = zynxml::getparbool(xml, "stereo", PStereo);

    if(const QDomElement amplitudeParametersXml = zynxml::branch(xml, "AMPLITUDE_PARAMETERS"); !amplitudeParametersXml.isNull()) {
        PVolume  = zynxml::getpar127(amplitudeParametersXml, "volume", PVolume);
        PPanning = zynxml::getpar127(amplitudeParametersXml, "panning", PPanning);
        PAmpVelocityScaleFunction = zynxml::getpar127(amplitudeParametersXml, "velocity_sensing",
                                                   PAmpVelocityScaleFunction);

        PPunchStrength = zynxml::getpar127(amplitudeParametersXml, "punch_strength", PPunchStrength);
        PPunchTime     = zynxml::getpar127(amplitudeParametersXml, "punch_time", PPunchTime);
        PPunchStretch  = zynxml::getpar127(amplitudeParametersXml, "punch_stretch", PPunchStretch);
        PPunchVelocitySensing = zynxml::getpar127(amplitudeParametersXml, "punch_velocity_sensing",
                                               PPunchVelocitySensing);
        Hrandgrouping = zynxml::getpar127(amplitudeParametersXml, "harmonic_randomness_grouping",
                                       Hrandgrouping);

        if(const QDomElement amplitudeEnvelopeXml = zynxml::branch(amplitudeParametersXml, "AMPLITUDE_ENVELOPE"); !amplitudeEnvelopeXml.isNull()) {
            AmpEnvelope->getfromXML(amplitudeEnvelopeXml);
        }

        if(const QDomElement amplitudeLfoXml = zynxml::branch(amplitudeParametersXml, "AMPLITUDE_LFO"); !amplitudeLfoXml.isNull()) {
            AmpLfo->getfromXML(amplitudeLfoXml);
        }

    }

    if(const QDomElement frequencyParametersXml = zynxml::branch(xml, "FREQUENCY_PARAMETERS"); !frequencyParametersXml.isNull()) {
        PDetune = zynxml::getpar(frequencyParametersXml, "detune", PDetune, 0, 16383);
        PCoarseDetune = zynxml::getpar(frequencyParametersXml, "coarse_detune", PCoarseDetune, 0, 16383);
        PDetuneType   = zynxml::getpar127(frequencyParametersXml, "detune_type", PDetuneType);
        PBandwidth    = zynxml::getpar127(frequencyParametersXml, "bandwidth", PBandwidth);

        {
            const QDomElement frequencyEnvelopeXml = zynxml::branch(frequencyParametersXml, "FREQUENCY_ENVELOPE");
            FreqEnvelope->getfromXML(frequencyEnvelopeXml);
        }

        {
            const QDomElement frequencyLfoXml = zynxml::branch(frequencyParametersXml, "FREQUENCY_LFO");
            FreqLfo->getfromXML(frequencyLfoXml);
        }

    }


    if(const QDomElement filterParametersXml = zynxml::branch(xml, "FILTER_PARAMETERS"); !filterParametersXml.isNull()) {
        PFilterVelocityScale = zynxml::getpar127(filterParametersXml, "velocity_sensing_amplitude",
                                              PFilterVelocityScale);
        PFilterVelocityScaleFunction = zynxml::getpar127(filterParametersXml, 
            "velocity_sensing",
            PFilterVelocityScaleFunction);

        {
            const QDomElement filterXml = zynxml::branch(filterParametersXml, "FILTER");
            GlobalFilter->getfromXML(filterXml);
        }

        {
            const QDomElement filterEnvelopeXml = zynxml::branch(filterParametersXml, "FILTER_ENVELOPE");
            FilterEnvelope->getfromXML(filterEnvelopeXml);
        }

        {
            const QDomElement filterLfoXml = zynxml::branch(filterParametersXml, "FILTER_LFO");
            FilterLfo->getfromXML(filterLfoXml);
        }
    }

    if(const QDomElement resonanceXml = zynxml::branch(xml, "RESONANCE"); !resonanceXml.isNull()) {
        Reson->getfromXML(resonanceXml);
    }
}

void ADnoteParameters::getfromXML(const QDomElement &xml)
{
    GlobalPar.getfromXML(xml);

    for(int nvoice = 0; nvoice < NUM_VOICES; ++nvoice) {
        VoicePar[nvoice].Enabled = 0;
        {
            const QDomElement voiceXml = zynxml::branch(xml, "VOICE", nvoice);
            if(voiceXml.isNull())
                continue;
            getfromXMLsection(voiceXml, nvoice);
        }
    }
}

void ADnoteParameters::getfromXMLsection(const QDomElement &xml, int n)
{
    int nvoice = n;
    if(nvoice >= NUM_VOICES)
        return;

    VoicePar[nvoice].getfromXML(xml, nvoice);
}


void ADnoteVoiceParam::getfromXML(const QDomElement &xml, unsigned nvoice)
{
    Enabled     = zynxml::getparbool(xml, "enabled", 0);
    Unison_size = zynxml::getpar127(xml, "unison_size", Unison_size);
    Unison_frequency_spread = zynxml::getpar127(xml, "unison_frequency_spread",
                                             Unison_frequency_spread);
    Unison_stereo_spread = zynxml::getpar127(xml, "unison_stereo_spread",
                                          Unison_stereo_spread);
    Unison_vibratto = zynxml::getpar127(xml, "unison_vibratto", Unison_vibratto);
    Unison_vibratto_speed = zynxml::getpar127(xml, "unison_vibratto_speed",
                                           Unison_vibratto_speed);
    Unison_invert_phase = zynxml::getpar127(xml, "unison_invert_phase",
                                         Unison_invert_phase);
    Unison_phase_randomness = zynxml::getpar127(xml, "unison_phase_randomness",
						Unison_phase_randomness);

    Type       = zynxml::getpar127(xml, "type", Type);
    PDelay     = zynxml::getpar127(xml, "delay", PDelay);
    Presonance = zynxml::getparbool(xml, "resonance", Presonance);

    Pextoscil   = zynxml::getpar(xml, "ext_oscil", -1, -1, nvoice - 1);
    PextFMoscil = zynxml::getpar(xml, "ext_fm_oscil", -1, -1, nvoice - 1);

    Poscilphase    = zynxml::getpar127(xml, "oscil_phase", Poscilphase);
    PFMoscilphase  = zynxml::getpar127(xml, "oscil_fm_phase", PFMoscilphase);
    PFilterEnabled = zynxml::getparbool(xml, "filter_enabled", PFilterEnabled);
    Pfilterbypass  = zynxml::getparbool(xml, "filter_bypass", Pfilterbypass);
    PFMEnabled     = zynxml::getpar127(xml, "fm_enabled", PFMEnabled);

    if(const QDomElement oscilXml = zynxml::branch(xml, "OSCIL"); !oscilXml.isNull()) {
        OscilSmp->getfromXML(oscilXml);
    }


    if(const QDomElement amplitudeParametersXml = zynxml::branch(xml, "AMPLITUDE_PARAMETERS"); !amplitudeParametersXml.isNull()) {
        PPanning     = zynxml::getpar127(amplitudeParametersXml, "panning", PPanning);
        PVolume      = zynxml::getpar127(amplitudeParametersXml, "volume", PVolume);
        PVolumeminus = zynxml::getparbool(amplitudeParametersXml, "volume_minus", PVolumeminus);
        PAmpVelocityScaleFunction = zynxml::getpar127(amplitudeParametersXml, "velocity_sensing",
                                                   PAmpVelocityScaleFunction);

        PAmpEnvelopeEnabled = zynxml::getparbool(amplitudeParametersXml, "amp_envelope_enabled",
                                              PAmpEnvelopeEnabled);
        if(const QDomElement amplitudeEnvelopeXml = zynxml::branch(amplitudeParametersXml, "AMPLITUDE_ENVELOPE"); !amplitudeEnvelopeXml.isNull()) {
            AmpEnvelope->getfromXML(amplitudeEnvelopeXml);
        }

        PAmpLfoEnabled = zynxml::getparbool(amplitudeParametersXml, "amp_lfo_enabled", PAmpLfoEnabled);
        if(const QDomElement amplitudeLfoXml = zynxml::branch(amplitudeParametersXml, "AMPLITUDE_LFO"); !amplitudeLfoXml.isNull()) {
            AmpLfo->getfromXML(amplitudeLfoXml);
        }
    }

    if(const QDomElement frequencyParametersXml = zynxml::branch(xml, "FREQUENCY_PARAMETERS"); !frequencyParametersXml.isNull()) {
        Pfixedfreq    = zynxml::getparbool(frequencyParametersXml, "fixed_freq", Pfixedfreq);
        PfixedfreqET  = zynxml::getpar127(frequencyParametersXml, "fixed_freq_et", PfixedfreqET);
        PDetune       = zynxml::getpar(frequencyParametersXml, "detune", PDetune, 0, 16383);
        PCoarseDetune = zynxml::getpar(frequencyParametersXml, "coarse_detune", PCoarseDetune, 0, 16383);
        PDetuneType   = zynxml::getpar127(frequencyParametersXml, "detune_type", PDetuneType);
        PFreqEnvelopeEnabled = zynxml::getparbool(frequencyParametersXml, "freq_envelope_enabled",
                                               PFreqEnvelopeEnabled);

        if(const QDomElement frequencyEnvelopeXml = zynxml::branch(frequencyParametersXml, "FREQUENCY_ENVELOPE"); !frequencyEnvelopeXml.isNull()) {
            FreqEnvelope->getfromXML(frequencyEnvelopeXml);
        }

        PFreqLfoEnabled = zynxml::getparbool(frequencyParametersXml, "freq_lfo_enabled", PFreqLfoEnabled);

        if(const QDomElement frequencyLfoXml = zynxml::branch(frequencyParametersXml, "FREQUENCY_LFO"); !frequencyLfoXml.isNull()) {
            FreqLfo->getfromXML(frequencyLfoXml);
        }
    }

    if(const QDomElement filterParametersXml = zynxml::branch(xml, "FILTER_PARAMETERS"); !filterParametersXml.isNull()) {
        if(const QDomElement filterXml = zynxml::branch(filterParametersXml, "FILTER"); !filterXml.isNull()) {
            VoiceFilter->getfromXML(filterXml);
        }

        PFilterEnvelopeEnabled = zynxml::getparbool(filterParametersXml, "filter_envelope_enabled",
                                                 PFilterEnvelopeEnabled);
        if(const QDomElement filterEnvelopeXml = zynxml::branch(filterParametersXml, "FILTER_ENVELOPE"); !filterEnvelopeXml.isNull()) {
            FilterEnvelope->getfromXML(filterEnvelopeXml);
        }

        PFilterLfoEnabled = zynxml::getparbool(filterParametersXml, "filter_lfo_enabled",
                                            PFilterLfoEnabled);
        if(const QDomElement filterLfoXml = zynxml::branch(filterParametersXml, "FILTER_LFO"); !filterLfoXml.isNull()) {
            FilterLfo->getfromXML(filterLfoXml);
        }
    }

    if(const QDomElement fmParametersXml = zynxml::branch(xml, "FM_PARAMETERS"); !fmParametersXml.isNull()) {
        PFMVoice      = zynxml::getpar(fmParametersXml, "input_voice", PFMVoice, -1, nvoice - 1);
        PFMVolume     = zynxml::getpar127(fmParametersXml, "volume", PFMVolume);
        PFMVolumeDamp = zynxml::getpar127(fmParametersXml, "volume_damp", PFMVolumeDamp);
        PFMVelocityScaleFunction = zynxml::getpar127(fmParametersXml, "velocity_sensing",
                                                  PFMVelocityScaleFunction);

        PFMAmpEnvelopeEnabled = zynxml::getparbool(fmParametersXml, "amp_envelope_enabled",
                                                PFMAmpEnvelopeEnabled);
        if(const QDomElement amplitudeEnvelopeXml = zynxml::branch(fmParametersXml, "AMPLITUDE_ENVELOPE"); !amplitudeEnvelopeXml.isNull()) {
            FMAmpEnvelope->getfromXML(amplitudeEnvelopeXml);
        }

        if(const QDomElement modulatorXml = zynxml::branch(fmParametersXml, "MODULATOR"); !modulatorXml.isNull()) {
            PFMDetune = zynxml::getpar(modulatorXml, "detune", PFMDetune, 0, 16383);
            PFMCoarseDetune = zynxml::getpar(modulatorXml, "coarse_detune",
                                          PFMCoarseDetune,
                                          0,
                                          16383);
            PFMDetuneType = zynxml::getpar127(modulatorXml, "detune_type", PFMDetuneType);

            PFMFreqEnvelopeEnabled = zynxml::getparbool(modulatorXml, "freq_envelope_enabled",
                                                     PFMFreqEnvelopeEnabled);
            if(const QDomElement frequencyEnvelopeXml = zynxml::branch(modulatorXml, "FREQUENCY_ENVELOPE"); !frequencyEnvelopeXml.isNull()) {
                FMFreqEnvelope->getfromXML(frequencyEnvelopeXml);
            }

            if(const QDomElement oscilXml = zynxml::branch(modulatorXml, "OSCIL"); !oscilXml.isNull()) {
                FMSmp->getfromXML(oscilXml);
            }

        }
    }
}
