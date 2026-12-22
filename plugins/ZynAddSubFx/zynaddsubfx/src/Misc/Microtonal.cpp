/*
  ZynAddSubFX - a software synthesizer

  Microtonal.cpp - Tuning settings and microtonal capabilities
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
#include <string.h>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>

// Qt port 1.3.0.06, requested by Forrest Cowcat: the .scl / .kbm reading without sscanf and fopen (C4996).
// These return what sscanf returned for "%d", "%f" and "%d/%d": the number of values read, 0 if the
// text does not start with one, or -1 (EOF) if it has nothing but white space.
namespace
{
const char *skipspace(const char *s)
{
    while(*s && std::isspace(static_cast<unsigned char>(*s)))
        ++s;
    return s;
}
int scanint(const char *s, int *x)
{
    s = skipspace(s);
    if(*s == 0)
        return -1;
    char *end;
    const long v = std::strtol(s, &end, 10);
    if(end == s)
        return 0;
    *x = static_cast<int>(v);
    return 1;
}
int scanfloat(const char *s, float *x)
{
    s = skipspace(s);
    if(*s == 0)
        return -1;
    char *end;
    const float v = std::strtof(s, &end);
    if(end == s)
        return 0;
    *x = v;
    return 1;
}
int scanfraction(const char *s, int *x1, int *x2) // "%d/%d": no white space before the '/'
{
    const int n = scanint(s, x1);
    if(n != 1)
        return n;
    char *end;
    std::strtol(skipspace(s), &end, 10); // where the first number ended
    if(*end != '/')
        return 1;
    return (scanint(end + 1, x2) == 1) ? 2 : 1;
}
// fgets(line, size, file): a line with its '\n', at most size - 1 characters; false at the end of the file
bool getline500(std::istream &file, char *line, int size)
{
    int n = 0;
    char c;
    while(n < size - 1 && file.get(c)) {
        line[n++] = c;
        if(c == '\n')
            break;
    }
    line[n] = 0;
    return n > 0;
}
std::ifstream openutf8(const char *filename) // the UI gives UTF-8 names; they open on Windows too
{
    const std::string name(filename);
    return std::ifstream(std::filesystem::path(std::u8string(name.begin(), name.end())));
}
}
#include "Microtonal.h"
#include <QDomDocument> // ZynXml.h only declares the classes -- requested by Forrest Cowcat

#define MAX_LINE_SIZE 80

Microtonal::Microtonal()
{
    Pname    = new unsigned char[MICROTONAL_MAX_NAME_LEN];
    Pcomment = new unsigned char[MICROTONAL_MAX_NAME_LEN];
    defaults();
}

void Microtonal::defaults()
{
    Pinvertupdown = 0;
    Pinvertupdowncenter = 60;
    octavesize  = 12;
    Penabled    = 0;
    PAnote      = 69;
    PAfreq      = 440.0f;
    Pscaleshift = 64;

    Pfirstkey       = 0;
    Plastkey        = 127;
    Pmiddlenote     = 60;
    Pmapsize        = 12;
    Pmappingenabled = 0;

    for(int i = 0; i < 128; ++i)
        Pmapping[i] = i;

    for(int i = 0; i < MAX_OCTAVE_SIZE; ++i) {
        octave[i].tuning = tmpoctave[i].tuning = powf(
                               2,
                               (i % octavesize
                                + 1) / 12.0f);
        octave[i].type = tmpoctave[i].type = 1;
        octave[i].x1   = tmpoctave[i].x1 = (i % octavesize + 1) * 100;
        octave[i].x2   = tmpoctave[i].x2 = 0;
    }
    octave[11].type = 2;
    octave[11].x1   = 2;
    octave[11].x2   = 1;
    for(int i = 0; i < MICROTONAL_MAX_NAME_LEN; ++i) {
        Pname[i]    = '\0';
        Pcomment[i] = '\0';
    }
    snprintf((char *) Pname, MICROTONAL_MAX_NAME_LEN, "12tET");
    snprintf((char *) Pcomment,
             MICROTONAL_MAX_NAME_LEN,
             "Equal Temperament 12 notes per octave");
    Pglobalfinedetune = 64;
}

Microtonal::~Microtonal()
{
    delete [] Pname;
    delete [] Pcomment;
}

/*
 * Get the size of the octave
 */
unsigned char Microtonal::getoctavesize() const
{
    if(Penabled != 0)
        return octavesize;
    else
        return 12;
}

/*
 * Get the frequency according the note number
 */
float Microtonal::getnotefreq(int note, int keyshift) const
{
    // in this function will appears many times things like this:
    // var=(a+b*100)%b
    // I had written this way because if I use var=a%b gives unwanted results when a<0
    // This is the same with divisions.

    if((Pinvertupdown != 0) && ((Pmappingenabled == 0) || (Penabled == 0)))
        note = (int) Pinvertupdowncenter * 2 - note;

    //compute global fine detune
    float globalfinedetunerap = powf(2.0f,
                                     (Pglobalfinedetune - 64.0f) / 1200.0f);       //-64.0f .. 63.0f cents

    if(Penabled == 0)
        return powf(2.0f,
                    (note - PAnote
                     + keyshift) / 12.0f) * PAfreq * globalfinedetunerap;                     //12tET

    int scaleshift =
        ((int)Pscaleshift - 64 + (int) octavesize * 100) % octavesize;

    //compute the keyshift
    float rap_keyshift = 1.0f;
    if(keyshift != 0) {
        int kskey = (keyshift + (int)octavesize * 100) % octavesize;
        int ksoct = (keyshift + (int)octavesize * 100) / octavesize - 100;
        rap_keyshift  = (kskey == 0) ? (1.0f) : (octave[kskey - 1].tuning);
        rap_keyshift *= powf(octave[octavesize - 1].tuning, ksoct);
    }

    //if the mapping is enabled
    if(Pmappingenabled != 0) {
        if((note < Pfirstkey) || (note > Plastkey))
            return -1.0f;
        //Compute how many mapped keys are from middle note to reference note
        //and find out the proportion between the freq. of middle note and "A" note
        int tmp = PAnote - Pmiddlenote, minus = 0;
        if(tmp < 0) {
            tmp   = -tmp;
            minus = 1;
        }
        int deltanote = 0;
        for(int i = 0; i < tmp; ++i)
            if(Pmapping[i % Pmapsize] >= 0)
                deltanote++;
        float rap_anote_middlenote =
            (deltanote ==
             0) ? (1.0f) : (octave[(deltanote - 1) % octavesize].tuning);
        if(deltanote != 0)
            rap_anote_middlenote *=
                powf(octave[octavesize - 1].tuning,
                     (deltanote - 1) / octavesize);
        if(minus != 0)
            rap_anote_middlenote = 1.0f / rap_anote_middlenote;

        //Convert from note (midi) to degree (note from the tunning)
        int degoct =
            (note - (int)Pmiddlenote + (int) Pmapsize
             * 200) / (int)Pmapsize - 200;
        int degkey = (note - Pmiddlenote + (int)Pmapsize * 100) % Pmapsize;
        degkey = Pmapping[degkey];
        if(degkey < 0)
            return -1.0f;           //this key is not mapped

        //invert the keyboard upside-down if it is asked for
        //TODO: do the right way by using Pinvertupdowncenter
        if(Pinvertupdown != 0) {
            degkey = octavesize - degkey - 1;
            degoct = -degoct;
        }
        //compute the frequency of the note
        degkey  = degkey + scaleshift;
        degoct += degkey / octavesize;
        degkey %= octavesize;

        float freq = (degkey == 0) ? (1.0f) : octave[degkey - 1].tuning;
        freq *= powf(octave[octavesize - 1].tuning, degoct);
        freq *= PAfreq / rap_anote_middlenote;
        freq *= globalfinedetunerap;
        if(scaleshift != 0)
            freq /= octave[scaleshift - 1].tuning;
        return freq * rap_keyshift;
    }
    else {  //if the mapping is disabled
        int nt    = note - PAnote + scaleshift;
        int ntkey = (nt + (int)octavesize * 100) % octavesize;
        int ntoct = (nt - ntkey) / octavesize;

        float oct  = octave[octavesize - 1].tuning;
        float freq =
            octave[(ntkey + octavesize - 1) % octavesize].tuning * powf(oct,
                                                                        ntoct)
            * PAfreq;
        if(ntkey == 0)
            freq /= oct;
        if(scaleshift != 0)
            freq /= octave[scaleshift - 1].tuning;
//	fprintf(stderr,"note=%d freq=%.3f cents=%d\n",note,freq,(int)floor(logf(freq/PAfreq)/logf(2.0f)*1200.0f+0.5f));
        freq *= globalfinedetunerap;
        return freq * rap_keyshift;
    }
}

bool Microtonal::operator==(const Microtonal &micro) const
{
    return !(*this != micro);
}

bool Microtonal::operator!=(const Microtonal &micro) const
{
    //A simple macro to test equality MiCRotonal EQuals (not the perfect
    //approach, but good enough)
#define MCREQ(x) if(x != micro.x) \
        return true

    //for floats
#define FMCREQ(x) if(!((x < micro.x + 0.0001f) && (x > micro.x - 0.0001f))) \
        return true

    MCREQ(Pinvertupdown);
    MCREQ(Pinvertupdowncenter);
    MCREQ(octavesize);
    MCREQ(Penabled);
    MCREQ(PAnote);
    FMCREQ(PAfreq);
    MCREQ(Pscaleshift);

    MCREQ(Pfirstkey);
    MCREQ(Plastkey);
    MCREQ(Pmiddlenote);
    MCREQ(Pmapsize);
    MCREQ(Pmappingenabled);

    for(int i = 0; i < 128; ++i)
        MCREQ(Pmapping[i]);

    for(int i = 0; i < octavesize; ++i) {
        FMCREQ(octave[i].tuning);
        MCREQ(octave[i].type);
        MCREQ(octave[i].x1);
        MCREQ(octave[i].x2);
    }
    if(strcmp((const char *)this->Pname, (const char *)micro.Pname))
        return true;
    if(strcmp((const char *)this->Pcomment, (const char *)micro.Pcomment))
        return true;
    MCREQ(Pglobalfinedetune);
    return false;

    //undefine macros, as they are no longer needed
#undef MCREQ
#undef FMCREQ
}


/*
 * Convert a line to tunings; returns -1 if it ok
 */
int Microtonal::linetotunings(unsigned int nline, const char *line)
{
    int   x1 = -1, x2 = -1, type = -1;
    float x  = -1.0f, tmp, tuning = 1.0f;
    if(strstr(line, "/") == NULL) {
        if(strstr(line, ".") == NULL) { // M case (M=M/1)
            scanint(line, &x1);
            x2   = 1;
            type = 2; //division
        }
        else {  // float number case
            scanfloat(line, &x);
            if(x < 0.000001f)
                return 1;
            type = 1; //float type(cents)
        }
    }
    else {  // M/N case
        scanfraction(line, &x1, &x2);
        if((x1 < 0) || (x2 < 0))
            return 1;
        if(x2 == 0)
            x2 = 1;
        type = 2; //division
    }

    if(x1 <= 0)
        x1 = 1;     //not allow zero frequency sounds (consider 0 as 1)

    //convert to float if the number are too big
    if((type == 2)
       && ((x1 > (128 * 128 * 128 - 1)) || (x2 > (128 * 128 * 128 - 1)))) {
        type = 1;
        x    = ((float) x1) / x2;
    }
    switch(type) {
        case 1:
            x1     = (int) floor(x);
            tmp    = fmod(x, 1.0f);
            x2     = (int) (floor(tmp * 1e6));
            tuning = powf(2.0f, x / 1200.0f);
            break;
        case 2:
            x      = ((float)x1) / x2;
            tuning = x;
            break;
    }

    tmpoctave[nline].tuning = tuning;
    tmpoctave[nline].type   = type;
    tmpoctave[nline].x1     = x1;
    tmpoctave[nline].x2     = x2;

    return -1; //ok
}

/*
 * Convert the text to tunnings
 */
int Microtonal::texttotunings(const char *text)
{
    unsigned int i, k = 0, nl = 0;
    char *lin;
    lin = new char[MAX_LINE_SIZE + 1];
    while(k < strlen(text)) {
        for(i = 0; i < MAX_LINE_SIZE; ++i) {
            lin[i] = text[k++];
            if(lin[i] < 0x20)
                break;
        }
        lin[i] = '\0';
        if(strlen(lin) == 0)
            continue;
        int err = linetotunings(nl, lin);
        if(err != -1) {
            delete [] lin;
            return nl; //Parse error
        }
        nl++;
    }
    delete [] lin;
    if(nl > MAX_OCTAVE_SIZE)
        nl = MAX_OCTAVE_SIZE;
    if(nl == 0)
        return -2;        //the input is empty
    octavesize = nl;
    for(i = 0; i < octavesize; ++i) {
        octave[i].tuning = tmpoctave[i].tuning;
        octave[i].type   = tmpoctave[i].type;
        octave[i].x1     = tmpoctave[i].x1;
        octave[i].x2     = tmpoctave[i].x2;
    }
    return -1; //ok
}

/*
 * Convert the text to mapping
 */
void Microtonal::texttomapping(const char *text)
{
    unsigned int i, k = 0;
    char *lin;
    lin = new char[MAX_LINE_SIZE + 1];
    for(i = 0; i < 128; ++i)
        Pmapping[i] = -1;
    int tx = 0;
    while(k < strlen(text)) {
        for(i = 0; i < MAX_LINE_SIZE; ++i) {
            lin[i] = text[k++];
            if(lin[i] < 0x20)
                break;
        }
        lin[i] = '\0';
        if(strlen(lin) == 0)
            continue;

        int tmp = 0;
        if(scanint(lin, &tmp) == 0)
            tmp = -1;
        if(tmp < -1)
            tmp = -1;
        Pmapping[tx] = tmp;

        if((tx++) > 127)
            break;
    }
    delete [] lin;

    if(tx == 0)
        tx = 1;
    Pmapsize = tx;
}

/*
 * Convert tunning to text line
 */
void Microtonal::tuningtoline(int n, char *line, int maxn)
{
    if((n > octavesize) || (n > MAX_OCTAVE_SIZE)) {
        line[0] = '\0';
        return;
    }
    if(octave[n].type == 1)
        snprintf(line, maxn, "%d.%06d", octave[n].x1, octave[n].x2);
    if(octave[n].type == 2)
        snprintf(line, maxn, "%d/%d", octave[n].x1, octave[n].x2);
}


int Microtonal::loadline(std::istream &file, char *line)
{
    do {
        if(!getline500(file, line, 500))
            return 1;
    } while(line[0] == '!');
    return 0;
}
/*
 * Loads the tunnings from a scl file
 */
int Microtonal::loadscl(const char *filename)
{
    // (a file that did not open was used anyway before - fseek on a null FILE* - and every early
    // return left the file open; the stream checks and closes itself)
    std::ifstream file = openutf8(filename);
    if(!file.is_open())
        return 2;
    char  tmp[500];
    //loads the short description
    if(loadline(file, &tmp[0]) != 0)
        return 2;
    for(int i = 0; i < 500; ++i)
        if(tmp[i] < 32)
            tmp[i] = 0;
    // The description is cut to the name length on purpose; a bounded copy states that instead of a
    // snprintf GCC warns about (-Wformat-truncation). Same result. -- requested by Forrest Cowcat
    {
        const size_t len = std::find(tmp, tmp + sizeof(tmp), 0) - tmp; // never past tmp
        const size_t n = std::min(len, size_t(MICROTONAL_MAX_NAME_LEN - 1));
        memcpy(Pname, tmp, n);
        Pname[n] = 0;
        memcpy(Pcomment, tmp, n);
        Pcomment[n] = 0;
    }
    //loads the number of the notes
    if(loadline(file, &tmp[0]) != 0)
        return 2;
    int nnotes = MAX_OCTAVE_SIZE;
    scanint(&tmp[0], &nnotes);
    if(nnotes > MAX_OCTAVE_SIZE)
        return 2;
    //load the tunnings
    for(int nline = 0; nline < nnotes; ++nline) {
        if(loadline(file, &tmp[0]) != 0)
            return 2;
        linetotunings(nline, &tmp[0]);
    }
    file.close();

    octavesize = nnotes;
    for(int i = 0; i < octavesize; ++i) {
        octave[i].tuning = tmpoctave[i].tuning;
        octave[i].type   = tmpoctave[i].type;
        octave[i].x1     = tmpoctave[i].x1;
        octave[i].x2     = tmpoctave[i].x2;
    }

    return 0;
}

/*
 * Loads the mapping from a kbm file
 */
int Microtonal::loadkbm(const char *filename)
{
    std::ifstream file = openutf8(filename); // (see loadscl)
    if(!file.is_open())
        return 2;
    int   x;
    char  tmp[500];

    //loads the mapsize (a blank line is an error now: it left x unset before - sscanf gave EOF, not 0)
    if(loadline(file, &tmp[0]) != 0)
        return 2;
    if(scanint(&tmp[0], &x) != 1)
        return 2;
    if(x < 1)
        x = 0;
    if(x > 127)
        x = 127;     //just in case...
    Pmapsize = x;
    //loads first MIDI note to retune
    if(loadline(file, &tmp[0]) != 0)
        return 2;
    if(scanint(&tmp[0], &x) != 1)
        return 2;
    if(x < 1)
        x = 0;
    if(x > 127)
        x = 127;     //just in case...
    Pfirstkey = x;
    //loads last MIDI note to retune
    if(loadline(file, &tmp[0]) != 0)
        return 2;
    if(scanint(&tmp[0], &x) != 1)
        return 2;
    if(x < 1)
        x = 0;
    if(x > 127)
        x = 127;     //just in case...
    Plastkey = x;
    //loads last the middle note where scale fro scale degree=0
    if(loadline(file, &tmp[0]) != 0)
        return 2;
    if(scanint(&tmp[0], &x) != 1)
        return 2;
    if(x < 1)
        x = 0;
    if(x > 127)
        x = 127;     //just in case...
    Pmiddlenote = x;
    //loads the reference note
    if(loadline(file, &tmp[0]) != 0)
        return 2;
    if(scanint(&tmp[0], &x) != 1)
        return 2;
    if(x < 1)
        x = 0;
    if(x > 127)
        x = 127;     //just in case...
    PAnote = x;
    //loads the reference freq.
    if(loadline(file, &tmp[0]) != 0)
        return 2;
    float tmpPAfreq = 440.0f;
    if(scanfloat(&tmp[0], &tmpPAfreq) == 0) // a blank line keeps 440 Hz, as before
        return 2;
    PAfreq = tmpPAfreq;

    //the scale degree(which is the octave) is not loaded, it is obtained by the tunnings with getoctavesize() method
    if(loadline(file, &tmp[0]) != 0)
        return 2;

    //load the mappings
    if(Pmapsize != 0) {
        for(int nline = 0; nline < Pmapsize; ++nline) {
            if(loadline(file, &tmp[0]) != 0)
                return 2;
            if(scanint(&tmp[0], &x) != 1) // a blank line too (it kept the previous key before)
                x = -1;
            Pmapping[nline] = x;
        }
        Pmappingenabled = 1;
    }
    else {
        Pmappingenabled = 0;
        Pmapping[0]     = 0;
        Pmapsize = 1;
    }
    file.close();

    return 0;
}



void Microtonal::add2XML(QDomElement &xml, bool minimal) const
{
    zynxml::addparstr(xml, "name", (char *) Pname);
    zynxml::addparstr(xml, "comment", (char *) Pcomment);

    zynxml::addparbool(xml, "invert_up_down", Pinvertupdown);
    zynxml::addpar(xml, "invert_up_down_center", Pinvertupdowncenter);

    zynxml::addparbool(xml, "enabled", Penabled);
    zynxml::addpar(xml, "global_fine_detune", Pglobalfinedetune);

    zynxml::addpar(xml, "a_note", PAnote);
    zynxml::addparreal(xml, "a_freq", PAfreq);

    if((Penabled == 0) && (minimal))
        return;

    {
        QDomElement scaleXml = zynxml::addbranch(xml, "SCALE");
        zynxml::addpar(scaleXml, "scale_shift", Pscaleshift);
        zynxml::addpar(scaleXml, "first_key", Pfirstkey);
        zynxml::addpar(scaleXml, "last_key", Plastkey);
        zynxml::addpar(scaleXml, "middle_note", Pmiddlenote);

        {
            QDomElement octaveXml = zynxml::addbranch(scaleXml, "OCTAVE");
            zynxml::addpar(octaveXml, "octave_size", octavesize);
            for(int i = 0; i < octavesize; ++i) {
                QDomElement degreeXml = zynxml::addbranch(octaveXml, "DEGREE", i);
                if(octave[i].type == 1)
                    zynxml::addparreal(degreeXml, "cents", octave[i].tuning);
                ;
                if(octave[i].type == 2) {
                    zynxml::addpar(degreeXml, "numerator", octave[i].x1);
                    zynxml::addpar(degreeXml, "denominator", octave[i].x2);
                }
            }
        }

        {
            QDomElement keyboardMappingXml = zynxml::addbranch(scaleXml, "KEYBOARD_MAPPING");
            zynxml::addpar(keyboardMappingXml, "map_size", Pmapsize);
            zynxml::addpar(keyboardMappingXml, "mapping_enabled", Pmappingenabled);
            for(int i = 0; i < Pmapsize; ++i) {
                QDomElement keymapXml = zynxml::addbranch(keyboardMappingXml, "KEYMAP", i);
                zynxml::addpar(keymapXml, "degree", Pmapping[i]);
            }

        }
    }
}

void Microtonal::getfromXML(const QDomElement &xml)
{
    zynxml::getparstr(xml, "name", (char *) Pname, MICROTONAL_MAX_NAME_LEN);
    zynxml::getparstr(xml, "comment", (char *) Pcomment, MICROTONAL_MAX_NAME_LEN);

    Pinvertupdown = zynxml::getparbool(xml, "invert_up_down", Pinvertupdown);
    Pinvertupdowncenter = zynxml::getpar127(xml, "invert_up_down_center",
                                         Pinvertupdowncenter);

    Penabled = zynxml::getparbool(xml, "enabled", Penabled);
    Pglobalfinedetune = zynxml::getpar127(xml, "global_fine_detune", Pglobalfinedetune);

    PAnote = zynxml::getpar127(xml, "a_note", PAnote);
    PAfreq = zynxml::getparreal(xml, "a_freq", PAfreq, 1.0f, 10000.0f);

    if(const QDomElement scaleXml = zynxml::branch(xml, "SCALE"); !scaleXml.isNull()) {
        Pscaleshift = zynxml::getpar127(scaleXml, "scale_shift", Pscaleshift);
        Pfirstkey   = zynxml::getpar127(scaleXml, "first_key", Pfirstkey);
        Plastkey    = zynxml::getpar127(scaleXml, "last_key", Plastkey);
        Pmiddlenote = zynxml::getpar127(scaleXml, "middle_note", Pmiddlenote);

        if(const QDomElement octaveXml = zynxml::branch(scaleXml, "OCTAVE"); !octaveXml.isNull()) {
            octavesize = zynxml::getpar127(octaveXml, "octave_size", octavesize);
            for(int i = 0; i < octavesize; ++i) {
                const QDomElement degreeXml = zynxml::branch(octaveXml, "DEGREE", i);
                if(degreeXml.isNull())
                    continue;
                octave[i].x2     = 0;
                octave[i].tuning = zynxml::getparreal(degreeXml, "cents", octave[i].tuning);
                octave[i].x1     = zynxml::getpar127(degreeXml, "numerator", octave[i].x1);
                octave[i].x2     = zynxml::getpar127(degreeXml, "denominator", octave[i].x2);

                if(octave[i].x2 != 0)
                    octave[i].type = 2;
                else {
                    octave[i].type = 1;
                    //populate fields for display
                    float x = logf(octave[i].tuning) / LOG_2 * 1200.0f;
                    octave[i].x1 = (int) floor(x);
                    octave[i].x2 = (int) (floor(fmodf(x, 1.0f) * 1e6));
                }


            }
        }

        if(const QDomElement keyboardMappingXml = zynxml::branch(scaleXml, "KEYBOARD_MAPPING"); !keyboardMappingXml.isNull()) {
            Pmapsize = zynxml::getpar127(keyboardMappingXml, "map_size", Pmapsize);
            Pmappingenabled = zynxml::getpar127(keyboardMappingXml, "mapping_enabled", Pmappingenabled);
            for(int i = 0; i < Pmapsize; ++i) {
                const QDomElement keymapXml = zynxml::branch(keyboardMappingXml, "KEYMAP", i);
                if(keymapXml.isNull())
                    continue;
                Pmapping[i] = zynxml::getpar127(keymapXml, "degree", Pmapping[i]);
            }
        }
    }
}



int Microtonal::saveXML(const char *filename) const
{
    // QDomDocument + zynxml instead of the XMLwrapper object -- requested by Forrest Cowcat
    QDomDocument doc = zynxml::newDocument();
    QDomElement root = zynxml::root(doc);
    {
        QDomElement microtonalXml = zynxml::addbranch(root, "MICROTONAL");
        add2XML(microtonalXml, true);
    }

    return zynxml::save(doc, filename);
}

int Microtonal::loadXML(const char *filename)
{
    // (returning -10 leaked the XMLwrapper before)
    QDomDocument doc;
    if(zynxml::load(doc, filename) < 0)
        return -1;

    const QDomElement microtonalXml = zynxml::branch(zynxml::root(doc), "MICROTONAL");
    if(microtonalXml.isNull())
        return -10;
    getfromXML(microtonalXml);

    return 0;
}
