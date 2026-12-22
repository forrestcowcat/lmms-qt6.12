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
# After zyn_xml_to_qdom.py: removes the extra { } pair it put around a branch when that pair is the
# whole body of the enclosing block anyway ("for(...) {" / "{" ... "}" / "}"), and dedents its lines.
# Usage: zyn_tidy_braces.py files...
import re, sys

def match_close(lines, i):
    depth = 0
    for j in range(i, len(lines)):
        code = re.sub(r'//.*', '', lines[j])
        code = re.sub(r'"(\\.|[^"\\])*"', '""', code)
        depth += code.count('{') - code.count('}')
        if depth == 0:
            return j
    return None

for path in sys.argv[1:]:
    lines = open(path, encoding='latin-1').read().split('\n')
    changed = 0
    i = 0
    while i < len(lines):
        if lines[i].strip() == '{' and i > 0:
            k = i - 1
            while k >= 0 and not lines[k].strip():
                k -= 1
            prev = lines[k].rstrip()
            ind_prev = len(lines[k]) - len(lines[k].lstrip())
            ind_open = len(lines[i]) - len(lines[i].lstrip())
            if prev.endswith('{') and not prev.lstrip().startswith('//') and ind_open == ind_prev + 4:
                j = match_close(lines, i)
                if j is not None:
                    n = j + 1
                    while n < len(lines) and not lines[n].strip():
                        n += 1
                    if n < len(lines) and lines[n].strip().startswith('}') and \
                       len(lines[n]) - len(lines[n].lstrip()) == ind_prev:
                        body = [l[4:] if l.startswith(' ' * (ind_open + 4)) else l for l in lines[i + 1:j]]
                        lines = lines[:i] + body + lines[j + 1:]
                        changed += 1
                        continue
        i += 1
    if changed:
        open(path, 'w', encoding='latin-1').write('\n'.join(lines))
        print(path, changed)
