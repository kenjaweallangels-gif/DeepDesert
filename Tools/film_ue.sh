#!/bin/bash
# Render the UE timeline at the requested native resolution. Use the same
# frames for stills, the high-resolution master and the downsampled release.
set -euo pipefail
cd "$(dirname "$0")/.."
export PASS="${1:-Crescent29}"
flag="${2:-CrescentFilm}"
export WIDTH="${WIDTH:-3840}" HEIGHT="${HEIGHT:-2160}"
seconds="${SECONDS_FILM:-42}"
export OUTPUT="Captures/$PASS"
frames="Saved/$PASS"
tag=${PASS,,}
echo "Sequence $PASS at ${WIDTH}x${HEIGHT}"
if [ -d "$frames" ];then mv "$frames" "Saved/Trial$PASS-$(date +%s)";fi
mkdir -p "$frames" "$OUTPUT"
test "$((WIDTH*9))" = "$((HEIGHT*16))"
[ "$(df --output=avail -k .|tail -1)" -gt 8000000 ]
date '+UE start %F %T'
./run.sh -ForceRes -RenderOffscreen -NoSound "-$flag" -DesertFilm -ControlLog -QuickCapture -stdout -FullStdOutLogOutput "-abslog=$PWD/$tag.log" -ini:Engine:[SystemSettings]:r.Streaming.PoolSize=280 >"$tag.stdout" 2>&1 || { tail -6 "$tag.stdout"; exit 1; }
# The engine log is independent of auxiliary trace processes sharing stdout.
cp "$tag.log" "$OUTPUT/engine.log"
python3 - "$frames" "$seconds" "$WIDTH" "$HEIGHT" <<'PY'
import sys
from pathlib import Path
from PIL import Image
d=Path(sys.argv[1])
t,x,y=map(int,sys.argv[2:])
assert len(list(d.glob('f*.jpg')))==30*t
for i in range(30*t):
 with Image.open(d/f'f{i:05}.jpg') as f:
  assert f.size==(x,y)
assert (d/'motor.pcm').stat().st_size==t*96000
PY
date '+UE finish %F %T'
printf '%s %s\n' "$WIDTH" "$HEIGHT" >"$frames/complete.txt"
if [ -e "Tools/check_$tag.py" ];then python3 "Tools/check_$tag.py";fi
if [ "$PASS" = Crescent29 ];then python3 Tools/check_oleo29.py;fi
for k in 124 189 521 695 846 1126;do
 f=$(printf "f%05d.png" "$k")
 if [ -e "$frames/$f" ];then cp "$frames/$f" "$OUTPUT/";fi
done
if ((WIDTH<1920));then exit 0;fi
if [[ ${TRIPLET:-0} == 1 ]]; then
 bash Tools/triplet32.sh "$PASS" "$WIDTH" "$HEIGHT" "$seconds"
else
 bash Tools/finish_ue.sh "$PASS" "$WIDTH" "$HEIGHT" "$seconds"
fi
