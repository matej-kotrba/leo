#!/bin/sh
set -eu
apt-get update -qq
DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends libwayland-client0 libglib2.0-bin xvfb xauth openbox libgl1-mesa-dri xdotool procps dbus-x11 >/tmp/apt
export XDG_RUNTIME_DIR=/tmp/xdg
mkdir -p "$XDG_RUNTIME_DIR"
chmod 700 "$XDG_RUNTIME_DIR"
test ! -x /usr/bin/g++
mkdir /tmp/portable
cp /out/leo /tmp/portable/
cd /tmp/portable
xvfb-run -a sh -ec '
openbox >/tmp/ob 2>&1 &
sleep .5
./leo 60 &
p=$!
sleep 2
xdotool search --onlyvisible --name leo
kill "$p"; wait "$p" || true
'
sh /out/install.sh
export PATH="$HOME/.local/bin:$PATH"
xvfb-run -a dbus-run-session sh -ec '
openbox >/tmp/ob 2>&1 &
sleep .5
gio launch "$HOME/.local/share/applications/leo.desktop"
sleep 2
xdotool search --onlyvisible --name leo
sh -ec "command -v leo && leo --toggle"
sleep .5
if xdotool search --onlyvisible --name leo; then exit 1;fi
leo
sleep .5
xdotool search --onlyvisible --name leo
'
sh /out/install.sh remove
echo "portable, desktop, PATH and uninstall OK"
