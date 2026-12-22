#!/bin/bash
# Qt port 1.3.0.05, requested by Forrest Cowcat: test tool. Compares the machine code of every object file of two
# builds (objdump without addresses); run from the folder that holds objs04/ (the old objects) and build-try/.
# compare the code of each object before / after: disassembly without addresses of the .text sections
dis() { objdump -d -r --no-show-raw-insn -M intel "$1" 2>/dev/null | sed -E 's/^ *[0-9a-f]+:\s*//; s/<[^>]*\+0x[0-9a-f]+>//g; s/[0-9a-f]+ <([^>]*)>/<\1>/g' | grep -v "file format"; }
same=0; diff=0; missing=0
: > w05/objdiff.txt
for o in $(find objs04 -name "*.o" | sed 's|^objs04/||'); do
  n=build-try/$o
  [ -f "$n" ] || { missing=$((missing+1)); continue; }
  if cmp -s objs04/$o $n; then same=$((same+1)); continue; fi
  if diff <(dis objs04/$o) <(dis $n) >/dev/null; then same=$((same+1)); else diff=$((diff+1)); echo "$o" >> w05/objdiff.txt; fi
done
echo "same $same  different $diff  missing $missing"
