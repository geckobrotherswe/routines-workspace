#!/bin/sh
# usage: build.sh [output dir]
set -e
cd "$(dirname "$0")/src"; O=${1:-../build}; mkdir -p "$O"
LOC=$(cat *.cpp *.h ../*.sh | wc -l)
CXX="${CXX:-clang++} -O3 -march=native -ffast-math -fno-finite-math-only -std=c++17 -w -DLOC=$LOC"
for f in *.cpp; do
  if [ ! -f "$O/$f.o" ] || [ "$f" -nt "$O/$f.o" ] || [ -n "$(find . -name '*.h' -newer "$O/$f.o")" ]; then $CXX -c "$f" -o "$O/$f.o" & fi
done; wait
E="$O/engine.cpp.o $O/font.cpp.o"
for s in prompt lines terrain light gravity infinity life title; do [ -f "$O/$s.cpp.o" ] && E="$E $O/$s.cpp.o"; done
[ -f "$O/test.cpp.o" ] && $CXX $O/test.cpp.o $E -o $O/test -lpthread
[ -f "$O/trailer.cpp.o" ] && $CXX $O/trailer.cpp.o $E -o $O/trailer -lpthread
[ -f "$O/score.cpp.o" ] && $CXX $O/score.cpp.o -o $O/score -lpthread
exit 0
