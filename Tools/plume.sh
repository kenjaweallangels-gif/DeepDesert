#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
UE=${UE:-/media/${USER}/DATA1/UnrealEngine/5.8.3/Engine}
"$UE/Binaries/Linux/UnrealEditor" "$PWD/DeepDesert.uproject" -run=pythonscript -script="$PWD/Tools/plume.py" -nullrhi -unattended -nosound -nosplash -stdout >plume.log 2>&1
