#!/bin/bash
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
# zyn_harness_build.sh <src tree> <build dir> <out binary>  (SRC=<test .cpp>, default zynxml_roundtrip.cpp)
# Builds a Zyn test program against an LMMS build directory (its libZynAddSubFxCore.a).
S=$1; B=$2; O=$3
c++ -std=gnu++20 -O2 -DOS_LINUX -I$B/src -I$B -I$S/include -I$S/plugins/ZynAddSubFx -I$S/plugins/ZynAddSubFx/zynaddsubfx/src \
  -isystem /opt/qt612/include/qt6 -isystem /opt/qt612/include/qt6/QtCore -isystem /opt/qt612/include/qt6/QtXml \
  ${SRC:-zynxml_roundtrip.cpp} -o $O $B/plugins/ZynAddSubFx/libZynAddSubFxCore.a \
  -lfftw3f -L/opt/qt612/lib -lQt6Xml -lQt6Core -lz -lpthread -Wl,-rpath,/opt/qt612/lib
