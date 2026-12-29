#!/bin/bash
set -eu
cd "$(dirname "$0")"
bash Tools/Release/prepare.sh
UE=${UE:-/media/${USER}/DATA1/UnrealEngine/5.8.3/Engine}
exec "$UE/Binaries/Linux/UnrealEditor" "$PWD/DeepDesert.uproject" -game -windowed -ResX=${WIDTH:-1280} -ResY=${HEIGHT:-720} -nosplash -NoLiveCoding -NoSteam -unattended -NoScreenMessages -ExecCmds="t.MaxFPS 60" "$@"
