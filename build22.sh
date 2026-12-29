#!/bin/bash
set -eu
cd "$(dirname "$0")"
bash Tools/Release/prepare.sh
UE=${UE:-/media/${USER}/DATA1/UnrealEngine/5.8.3/Engine}
exec "$UE/Build/BatchFiles/Linux/Build.sh" DeepDesertEditor Linux Development -Project="$PWD/DeepDesert.uproject" -MaxParallelActions=3 -NoHotReloadFromIDE -WaitMutex
