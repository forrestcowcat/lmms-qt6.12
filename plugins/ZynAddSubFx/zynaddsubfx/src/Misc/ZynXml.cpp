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
 * ZynXml.cpp - see ZynXml.h.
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

#include "ZynXml.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include <QDebug>
#include <QDomDocument>
#include <zlib.h>

#include "../globals.h"
#include "Config.h"
#include "LocaleHelper.h"
#include "Util.h"

namespace zynxml
{

namespace
{

// UTF-8 file name -> std::filesystem::path, the same on every platform (replaces fopenUtf8 /
// fileToDescriptor from IoHelper.h)
std::filesystem::path utf8Path(const std::string &name)
{
	return std::filesystem::path(std::u8string(name.begin(), name.end()));
}

// The first child <tag> of node whose attribute attrName is attrVal.
// Only direct children, as ZynAddSubFX's own XMLwrapper searched (mxml, MXML_DESCEND_FIRST); LMMS's
// QtXmlWrapper searched the whole subtree. On all 954 bundled presets and the 147 Zyn instances in
// the demo projects both give the same result (tools/qt6-port/zynxml_roundtrip.cpp).
QDomElement findChild(const QDomElement &node, const QString &tag, const QString &attrName,
	const QString &attrVal)
{
	for (QDomElement e = node.firstChildElement(tag); !e.isNull(); e = e.nextSiblingElement(tag))
	{
		if (e.hasAttribute(attrName) && e.attribute(attrName) == attrVal) { return e; }
	}
	return QDomElement();
}

QDomElement information(const QDomDocument &doc)
{
	return doc.elementsByTagName("INFORMATION").at(0).toElement();
}

// gzip (RFC 1952) in memory; level 1..9
bool gzipCompress(const std::string &in, int level, std::string &out)
{
	z_stream zs{};
	if (deflateInit2(&zs, level, Z_DEFLATED, 15 + 16, 8, Z_DEFAULT_STRATEGY) != Z_OK) { return false; }
	out.resize(deflateBound(&zs, static_cast<uLong>(in.size())) + 32);
	zs.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(in.data()));
	zs.avail_in = static_cast<uInt>(in.size());
	zs.next_out = reinterpret_cast<Bytef *>(out.data());
	zs.avail_out = static_cast<uInt>(out.size());
	const int r = deflate(&zs, Z_FINISH);
	out.resize(zs.total_out);
	deflateEnd(&zs);
	return r == Z_STREAM_END;
}

// gzip or zlib data (auto-detected) -> text; every member of a multi-member gzip file
bool gzipDecompress(const std::string &in, std::string &out)
{
	z_stream zs{};
	if (inflateInit2(&zs, 15 + 32) != Z_OK) { return false; }
	zs.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(in.data()));
	zs.avail_in = static_cast<uInt>(in.size());
	char buf[16384];
	int r = Z_OK;
	while (true)
	{
		zs.next_out = reinterpret_cast<Bytef *>(buf);
		zs.avail_out = sizeof(buf);
		r = inflate(&zs, Z_NO_FLUSH);
		out.append(buf, sizeof(buf) - zs.avail_out);
		if (r == Z_STREAM_END)
		{
			if (zs.avail_in == 0) { break; }
			inflateReset(&zs); // next gzip member
			continue;
		}
		if (r != Z_OK) { break; }
	}
	inflateEnd(&zs);
	return r == Z_STREAM_END;
}

} // namespace


// ---- documents -------------------------------------------------------------------------------

QDomDocument newDocument()
{
	QDomDocument doc("ZynAddSubFX-data");
	QDomElement rootElement = doc.createElement("ZynAddSubFX-data");
	rootElement.setAttribute("version-major", QString::number(2));
	rootElement.setAttribute("version-minor", QString::number(4));
	rootElement.setAttribute("version-revision", QString::number(1));
	rootElement.setAttribute("ZynAddSubFX-author", "Nasca Octavian Paul");
	doc.appendChild(rootElement);

	// the empty branch that will contain the information parameters
	addbranch(rootElement, "INFORMATION");

	// ZynAddSubFX's specifications
	QDomElement base = addbranch(rootElement, "BASE_PARAMETERS");
	addpar(base, "max_midi_parts", NUM_MIDI_PARTS);
	addpar(base, "max_kit_items_per_instrument", NUM_KIT_ITEMS);
	addpar(base, "max_system_effects", NUM_SYS_EFX);
	addpar(base, "max_insertion_effects", NUM_INS_EFX);
	addpar(base, "max_instrument_effects", NUM_PART_EFX);
	addpar(base, "max_addsynth_voices", NUM_VOICES);
	return doc;
}

QDomElement root(const QDomDocument &doc)
{
	return doc.elementsByTagName("ZynAddSubFX-data").at(0).toElement();
}

std::string toString(const QDomDocument &doc)
{
	return doc.toString(1).toStdString();
}

int save(const QDomDocument &doc, const std::string &filename)
{
	const std::string xmldata = toString(doc);
	int compression = config.cfg.GzipCompression;
	if (compression == 0)
	{
		// text mode, as the fopen(..., "w") before (CR LF line ends on Windows)
		std::ofstream file(utf8Path(filename));
		if (!file) { return -1; }
		file << xmldata;
		return file.good() ? 0 : -1;
	}
	if (compression > 9) { compression = 9; }
	if (compression < 1) { compression = 1; }
	// Binary. Before, gzdopen() wrote through a file opened in text mode, which on Windows turned
	// every 0x0A byte of the compressed stream into 0x0D 0x0A (a broken file) -- bug fixed.
	std::string gz;
	if (!gzipCompress(xmldata, compression, gz)) { return -1; }
	std::ofstream file(utf8Path(filename), std::ios::binary);
	if (!file) { return -1; }
	file.write(gz.data(), static_cast<std::streamsize>(gz.size()));
	return file.good() ? 0 : -1;
}

int load(QDomDocument &doc, const std::string &filename)
{
	std::ifstream file(utf8Path(filename), std::ios::binary);
	if (!file)
	{
		qDebug() << "zynxml::load(): empty data";
		return -1; // the file could not be loaded
	}
	std::string raw((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	std::string text;
	if (raw.size() >= 2 && static_cast<unsigned char>(raw[0]) == 0x1f && static_cast<unsigned char>(raw[1]) == 0x8b)
	{
		if (!gzipDecompress(raw, text))
		{
			qDebug() << "zynxml::load(): empty data";
			return -1; // could not be uncompressed
		}
	}
	else
	{
		text = std::move(raw);
	}
	// up to the first NUL, as the C-string handling before
	text.resize(std::strlen(text.c_str()));

	QByteArray b(text.data(), static_cast<qsizetype>(text.size()));
	while (!b.isEmpty() && b[0] != '<')
	{
		// remove first blank line
		b.remove(0, 1);
	}
	// Presets written by some ZynAddSubFX versions declare <?xml version="1.0f" ...?>, which QtXml
	// rejects, so 184 of the bundled presets never loaded (bug fixed). The declaration carries nothing
	// Zyn needs (the data is UTF-8, the default), so it is dropped before parsing.
	if (b.startsWith("<?xml"))
	{
		const qsizetype end = b.indexOf("?>");
		if (end >= 0) { b.remove(0, end + 2); }
	}
	if (!doc.setContent(b, QDomDocument::ParseOption::Default))
	{
		qDebug() << "zynxml::load(): could not set document content";
		return -2;
	}
	if (root(doc).isNull())
	{
		qDebug() << "zynxml::load(): missing root node";
		return -3; // the XML doesn't embed ZynAddSubFX data
	}
	return 0;
}

bool fromString(QDomDocument &doc, const char *data)
{
	doc.setContent(QString::fromUtf8(data), QDomDocument::ParseOption::Default);
	return !root(doc).isNull();
}

void setPadSynth(QDomDocument &doc, bool enabled)
{
	/**@bug this might create multiple nodes when only one is needed*/
	QDomElement info = information(doc);
	addparbool(info, "PADsynth_used", enabled);
}

bool hasPadSynth(const QDomDocument &doc)
{
	return getparbool(information(doc), "PADsynth_used", 0) != 0;
}


// ---- writing ---------------------------------------------------------------------------------

QDomElement addbranch(QDomElement &parent, const std::string &name)
{
	QDomElement element = parent.ownerDocument().createElement(QString::fromStdString(name));
	parent.appendChild(element);
	return element;
}

QDomElement addbranch(QDomElement &parent, const std::string &name, int id)
{
	QDomElement element = addbranch(parent, name);
	element.setAttribute("id", QString::number(id));
	return element;
}

namespace
{
void addValue(QDomElement &node, const char *tag, const std::string &name, const QString &value)
{
	QDomElement element = addbranch(node, tag);
	element.setAttribute("name", QString::fromStdString(name));
	element.setAttribute("value", value);
}
} // namespace

void addpar(QDomElement &node, const std::string &name, int val)
{
	addValue(node, "par", name, QString::number(val));
}

void addparreal(QDomElement &node, const std::string &name, float val)
{
	addValue(node, "par_real", name, QString::number(val, 'f'));
}

void addparbool(QDomElement &node, const std::string &name, int val)
{
	addValue(node, "par_bool", name, val != 0 ? QStringLiteral("yes") : QStringLiteral("no"));
}

void addparstr(QDomElement &node, const std::string &name, const std::string &val)
{
	QDomElement element = addbranch(node, "string");
	element.setAttribute("name", QString::fromStdString(name));
	element.appendChild(node.ownerDocument().createTextNode(QString::fromStdString(val)));
}


// ---- reading ---------------------------------------------------------------------------------

QDomElement branch(const QDomElement &node, const std::string &name)
{
	return node.firstChildElement(QString::fromStdString(name));
}

QDomElement branch(const QDomElement &node, const std::string &name, int id)
{
	return findChild(node, QString::fromStdString(name), "id", QString::number(id));
}

int getbranchid(const QDomElement &node, int min, int max)
{
	if (!node.isElement() || !node.hasAttribute("id")) { return min; }
	int id = node.attribute("id").toInt();
	if ((min == 0) && (max == 0)) { return id; }
	if (id < min) { id = min; }
	else if (id > max) { id = max; }
	return id;
}

int getpar(const QDomElement &node, const std::string &name, int defaultpar, int min, int max)
{
	const QDomElement tmp = findChild(node, "par", "name", QString::fromStdString(name));
	if (tmp.isNull() || !tmp.hasAttribute("value")) { return defaultpar; }
	int val = tmp.attribute("value").toInt();
	if (val < min) { val = min; }
	else if (val > max) { val = max; }
	return val;
}

int getpar127(const QDomElement &node, const std::string &name, int defaultpar)
{
	return getpar(node, name, defaultpar, 0, 127);
}

int getparbool(const QDomElement &node, const std::string &name, int defaultpar)
{
	const QDomElement tmp = findChild(node, "par_bool", "name", QString::fromStdString(name));
	if (tmp.isNull() || !tmp.hasAttribute("value")) { return defaultpar; }
	const QString val = tmp.attribute("value").toLower();
	// (an empty value read val[0] of an empty string before)
	return (!val.isEmpty() && val[0] == 'y') ? 1 : 0;
}

void getparstr(const QDomElement &node, const std::string &name, char *par, int maxstrlen)
{
	ZERO(par, maxstrlen);
	QDomNode tmp = findChild(node, "string", "name", QString::fromStdString(name));
	if (tmp.isNull() || !tmp.hasChildNodes()) { return; }
	tmp = tmp.firstChild();
	if (tmp.nodeType() == QDomNode::ElementNode)
	{
		snprintf(par, maxstrlen, "%s", tmp.toElement().tagName().toUtf8().constData());
		return;
	}
	if (tmp.nodeType() == QDomNode::TextNode)
	{
		snprintf(par, maxstrlen, "%s", tmp.toText().data().toUtf8().constData());
		return;
	}
}

std::string getparstr(const QDomElement &node, const std::string &name, const std::string &defaultpar)
{
	QDomNode tmp = findChild(node, "string", "name", QString::fromStdString(name));
	if (tmp.isNull() || !tmp.hasChildNodes()) { return defaultpar; }
	tmp = tmp.firstChild();
	if (tmp.nodeType() == QDomNode::ElementNode && !tmp.toElement().tagName().isEmpty())
	{
		return tmp.toElement().tagName().toStdString();
	}
	if (tmp.nodeType() == QDomNode::TextNode && !tmp.toText().data().isEmpty())
	{
		return tmp.toText().data().toStdString();
	}
	return defaultpar;
}

float getparreal(const QDomElement &node, const char *name, float defaultpar)
{
	const QDomElement tmp = findChild(node, "par_real", "name", QString::fromUtf8(name));
	if (tmp.isNull() || !tmp.hasAttribute("value")) { return defaultpar; }
	return lmms::LocaleHelper::toFloat(tmp.attribute("value"));
}

float getparreal(const QDomElement &node, const char *name, float defaultpar, float min, float max)
{
	float result = getparreal(node, name, defaultpar);
	if (result < min) { result = min; }
	else if (result > max) { result = max; }
	return result;
}

} // namespace zynxml
