#!/usr/bin/env python3
# Qt port portions Copyright (c) 2026 Forrest Cowcat.
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# Based on LMMS (GNU GPL version 2 or later).
# Third-party libraries used by this port (Qt, ...) remain
# the copyright of their original authors, under their own licenses.
#
# 如果我是dj 你会爱我吗
# If I were a DJ, would you love me?
#
# @forrestcowcat | Spotify: ... | ASOT 1251: ...
# https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
# https://www.youtube.com/watch?v=rkD7QUqlqDw
# "To John Ioannidis, your code fire burns forever in this repository."
#
# Rewrites ZynAddSubFX's add2XML*/getfromXML* functions from the XMLwrapper object (with its hidden
# "current node") to QDomElement variables and zynxml:: free functions (decided by Forrest Cowcat,
# option B). Branches become real variables:
#   xml->beginbranch(N); ... xml->endbranch();   ->  { QDomElement nXml = zynxml::addbranch(cur, N); ... }
#   if(xml->enterbranch(N)) { ... xml->exitbranch(); ... }
#                                                ->  if(const QDomElement nXml = zynxml::branch(cur, N); !nXml.isNull()) { ... }
#   if(xml->enterbranch(N) == 0) S  ... xml->exitbranch();
#                                                ->  { const QDomElement nXml = zynxml::branch(cur, N); if(nXml.isNull()) S ... }
#   xml->enterbranch(N); ... xml->exitbranch();  ->  { const QDomElement nXml = zynxml::branch(cur, N); ... }
#   xml->get...(a)/add...(a)                     ->  zynxml::get...(cur, a)/add...(cur, a)
#   xml->minimal                                 ->  minimal (new bool parameter of the add2XML* functions)
# Lines it does not understand inside such functions are reported and left for hand editing.
# Usage: zyn_xml_to_qdom.py [--write] files...
import re, sys

WRITE = '--write' in sys.argv
files = [a for a in sys.argv[1:] if a != '--write']

HDR = re.compile(r'^(?P<pre>.*?\b(?P<fn>add2XML\w*|getfromXML\w*))\(XMLwrapper \*xml(?P<rest>[^)]*)\)(?P<post>.*)$')
METHODS = r'(addpar|addparreal|addparbool|addparstr|getpar127|getparbool|getparstr|getparreal|getpar|getbranchid)'

def varname(arg):
    m = re.match(r'\s*"([A-Za-z0-9_]+)"', arg)
    if not m:
        return 'branchXml'
    parts = m.group(1).lower().split('_')
    return parts[0] + ''.join(p[:1].upper() + p[1:] for p in parts[1:]) + 'Xml'

def split_args(s):
    """'"A", i) == 0) continue;' -> ('"A", i', ') == 0) continue;') : args of the first call"""
    depth = 0
    for i, c in enumerate(s):
        if c == '(':
            depth += 1
        elif c == ')':
            if depth == 0:
                return s[:i], s[i:]
            depth -= 1
    return None, None

total_warn = 0
for path in files:
    src = open(path, encoding='latin-1').read().split('\n')
    out = []
    warn = []
    infn = None          # 'w' or 'r' while inside a function body
    depth = 0            # brace depth inside the function
    started = False
    stack = []           # entries: dict(var, kind, depth, indent)
    i = 0
    while i < len(src):
        line = src[i]
        m = HDR.match(line)
        if m and infn is None:
            kind = 'w' if m.group('fn').startswith('add2XML') else 'r'
            if kind == 'w':
                line = m.group('pre') + '(QDomElement &xml' + m.group('rest') + ', bool minimal)' + m.group('post')
            else:
                line = m.group('pre') + '(const QDomElement &xml' + m.group('rest') + ')' + m.group('post')
            out.append(line)
            if line.rstrip().endswith(';'):     # declaration only
                i += 1
                continue
            infn, depth, started, stack = kind, 0, False, []
            depth += line.count('{') - line.count('}')
            started = '{' in line
            i += 1
            continue
        if infn is None:
            if 'xml->' in line or 'XMLwrapper' in line:
                warn.append((i + 1, 'outside add2XML/getfromXML: ' + line.strip()))
            out.append(line)
            i += 1
            continue

        cur = stack[-1]['var'] if stack else 'xml'
        reindent = ' ' * (4 * sum(1 for e in stack if e['kind'] == 'block'))
        ind = re.match(r'\s*', line).group(0)
        body = line.strip()
        handled = False

        mb = re.match(r'xml->beginbranch\((.*)\);\s*(//.*)?$', body)
        me = re.match(r'xml->endbranch\(\);\s*$', body)
        mx = re.match(r'xml->exitbranch\(\);\s*$', body)
        mif = re.match(r'if\s*\(\s*xml->enterbranch\((.*)$', body)
        mun = re.match(r'xml->enterbranch\((.*)\);\s*$', body)
        if infn == 'w' and mb:
            v = varname(mb.group(1))
            out.append(reindent + ind + '{')
            out.append(reindent + ind + '    QDomElement ' + v + ' = zynxml::addbranch(' + cur + ', ' + mb.group(1) + ');')
            stack.append(dict(var=v, kind='block', depth=depth, indent=reindent + ind))
            handled = True
        elif infn == 'w' and me:
            if not stack or stack[-1]['kind'] != 'block' or stack[-1]['depth'] != depth:
                warn.append((i + 1, 'endbranch without matching beginbranch at this depth'))
                out.append(line)
            else:
                e = stack.pop()
                out.append(e['indent'] + '}')
            handled = True
        elif infn == 'r' and mif:
            args, rest = split_args(mif.group(1))
            v = varname(args)
            rest = rest[1:]   # drop ')' closing enterbranch
            mz = re.match(r'\s*==\s*0\s*\)(.*)$', rest)
            mo = re.match(r'\s*\)\s*\{\s*$', rest)
            if mo:
                out.append(reindent + ind + 'if(const QDomElement ' + v + ' = zynxml::branch(' + cur + ', ' + args + '); !' + v + '.isNull()) {')
                stack.append(dict(var=v, kind='if', depth=depth + 1, indent=reindent + ind))
                depth += 1
            elif mz:
                out.append(reindent + ind + '{')
                out.append(reindent + ind + '    const QDomElement ' + v + ' = zynxml::branch(' + cur + ', ' + args + ');')
                out.append(reindent + ind + '    if(' + v + '.isNull())' + mz.group(1))
                stack.append(dict(var=v, kind='block', depth=depth, indent=reindent + ind))
                depth += mz.group(1).count('{') - mz.group(1).count('}')
            else:
                warn.append((i + 1, 'enterbranch form not understood: ' + body))
                out.append(line)
            handled = True
        elif infn == 'r' and mun:
            v = varname(mun.group(1))
            out.append(reindent + ind + '{')
            out.append(reindent + ind + '    const QDomElement ' + v + ' = zynxml::branch(' + cur + ', ' + mun.group(1) + ');')
            stack.append(dict(var=v, kind='block', depth=depth, indent=reindent + ind))
            handled = True
        elif infn == 'r' and mx:
            if not stack or stack[-1]['depth'] != depth:
                warn.append((i + 1, 'exitbranch without matching enterbranch at this depth'))
                out.append(line)
            else:
                e = stack.pop()
                if e['kind'] == 'block':
                    out.append(e['indent'] + '}')
                # kind 'if': the variable ends with the if; the line just goes
            handled = True

        if not handled:
            l2 = line
            l2 = re.sub(r'\bxml->' + METHODS + r'\(', lambda mm: 'zynxml::' + mm.group(1) + '(' + cur + ', ', l2)
            l2 = re.sub(r'\bxml->minimal\b', 'minimal', l2)
            # child calls that took the wrapper
            def callrep(mm):
                name, extra = mm.group(1), mm.group(2) or ''
                if infn == 'w' and name.startswith('add2XML'):
                    return name + '(' + cur + extra + ', minimal)'
                return name + '(' + cur + extra + ')'
            l2 = re.sub(r'\b(\w+)\(xml((?:,[^()]*)?)\)', callrep, l2)
            if 'xml->' in l2 or 'XMLwrapper' in l2:
                warn.append((i + 1, 'not converted: ' + line.strip()))
            if reindent and l2.strip():
                l2 = reindent + l2
            out.append(l2)
            depth += line.count('{') - line.count('}')
            if depth == 0 and started:
                if stack:
                    warn.append((i + 1, 'function ends with open branches: ' + ', '.join(e['var'] for e in stack)))
                infn = None
            if '{' in line:
                started = True
        i += 1
    if warn:
        print('==', path)
        for n, w in warn:
            print('  %d: %s' % (n, w))
        total_warn += len(warn)
    if WRITE:
        open(path, 'w', encoding='latin-1').write('\n'.join(out))
print('warnings:', total_warn)
