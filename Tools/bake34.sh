#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -- "$tmp/ground" "$tmp/sample";rmdir "$tmp"' EXIT
g++ -std=c++20 -O3 Tools/base34.cpp -o "$tmp/sample"
"$tmp/sample" > "$tmp/ground"
python3 Tools/shelf34.py "$tmp/ground"
python3 Tools/verify_rocks34.py "$tmp/ground"
