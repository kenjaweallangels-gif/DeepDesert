#!/bin/bash
# Single local run. The same wall-clock cutoff applies to CPU and GPU jobs.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=${DD_BUILDS:-"$HOME/DeepDesertBuilds"}
version=${1:?version}
end=${2:?end epoch}
[[ "$version" =~ ^[a-zA-Z0-9_-]+$ && "$end" =~ ^[0-9]+$ ]]
test -s "$d/Versions/$version/passed.txt"
left=$((end-$(date +%s)))
((left>1200 && left<=36000))
mkdir -p Saved/Shift37
systemd-run --user --unit=deepdesert-survey37 --description="Deep Desert – finite Linux playtest $version" \
 --working-directory="$PWD" --property=Nice=8 --property=RuntimeMaxSec="$left" \
 --property=StandardOutput=append:"$PWD/Saved/Shift37/survey-service.log" --property=StandardError=inherit \
 --setenv=DD_BUILDS="$d" --setenv=DISPLAY="${DISPLAY:-}" --setenv=XAUTHORITY="${XAUTHORITY:-}" \
 /usr/bin/python3 -u "$PWD/Tools/Release/night37.py" "$version" --until "$end"
