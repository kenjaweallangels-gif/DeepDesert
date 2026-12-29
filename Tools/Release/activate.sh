#!/bin/bash
# Only activate a complete tested folder. Keep previous versions available.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=${DD_BUILDS:-"$HOME/DeepDesertBuilds"}
name=${1:?version}
[[ $name =~ ^[a-zA-Z0-9_-]+$ ]]
test -x "$d/Versions/$name/Linux/DeepDesert.sh"
test -s "$d/Versions/$name/passed.txt"
test ! -e "$d/Current" || test -L "$d/Current"
mkdir -p "$HOME/.local/share/applications" "$d/Logs"
install -m755 Tools/Release/play.sh "$d/Play.sh"
install -m644 PLAYTEST.md "$d/PLAYTEST.md"
ln -s "Versions/$name" "$d/.current-$$"
mv -Tf "$d/.current-$$" "$d/Current"
entry="$HOME/.local/share/applications/deepdesert-field.desktop"
cat >"$entry" <<EOF
[Desktop Entry]
Type=Application
Name=Deep Desert — Playtest
Comment=Запуск у западной скалы. Справка по Tab
Exec="$d/Play.sh"
Path=$d
Terminal=false
Icon=applications-games
Categories=Game;Simulation;
EOF
chmod +x "$entry"
desk=$(xdg-user-dir DESKTOP)
if [[ -d "$desk" && "$desk" != "$HOME" ]];then
 dest="$desk/Deep Desert — Playtest.desktop"
 install -m755 "$entry" "$dest"
 gio set "$dest" metadata::trusted true || echo 'Use Applications or Play.sh'
fi
echo "Current -> $(readlink "$d/Current")"
