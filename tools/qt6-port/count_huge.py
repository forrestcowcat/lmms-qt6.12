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
# count_huge.py <wav files>: prints, per WAV, how many samples are above 1e6 in magnitude
# (a blown-up filter); 0 means clean. Used for the MALLOC_PERTURB_ render check.
import struct,array,math,sys
def data(p):
    b=open(p,'rb').read(); i=12
    while i+8<=len(b):
        cid,n=b[i:i+4],struct.unpack('<I',b[i+4:i+8])[0]
        if cid==b'data': return array.array('f',b[i+8:i+8+n])
        i+=8+n+(n&1)
for p in sys.argv[1:]:
    x=data(p); print(p.split('/')[-1], 'huge samples:', sum(1 for v in x if not math.isfinite(v) or abs(v)>100))
