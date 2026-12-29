#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
python3 Tools/check_window33.py
dest=Captures/Window33
cp Saved/Window33/f00018.jpg "$dest/cover.jpg"
cp Saved/Window33/f00186.jpg "$dest/Steps.jpg"
cp Saved/Window33/f00497.jpg "$dest/Calm.jpg"
cp Saved/Window33/f00702.jpg "$dest/Wind.jpg"
cp Saved/Window33/f00897.jpg "$dest/Overhead.jpg"
python3 Tools/fieldbook32.py "$tmp/DeepDesert33.pdf" 5
cp "$tmp/DeepDesert33.pdf" Captures/
mkdir -p "$dest/player"
python3 Tools/check_player32.py "$dest/player" 33
