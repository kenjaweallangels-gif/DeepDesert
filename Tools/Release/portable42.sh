#!/bin/bash
# Pack a verified Linux build plus a clean source snapshot. Run in the source checkout.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=${DD_BUILDS:-"$HOME/DeepDesertBuilds"}
ver=${1:?version}
[[ $ver =~ ^v[0-9]+[a-z]*$ ]]
release="$d/Versions/$ver"
test -s "$release/passed.txt"
test -x "$release/Linux/DeepDesert/Binaries/Linux/DeepDesert"
git diff --quiet HEAD -- Source Content Tools Config
rev=$(git rev-parse --short=10 HEAD)
folder=DeepDesert-Linux-$ver-$rev
out="$d/Portable"
mkdir -p "$out"
tmp=$(mktemp -d "$out/pack-XXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
base="$tmp/$folder"
mkdir -p "$base/Field" "$base/SourceKit"
# Never include the in-use home folder, credentials, cache, symbol tables or game logs.
tar -C "$release" --exclude='*/Saved' --exclude='*.debug' --exclude='*.sym' --exclude='*Manifest_*' \
 --exclude='*/Vulkan/Linux/libVkLayer_api_dump.so' --exclude='*/Vulkan/Linux/libVkLayer_gfxreconstruct.so' --exclude='*/Vulkan/Linux/libVkLayer_khronos_validation.so' -cf - Linux | tar -xf - -C "$base"
git archive HEAD -- Source Content Tools Config README.md PLAYTEST.md DeepDesert.uproject build22.sh run.sh .gitignore | tar -xf - -C "$base/SourceKit"
install -m 755 Tools/Release/laptop42.sh "$base/Play.sh"
cp Tools/Release/NOTEBOOK.md "$base/START.md"
cp PLAYTEST.md "$base/"
git rev-parse HEAD > "$base/REVISION"
cp "${DD_LIGHT:-$d/Field/Light37.bin}" "$base/Field/Light37.bin"
cp "$base/SourceKit/Config/DefaultEngine.ini.example" "$base/SourceKit/Config/DefaultEngine.ini"
(
 cd "$base"
 test -z "$(find . -type l -print -quit)"
 find . -type f ! -name SHA256SUMS -print0 | LC_ALL=C sort -z | xargs -0 sha256sum > SHA256SUMS
 bash Play.sh --check
)
tar --owner=0 --group=0 -C "$tmp" -cf - "$folder" | gzip -2 > "$tmp/$folder.tar.gz"
mv -n "$tmp/$folder.tar.gz" "$out/"
test ! -f "$tmp/$folder.tar.gz"
cd "$out"
sha256sum "$folder.tar.gz" > "$folder.tar.gz.sha256"
echo "$out/$folder.tar.gz"
