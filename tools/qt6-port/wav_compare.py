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
# wav_compare.py <orig render a> <orig render b> <port render>
# Projects whose two original renders are bit-identical must also be bit-identical in
# the port. The others (random instruments) must have the same length, and an RMS level
# within the spread of the two original renders plus 0.5 dB.
import math, os, struct, sys, array

def data(p):
    b = open(p, 'rb').read(); i = 12; fmt = None
    while i + 8 <= len(b):
        cid, n = b[i:i+4], struct.unpack('<I', b[i+4:i+8])[0]
        if cid == b'data':
            return array.array('f', b[i+8:i+8+n])
        i += 8 + n + (n & 1)
    return array.array('f')

def rms_db(x):
    if not x: return -999.0
    s = sum(v * v for v in x) / len(x)
    return 10 * math.log10(s) if s > 0 else -999.0

A, B, P = sys.argv[1:4]
bad = 0; exact = 0; loose = 0
for f in sorted(os.listdir(A)):
    if not f.endswith('.wav') or not os.path.exists(os.path.join(P, f)): continue
    a, b, p = data(os.path.join(A, f)), data(os.path.join(B, f)), data(os.path.join(P, f))
    name = f[:-4]
    if a == b:
        ok = (a == p); exact += 1
        print(f"{'OK  ' if ok else 'DIFF'} exact  {name}")
    else:
        ra, rb, rp = rms_db(a), rms_db(b), rms_db(p)
        lo, hi = min(ra, rb) - 0.5, max(ra, rb) + 0.5
        ok = len(p) == len(a) and lo <= rp <= hi; loose += 1
        print(f"{'OK  ' if ok else 'DIFF'} level  {name}  len {len(a)}/{len(p)}  rms orig {ra:.2f}/{rb:.2f} port {rp:.2f} dB")
    bad += not ok
print(f"{exact} exact, {loose} level-checked, {bad} differ")
sys.exit(1 if bad else 0)
