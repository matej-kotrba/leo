#!/bin/sh
set -eu
export XDG_RUNTIME_DIR=/tmp/swayuser
mkdir -p "$XDG_RUNTIME_DIR"
chmod 700 "$XDG_RUNTIME_DIR"
export WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_LIBINPUT_NO_DEVICES=1
sway -c /dev/null >/tmp/swaylog 2>&1 &
sp=$!
trap 'kill "$sp" 2>/dev/null || true' EXIT
sleep 1
export WAYLAND_DISPLAY=$(basename "$(find "$XDG_RUNTIME_DIR" -type s -name 'wayland-*' | head -1)")
export SDL_VIDEODRIVER=wayland
if [ "${PORTAL_TEST:-}" = 1 ]; then python3 /src/portal-test.py; exit; fi
/tmp/b/minutka 15 &
pid=$!
sleep 2
grim /tmp/shown.png
/tmp/b/minutka --toggle
sleep 1
grim /tmp/hidden.png
/tmp/b/minutka
sleep 1
grim /tmp/returned.png
kill "$pid"
