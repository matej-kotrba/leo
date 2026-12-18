#!/bin/sh
set -eu
export XDG_RUNTIME_DIR=/tmp/xdg
mkdir -p "$XDG_RUNTIME_DIR"; chmod 700 "$XDG_RUNTIME_DIR"
openbox >/tmp/ob 2>&1 &
sleep .7
for factor in 1 1.5 2; do
 SDL_VIDEO_X11_SCALING_FACTOR=$factor /tmp/b/minutka 15 &
 pid=$!
 sleep 1
 id=$(xdotool search --onlyvisible --name '^Minutka$'|head -1)
 xdotool getwindowgeometry "$id"
 width=$(xdotool getwindowgeometry --shell "$id"|sed -n 's/^WIDTH=//p')
 test "$width" = "$(awk "BEGIN{print 76*$factor}")"
 kill "$pid";wait "$pid" || true
done
/tmp/b/minutka &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
sleep 1
id=$(xdotool search --onlyvisible --name '^Minutka$' | head -1)
xdotool windowactivate --sync "$id"
xdotool key Left Return
sleep .5
xdotool getwindowgeometry "$id"|grep 76x76
xdotool mousemove --window "$id" 35 35
sleep .5
xdotool mousemove --window "$id" 52 105 click 1
sleep .2
xdotool mousemove --window "$id" 286 105 click 1
sleep .5
if ! kill -0 "$pid"; then wait "$pid";exit 1;fi
xdotool getwindowgeometry "$id" |grep 418x586
xdotool key Escape
sleep .3
xdotool key ctrl+alt+m
sleep .5
if xdotool search --onlyvisible --name '^Minutka$'; then exit 1;fi
/tmp/b/minutka
sleep .5
xdotool search --onlyvisible --name '^Minutka$'
echo 'pause, settings, shortcut and return OK'
