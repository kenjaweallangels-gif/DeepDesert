#!/bin/bash
# Build the standalone game from a clean subset, keeping generated files
# on the project volume. Never replace a running installation.
set -euo pipefail
cd "$(dirname "$0")/../.."
source_dir=$PWD
UE=${UE:-/media/${USER}/DATA1/UnrealEngine/5.8.3/Engine}
dest=${DD_BUILDS:-$HOME/DeepDesertBuilds}
name=${1:-$(date +%Y%m%d-%H%M%S)}
[[ $name =~ ^[a-zA-Z0-9_-]+$ ]] || exit 2
work=$dest/Work/DeepDesert
mkdir -p "$dest" "$work" "$dest/Versions"
exec 9>"$dest/.compile.lock"
flock -n 9 || exit 32
test -x "$UE/Build/BatchFiles/RunUAT.sh"
test "$(df --output=avail -k "$dest" |tail -1)" -gt 12582912
test ! -e "$dest/Versions/$name"
mkdir -p "$work/Config"
cp "$source_dir/Config/DefaultEngine.ini.example" "$work/Config/DefaultEngine.ini"
cp "$source_dir/Config/DefaultGame.ini" "$work/Config/"
cp "$source_dir/DeepDesert.uproject" "$work/"
for d in Source Content;do
 mkdir -p "$work/$d"
 cp -au "$source_dir/$d/." "$work/$d/"
done
p="$work/DeepDesert.uproject"
cd "$work"
"$UE/Build/BatchFiles/Linux/Build.sh" DeepDesertEditor Linux Development -Project="$p" -MaxParallelActions=3 -NoHotReloadFromIDE -WaitMutex
"$UE/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$p" -nop4 -utf8output -unattended -installed -skipbuildeditor -nocompileeditor -platform=Linux -clientconfig=Development -build -cook -iterate -map=/Engine/Maps/Entry -stage -pak -iostore -archive -archivedirectory="$dest/Versions/$name" -ubtargs=-MaxParallelActions=3 -AdditionalCookerOptions="-NumCookersToSpawn=1"
game="$dest/Versions/$name/Linux"
test -x "$game/DeepDesert.sh"
test -s "$game/DeepDesert/Binaries/Linux/DeepDesert"
echo "Build ready at $game"
