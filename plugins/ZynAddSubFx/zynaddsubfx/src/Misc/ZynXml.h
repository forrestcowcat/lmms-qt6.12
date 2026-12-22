/*
 * Qt port portions Copyright (c) 2026 Forrest Cowcat.
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Based on ZynAddSubFX as included in LMMS (GNU GPL version 2 or later).
 * Third-party libraries used by this port (Qt, zlib, ...) remain
 * the copyright of their original authors, under their own licenses.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
/*
 * ZynXml.h - ZynAddSubFX's XML file format, read and written with QDomDocument / QDomElement directly.
 *
 * Replaces the XMLwrapper class (LMMS's QtXmlWrapper, which stood in for ZynAddSubFX's mxml-based
 * XMLwrapper through "#define QtXmlWrapper XMLwrapper" and kept a hidden "current node"). Decided by
 * Forrest Cowcat (option B): no class and no hidden state -- every branch is a QDomElement variable in
 * the code that writes or reads it, and these free functions only do one QDom step each.
 *
 * Derived from QtXmlWrapper.cpp, Copyright (c) 2009 Tobias Doerffel, and XMLwrapper.cpp,
 * Copyright (C) 2003-2005 Nasca Octavian Paul, Copyright (C) 2009 Mark McCurry.
 *
 * This program is free software; you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
 * even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 */

#ifndef ZYN_XML_H
#define ZYN_XML_H

#include <string>

// Forward declarations only: ZynAddSubFX's FLTK user interface includes these headers after X11's,
// whose macros (None, Bool, ...) break Qt's headers. The .cpp files that build or read XML include
// <QDomDocument> themselves.
class QDomDocument;
class QDomElement;

namespace zynxml
{

// ---- documents -------------------------------------------------------------------------------

//! A new ZynAddSubFX document: root <ZynAddSubFX-data> with the version attributes, an empty
//! <INFORMATION> and <BASE_PARAMETERS> (what XMLwrapper's constructor wrote).
QDomDocument newDocument();

//! The <ZynAddSubFX-data> element (null if the document has none).
QDomElement root(const QDomDocument &doc);

//! Saves the document, gzip-compressed if config.cfg.GzipCompression is not 0. 0 = ok, -1 = failed.
int save(const QDomDocument &doc, const std::string &filename);

//! The document as text (UTF-8), as saved uncompressed.
std::string toString(const QDomDocument &doc);

//! Loads a file, plain or gzip-compressed. 0 = ok, -1 = unreadable, -2 = not XML, -3 = not Zyn data.
int load(QDomDocument &doc, const std::string &filename);

//! Parses text made by toString(). false if it holds no <ZynAddSubFX-data>.
bool fromString(QDomDocument &doc, const char *data);

//! Notes in <INFORMATION> whether PADsynth is used / reads that note.
void setPadSynth(QDomDocument &doc, bool enabled);
bool hasPadSynth(const QDomDocument &doc);

// ---- writing ---------------------------------------------------------------------------------

//! Appends <name> (with id="id") to parent and returns it.
QDomElement addbranch(QDomElement &parent, const std::string &name);
QDomElement addbranch(QDomElement &parent, const std::string &name, int id);

void addpar(QDomElement &node, const std::string &name, int val);        //!< <par name= value=>
void addparreal(QDomElement &node, const std::string &name, float val);  //!< <par_real name= value=>
void addparbool(QDomElement &node, const std::string &name, int val);    //!< <par_bool value="yes|no">
void addparstr(QDomElement &node, const std::string &name, const std::string &val); //!< <string name=>text

// ---- reading (a null node reads as "not there": every getter returns its default) ------------

//! The first child <name> (with id="id") of node, or a null element.
QDomElement branch(const QDomElement &node, const std::string &name);
QDomElement branch(const QDomElement &node, const std::string &name, int id);

//! node's id attribute, limited to [min, max] (unless both are 0); min if it has none.
int getbranchid(const QDomElement &node, int min, int max);

int getpar(const QDomElement &node, const std::string &name, int defaultpar, int min, int max);
int getpar127(const QDomElement &node, const std::string &name, int defaultpar);
int getparbool(const QDomElement &node, const std::string &name, int defaultpar);
void getparstr(const QDomElement &node, const std::string &name, char *par, int maxstrlen);
std::string getparstr(const QDomElement &node, const std::string &name, const std::string &defaultpar);
float getparreal(const QDomElement &node, const char *name, float defaultpar);
float getparreal(const QDomElement &node, const char *name, float defaultpar, float min, float max);

} // namespace zynxml

#endif
