#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -r -- "$tmp"' EXIT
python3 Tools/check_drift36.py
dest=Captures/Drift36
cp Saved/Drift36/f00364.jpg "$dest/cover.jpg"
cp Saved/Drift36/f00077.jpg "$dest/Ripples.jpg"
cp Saved/Drift36/f00264.jpg "$dest/Before.jpg"
cp Saved/Drift36/f00984.jpg "$dest/After.jpg"
cp Saved/Drift36/f00141.jpg "$dest/Boot.jpg"
cp Saved/Drift36/f00512.jpg "$dest/Lee.jpg"
cp Saved/Drift36/f01110.jpg "$dest/Wind.jpg"
python3 Tools/fieldbook32.py "$tmp/DeepDesert36.pdf" 8
cp "$tmp/DeepDesert36.pdf" Captures/
mkdir -p "$dest/player"
python3 Tools/check_player32.py "$dest/player" 36
