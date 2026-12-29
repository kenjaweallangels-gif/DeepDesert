#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
pid=$(cat Saved/control.pid)
id=$(cat Saved/control.window)
[[ "$(xdotool getwindowpid "$id")" = "$pid" ]] && [[ "$(cat "/proc/$pid/comm")" = UnrealEditor ]] || exit 1
while (( $# )); do
 if [[ "$1" == wait ]]; then sleep "$2"
 else
 xdotool keydown --window "$id" "$1"
 sleep "$2"
 xdotool keyup --window "$id" "$1"
 sleep .23
 fi
 shift 2
done
grep CONTROL controls.log |tail -2
