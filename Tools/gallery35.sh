#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -r -- "$tmp"' EXIT
python3 Tools/check_spall35.py
dest=Captures/Spall35
cp Saved/Spall35/f00373.jpg "$dest/cover.jpg"
cp Saved/Spall35/f00167.jpg "$dest/Strata.jpg"
cp Saved/Spall35/f00048.jpg "$dest/Before.jpg"
cp Saved/Spall35/f00948.jpg "$dest/After.jpg"
cp Saved/Spall35/f00500.jpg "$dest/Impact.jpg"
cp Saved/Spall35/f00710.jpg "$dest/Scree.jpg"
cp Saved/Spall35/f01046.jpg "$dest/Wind.jpg"
python3 Tools/fieldbook32.py "$tmp/DeepDesert35.pdf" 7
cp "$tmp/DeepDesert35.pdf" Captures/
mkdir -p "$dest/player"
python3 Tools/check_player32.py "$dest/player" 35
