#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -r -- "$tmp"' EXIT
python3 Tools/check_shelf34.py
dest=Captures/Shelf34
cp Saved/Shelf34/f00004.jpg "$dest/cover.jpg"
cp Saved/Shelf34/f00216.jpg "$dest/Strata.jpg"
cp Saved/Shelf34/f00375.jpg "$dest/Before.jpg"
cp Saved/Shelf34/f00744.jpg "$dest/After.jpg"
cp Saved/Shelf34/f00549.jpg "$dest/Steps.jpg"
cp Saved/Shelf34/f00666.jpg "$dest/Contact.jpg"
python3 Tools/fieldbook32.py "$tmp/DeepDesert34.pdf" 6
cp "$tmp/DeepDesert34.pdf" Captures/
mkdir -p "$dest/player"
python3 Tools/check_player32.py "$dest/player" 34
