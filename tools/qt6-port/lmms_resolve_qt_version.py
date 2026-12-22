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
# Resolves every "#if ... QT_VERSION ..." block in LMMS's own sources as if
# QT_VERSION were 6.12.0, keeping only the branch Qt 6.12 compiles and deleting
# the directives (requested by Forrest Cowcat: Qt 6.12 only, no Qt 5 branches).
# defined(X) is left unknown; a block is only resolved when the QT_VERSION part
# alone decides it (e.g. "defined(LMMS_BUILD_LINUX) && QT_VERSION < 6" is false).
# Usage: lmms_resolve_qt_version.py <source root> <file>...   (prints every block)
import re, sys

QT = (6 << 16) | (12 << 8) | 0

def check(m):
    a, b, c = (int(x, 0) for x in m.groups())
    return str((a << 16) | (b << 8) | c)

def evaluate(cond):
    c = re.sub(r"QT_VERSION_CHECK\s*\(\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*\)", check, cond)
    c = c.replace("QT_VERSION", str(QT))
    results = set()
    for unknown in (True, False):          # must give the same answer both ways
        d = re.sub(r"defined\s*\(\s*\w+\s*\)", str(unknown), c)
        d = d.replace("&&", " and ").replace("||", " or ").replace("!", " not ")
        results.add(bool(eval(d, {})))
    if len(results) != 1:
        raise ValueError("undecided: " + cond)
    return results.pop()

root = sys.argv[1]
for rel in sys.argv[2:]:
    path = f"{root}/{rel}"
    lines = open(path, encoding="utf-8").read().split("\n")
    out, i, n = [], 0, 0
    while i < len(lines):
        m = re.match(r"\s*#\s*if\s+(.*QT_VERSION.*)$", lines[i])
        if not m:
            out.append(lines[i]); i += 1; continue
        cond = m.group(1).split("//")[0].strip()
        keep = evaluate(cond)
        start, depth, branch, kept = i, 0, True, []
        i += 1
        while True:
            s = lines[i].strip()
            if re.match(r"#\s*if", s):
                depth += 1
            elif re.match(r"#\s*endif", s) and depth == 0:
                break
            elif re.match(r"#\s*endif", s):
                depth -= 1
            elif re.match(r"#\s*else", s) and depth == 0:
                branch = False; i += 1; continue
            elif re.match(r"#\s*elif", s) and depth == 0:
                raise ValueError(f"{rel}:{i+1}: #elif not handled")
            if branch == keep:
                kept.append(lines[i])
            i += 1
        print(f"{rel}:{start+1}: #if {cond}  ->  {'kept #if part' if keep else 'kept #else part'} ({len(kept)} lines)")
        out.extend(kept); i += 1; n += 1
    open(path, "w", encoding="utf-8").write("\n".join(out))
