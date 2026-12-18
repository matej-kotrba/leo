#!/bin/sh
set -eu
export XDG_RUNTIME_DIR=/tmp/xdg
mkdir -p "$XDG_RUNTIME_DIR"
chmod 700 "$XDG_RUNTIME_DIR"
openbox >/tmp/ob 2>&1 &
sleep 1
: >/tmp/typed
xterm -title Editor -e sh -c 'cat >/tmp/typed' &
sleep 1
/tmp/b/fast_test 5 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
sleep 1
id=$(xdotool search --onlyvisible --name '^Minutka$' | head -1)
xprop -id "$id" _NET_WM_STATE | grep ABOVE
xdotool getwindowgeometry "$id"
editor=$(xdotool search --name '^Editor$' | head -1)
xdotool windowactivate --sync "$editor"
xdotool key ctrl+alt+m
sleep .5
if xdotool search --onlyvisible --name '^Minutka$'; then echo 'shortcut failed'; exit 1; fi
/tmp/b/minutka
sleep .5
xdotool search --onlyvisible --name '^Minutka$'
xdotool getactivewindow getwindowname | grep Editor
xdotool mousemove --window "$id" 35 35
sleep .4
xdotool getwindowgeometry "$id"
xdotool mousemove 200 200
for i in 1 2 3 4 5 6 7 8 9 10; do
 xdotool type abc
 xdotool key Return
 sleep 1
done
xdotool getactivewindow getwindowname | grep Editor
xdotool getwindowname "$id" | grep 'Spustit znovu'
test "$(grep -c '^abc$' /tmp/typed)" = 10
echo '30 letters and 10 returns delivered'
xdotool mousemove --window "$id" 25 25 click 1
sleep .4
xdotool getwindowname "$id" | grep Minutka
echo 'restart OK'
