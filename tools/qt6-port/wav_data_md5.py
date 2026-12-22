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
# wav_data_md5.py <dir>: md5 of the 'data' chunk of every .wav (ignores header chunks such as timestamps)
import hashlib, os, struct, sys
d = sys.argv[1]
for f in sorted(os.listdir(d)):
    if not f.endswith('.wav'): continue
    b = open(os.path.join(d, f), 'rb').read(); i = 12; h = 'NODATA'
    while i + 8 <= len(b):
        cid, n = b[i:i+4], struct.unpack('<I', b[i+4:i+8])[0]
        if cid == b'data': h = hashlib.md5(b[i+8:i+8+n]).hexdigest(); break
        i += 8 + n + (n & 1)
    print(h, f[:-4])
