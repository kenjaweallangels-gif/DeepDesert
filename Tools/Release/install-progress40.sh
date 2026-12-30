#!/bin/bash
# Local page, no server or resident process. A click refreshes the report.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=${DD_BUILDS:-"$HOME/DeepDesertBuilds"}
python3 Tools/Release/progress40.py
test -s "$d/Progress.html"
mkdir -p "$HOME/.local/share/applications"
entry="$HOME/.local/share/applications/deepdesert-progress.desktop"
cat >"$entry" <<END
[Desktop Entry]
Type=Application
Name=Deep Desert — Ход работы
Comment=Сравнить кадры, посмотреть ход расчёта освещения и проверки игры
Exec=/usr/bin/env "DD_BUILDS=$d" /usr/bin/python3 "$PWD/Tools/Release/progress40.py" --open
Terminal=false
Icon=applications-graphics
Categories=Game;Simulation;
END
chmod +x "$entry"
desk=$(xdg-user-dir DESKTOP)
if [[ -d "$desk" && "$desk" != "$HOME" ]];then
 dest="$desk/Deep Desert — Ход работы.desktop"
 install -m755 "$entry" "$dest"
 gio set "$dest" metadata::trusted true || echo "Use Applications or Progress.html"
fi
