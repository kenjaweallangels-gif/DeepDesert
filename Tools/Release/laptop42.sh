#!/bin/bash
# Can be moved without installing anything into /usr or changing the desktop.
set -euo pipefail
cd "$(dirname "$0")"
base=$PWD
if [[ $(uname -m) != x86_64 ]];then echo "Эта сборка рассчитана на Linux x86-64." >&2;exit 1;fi
if [[ ${1:-} == --check ]];then
 sha256sum --quiet --check SHA256SUMS
 echo 'Контрольные суммы файлов совпали.'
 exit
fi
quality=${DD_QUALITY:-laptop}
case "$quality" in
 laptop) width=1280;height=720; settings='t.MaxFPS 40,sg.ShadowQuality 2,sg.EffectsQuality 2,sg.PostProcessQuality 2';;
 eco) width=960;height=540; settings='t.MaxFPS 30,sg.ShadowQuality 1,sg.EffectsQuality 1,sg.PostProcessQuality 1,sg.ReflectionQuality 0';;
 high) width=1920;height=1080;settings='t.MaxFPS 60';;
 *) echo 'DD_QUALITY = laptop, eco, high' >&2;exit 2;;
esac
mkdir -p Logs
exec 9>.interactive
flock -n 9 || { echo 'Игра уже запущена.';exit 1; }
log="$base/Logs/play-$(date +%Y%m%d-%H%M%S).log"
args=(-windowed -nosplash -NoSteam -NoScreenMessages "-ResX=${WIDTH:-$width}" "-ResY=${HEIGHT:-$height}" "${DD_START:--Dunes39}" "-ExecCmds=$settings" "-abslog=$log")
if [[ -f "$base/Field/Light37.bin" ]];then args+=("-Transfer37=$base/Field/Light37.bin");fi
cd "$base/Linux"
bin=DeepDesert/Binaries/Linux/DeepDesert
if [[ ! -x "$bin" ]];then chmod u+x "$bin";fi
echo "Deep Desert · $quality · $log"
if ! "./$bin" DeepDesert "${args[@]}" "$@" >"$log.stdout" 2>&1;then
 echo "Не удалось запустить игру. Журнал $log" >&2
 tail -12 "$log.stdout" >&2
 exit 1
fi
