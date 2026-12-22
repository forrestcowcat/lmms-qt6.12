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
# Rewrites calls to LMMS's DeprecationHelper.h adapters into the plain Qt 6 calls
# they wrap (requested by Forrest Cowcat: no compatibility layers).
#   position(e)        -> e->position().toPoint()
#   positionF(e)       -> e->position()
#   globalPosition(e)  -> e->globalPosition().toPoint()
#   keySequence(a,..)  -> QKeySequence(mods | key)   (Qt 6 QKeyCombination)
# typeId / setContent are few and are edited by hand.
# Usage: lmms_drop_deprecationhelper.py <source root>   (prints every change)
import os, re, sys

ROOT = sys.argv[1]
SKIP = ("src/3rdparty", "plugins/CarlaBase/carla", "plugins/ZynAddSubFx/zynaddsubfx")
NAMES = ("globalPosition", "positionF", "position", "keySequence")
CALL = re.compile(r"(?<![\w.>:])(?:lmms::)?(globalPosition|positionF|position|keySequence)\s*\(")

def split_args(s, start):
    """s[start] is just after '('; return (args, index after ')')."""
    depth, cur, args, i = 0, "", [], start
    while i < len(s):
        c = s[i]
        if c in "([{":
            depth += 1
        elif c in ")]}":
            if depth == 0:
                args.append(cur.strip())
                return args, i + 1
            depth -= 1
        elif c == "," and depth == 0:
            args.append(cur.strip()); cur = ""; i += 1; continue
        cur += c
        i += 1
    raise ValueError("unbalanced")

def obj(arg):
    """pointer expression -> 'x->' ; '&x' -> 'x.'"""
    if arg.startswith("&") and re.fullmatch(r"&[\w.]+", arg):
        return arg[1:] + "."
    if re.fullmatch(r"[A-Za-z_][\w.\->\[\]]*", arg):
        return arg + "->"
    return None

def rewrite(name, args):
    if name in ("position", "positionF", "globalPosition"):
        if len(args) != 1:
            return None
        o = obj(args[0])
        if o is None:
            return None
        if name == "position":
            return o + "position().toPoint()"
        if name == "positionF":
            return o + "position()"
        return o + "globalPosition().toPoint()"
    keys = [a for a in args if a.startswith("Qt::Key_")]
    mods = [a for a in args if a not in keys]
    if len(keys) != 1:
        return None
    return "QKeySequence(" + " | ".join(mods + keys) + ")"

changed_files = 0
for dp, dn, fn in os.walk(ROOT):
    rel = os.path.relpath(dp, ROOT)
    if rel.startswith(SKIP) or "/.git" in dp or rel.startswith(".git"):
        continue
    for f in fn:
        if not f.endswith((".cpp", ".h")) or f == "DeprecationHelper.h":
            continue
        p = os.path.join(dp, f)
        s = open(p, encoding="utf-8", errors="surrogateescape").read()
        if "DeprecationHelper.h" not in s:
            continue
        out, pos, n = [], 0, 0
        for m in CALL.finditer(s):
            if m.start() < pos:
                continue
            # skip declarations / member functions named position() etc.
            line_start = s.rfind("\n", 0, m.start()) + 1
            prefix = s[line_start:m.start()]
            args, end = split_args(s, m.end())
            if m.group(1) in ("position", "positionF", "globalPosition") and (args == [""] or re.search(r"\b(void|QPoint|QPointF|auto|inline)\s*$", prefix)):
                continue
            new = rewrite(m.group(1), args)
            if new is None:
                print(f"SKIP {os.path.relpath(p, ROOT)}:{s.count(chr(10), 0, m.start())+1}: {s[m.start():end]}")
                continue
            out.append(s[pos:m.start()]); out.append(new); pos = end; n += 1
            print(f"{os.path.relpath(p, ROOT)}:{s.count(chr(10), 0, m.start())+1}: {s[m.start():end]}  ->  {new}")
        if n:
            out.append(s[pos:])
            s = "".join(out)
            open(p, "w", encoding="utf-8", errors="surrogateescape").write(s)
            changed_files += 1
print("files changed:", changed_files)
