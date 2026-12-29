#!/bin/bash
# Read the original captures and keyboard logs. These checks do not start
# the editor, move the mouse or touch the messenger.
set -euo pipefail
cd "$(dirname "$0")/.."
for t in crescent29 oleo29 cistern30 fault31 dispatch32; do
  n=${t: -2}
  python3 "Tools/check_$t.py"
  python3 "Tools/check_$t.py" "reset$n.log"
done
python3 Tools/check_hz31.py
python3 Tools/verify_contacts32.py
python3 Tools/check_field32.py
python3 Tools/check_crescent29.py field32.log
python3 Tools/check_oleo29.py field32.log
python3 Tools/check_reel32.py --all "$@"
for name in Crescent29 Cistern30 Fault31 Dispatch32; do
 python3 Tools/inspect_movie.py "Captures/$name/$name.mp4"
 python3 Tools/compare${name: -2}.py
done
