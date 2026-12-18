#!/bin/sh
set -eu
apt-get update -qq
DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends xdotool xterm x11-utils cmake ninja-build g++ pkg-config libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxkbcommon-dev libwayland-dev wayland-protocols libegl-dev libgl-dev libasound2-dev libglib2.0-dev libdbus-1-dev xvfb xauth procps openbox > /tmp/aptlog
cmake -S /src -B /tmp/b -G Ninja -DCMAKE_BUILD_TYPE=Release "$@"
cmake --build /tmp/b -j 4 >/tmp/log || { tail -50 /tmp/log; exit 1; }
ctest --test-dir /tmp/b
cp /tmp/b/leo /out/
ldd /out/leo | tee /out/ldd.txt
xvfb-run -a sh -c 'openbox >/tmp/ob 2>&1 & sleep 1; sh /src/tests/smoke.sh /out/leo' > /out/measure.txt
cat /out/measure.txt
