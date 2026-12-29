#!/bin/bash
set -euo pipefail
ulimit -c 0
cd "$(dirname "$0")/../.."
d=Saved/Shift37/Physics
mkdir -p "$d"
failed=0
for t in Tools/*_bench.cpp;do
 n=$(basename "$t" .cpp)
 if (g++ -std=c++20 -O3 "$t" -o "$d/$n" && timeout 240 "$d/$n") >"$d/$n.log" 2>&1;then
  echo "PASS $n"
 else
  echo "FAIL $n"; tail -3 "$d/$n.log" | cut -c1-160;failed=1
 fi
done
exit "$failed"
