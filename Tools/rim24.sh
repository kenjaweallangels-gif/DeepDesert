#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
begin=$(date +%s)
WIDTH=1920 HEIGHT=1080 ./run.sh -ForceRes -RenderOffscreen -NoSound -RimProbe -PassageFilm -DesertFilm -ControlLog -QuickCapture -stdout -FullStdOutLogOutput >rim24.log 2>&1
test -s Saved/Rim24.png && test "$(stat -c %Y Saved/Rim24.png)" -ge "$begin"
