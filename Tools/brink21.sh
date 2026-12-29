#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export SECONDS_FILM=36
export PASS=Brink21
export OUTPUT=Captures/Brink21
mkdir -p "Saved/$PASS" "$OUTPUT"
start=$(date +%s)
WIDTH=1920 HEIGHT=1080 ./run.sh -ForceRes -RenderOffscreen -NoSound -BrinkFilm -DesertFilm -ControlLog -QuickCapture -stdout -FullStdOutLogOutput >brink21.log 2>&1
python3 - "$start" <<'PY'
import sys
from pathlib import Path
d=Path('Saved/Brink21')
for f in [d/f'f{i:05}.jpg' for i in range(1080)]+[d/'motor.pcm']:
 if f.stat().st_mtime < int(sys.argv[1]) or not f.stat().st_size:sys.exit(f'Stale {f}')
assert (d/'motor.pcm').stat().st_size==3456000
PY
bash Tools/encode.sh
python3 Tools/check_video.py
