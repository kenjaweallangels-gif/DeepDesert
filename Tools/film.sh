#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export PASS=Flight08
export OUTPUT=Captures/Flight08
mkdir -p "Saved/$PASS" "$OUTPUT"
start=$(date +%s)
WIDTH=1920 HEIGHT=1080 ./run.sh -ForceRes -RenderOffscreen -NoSound -DesertFilm -ControlLog -QuickCapture -stdout -FullStdOutLogOutput >film.log 2>&1
python3 - "$start" <<'PY'
import sys
from pathlib import Path
d=Path('Saved/Flight08')
for f in [d/f'f{i:05}.jpg' for i in range(1260)]+[d/'motor.pcm']:
 if f.stat().st_mtime < int(sys.argv[1]) or not f.stat().st_size:sys.exit(f'Stale {f}')
assert (d/'motor.pcm').stat().st_size==4032000
PY
bash Tools/encode.sh
python3 Tools/check_video.py
python3 Tools/gallery.py
