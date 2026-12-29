#!/bin/bash
# Keep the interactive game independent of the UE editor and source tree.
set -euo pipefail
base=${DD_BUILDS:-"$HOME/DeepDesertBuilds"}
game=$(realpath -e "$base/Current/Linux")
test -x "$game/DeepDesert.sh"
mkdir -p "$base/Logs"
exec 9>"$base/.interactive"
if ! flock -n 9;then
 notify-send 'Deep Desert' 'Игра уже запущена.' || true
 exit 0
fi
cd "$game"
opts=(-windowed "-ResX=${WIDTH:-1600}" "-ResY=${HEIGHT:-900}" -nosplash -NoSteam -NoScreenMessages "${DD_START:--Dunes39}" '-ExecCmds=t.MaxFPS 60')
if [[ -s "$base/Field/Light37.bin" ]];then opts+=("-Transfer37=$base/Field/Light37.bin");fi
LOG="$base/Logs/play-$(date +%Y%m%d-%H%M%S).log"
if ! ./DeepDesert.sh "${opts[@]}" "-abslog=$LOG" "$@" >>"$LOG.stdout" 2>&1;then
 notify-send 'Deep Desert' "Ошибка запуска. Журнал в $LOG" || true
 exit 1
fi
