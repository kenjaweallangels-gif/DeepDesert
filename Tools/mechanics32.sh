#!/bin/bash
# Isolated regressions, no UE process, graphical desktop or existing save needed.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
for system in barchan edge29 shoebed oleo cistern fault receiver dispatch momentum32; do
    echo "---- $system"
    "${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -UNDEBUG "Tools/${system}_bench.cpp" -o "$work/$system"
    "$work/$system"
done
printf '9 / 9 mechanics tests passed\n'
