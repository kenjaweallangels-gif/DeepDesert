#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export PASS=Sirocco24
export OUTPUT=Captures/Sirocco24
mkdir -p "Saved/$PASS" "$OUTPUT"
start=$(date +%s)
WIDTH=1920 HEIGHT=1080 ./run.sh -ForceRes -RenderOffscreen -NoSound -SiroccoFilm -DesertFilm -ControlLog -QuickCapture -stdout -FullStdOutLogOutput >sirocco24.log 2>&1
python3 - "$start" <<'PY'
import sys
from pathlib import Path
d=Path('Saved/Sirocco24')
for f in [d/f'f{i:05}.jpg' for i in range(1260)]+[d/'motor.pcm']:
 if f.stat().st_mtime < int(sys.argv[1]) or not f.stat().st_size:sys.exit(f'Stale {f}')
assert (d/'motor.pcm').stat().st_size==4032000
PY
bash Tools/encode.sh
python3 Tools/check_video.py
