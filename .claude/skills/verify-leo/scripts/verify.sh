#!/bin/sh
# leo verification harness (macOS). Usage: verify.sh <command>
#   build | render | launch [settings-line] [--fast] | doctor | key NAME [n] | cli ARGS
#   shot NAME [WxH|hidden] | state | stop
set -eu
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../../../.." && pwd)
root="$repo/build/verify"
run="${LEO_RUN:-default}"
work="$root/work"
home="$work/home-$run"
ev="$root/evidence/$run"
prefs="$home/Library/Application Support/leo/leo/settings"
pidfile="$work/pid-$run"
lockdir="/tmp/leov-$(id -u)"
mkdir -p "$work" "$ev"

cm() {
  if command -v cmake >/dev/null 2>&1; then cmake "$@"; return; fi
  [ -x "$root/tools/bin/cmake" ] || { python3 -m venv "$root/tools" && "$root/tools/bin/pip" -q install cmake; }
  "$root/tools/bin/cmake" "$@"
}
pid() { [ -f "$pidfile" ] && kill -0 "$(cat "$pidfile")" 2>/dev/null && cat "$pidfile"; }

case "${1:-}" in
build)
  rm -rf "$work/src" && cp -R "$repo/src" "$work/src"
  # Private instance lock, so the user's own leo keeps running untouched.
  sed -i '' 's|"/tmp/leo-"|"/tmp/leov-"|' "$work/src/platform/platform.h"
  grep -q '"/tmp/leov-"' "$work/src/platform/platform.h" || { echo "lock patch failed" >&2; exit 1; }
  # Orca focuses the window only for the instant of each key press. Without this,
  # leo correctly closes its panel 300 ms after every key. Focus-loss collapse is
  # therefore NOT covered by this harness.
  sed -i '' 's|if (!pointerInside \&\& expanded)$|if (false)  // verify: ignore focus loss|' "$work/src/main.cpp"
  grep -q 'verify: ignore focus loss' "$work/src/main.cpp" || { echo "focus patch failed" >&2; exit 1; }
  cm -S "$here" -B "$work/cmake" -DCMAKE_BUILD_TYPE=Release -DREPO="$repo" -DSRC="$work/src" >/dev/null
  cm --build "$work/cmake" -j8 | grep -E "error|warning: unused|Built target (leo|render)" || true
  swiftc -O "$here/window.swift" -o "$work/window"
  for a in leo-verify leo-fast; do codesign --force --sign - "$work/cmake/$a.app"; done
  ;;
render)
  mkdir -p "$ev/render" && "$work/cmake/render" "$ev/render"
  for f in "$ev"/render/*.bmp; do sips -s format png "$f" --out "${f%.bmp}.png" >/dev/null && rm "$f"; done
  ls "$ev/render" | wc -l
  ;;
launch)
  pid >/dev/null && { echo "already running: $(pid)" >&2; exit 1; }
  # Fields: choice style color size screen anchor top volume mute key mods margin.
  # key=0 keeps the global shortcut off so it cannot clash with the user's leo.
  line="${2:-2 0 0 1 0 2 1 20 1 0 3 16}"
  app=leo-verify; [ "${3:-}" = --fast ] && app=leo-fast
  mkdir -p "$(dirname "$prefs")" && printf '%s' "$line" >"$prefs"
  CFFIXED_USER_HOME="$home" "$work/cmake/$app.app/Contents/MacOS/$app" >"$ev/app.log" 2>&1 &
  echo $! >"$pidfile"
  sleep 1.5
  "$0" doctor
  ;;
doctor)
  p=$(pid) || { echo "FAIL: no instance for run '$run'"; exit 1; }
  lsof -p "$p" 2>/dev/null | grep -q "$lockdir/lock" || { echo "FAIL: pid $p does not hold the private lock"; exit 1; }
  echo "OK pid=$p app=$(ps -p "$p" -o comm= | xargs basename) run=$run evidence=$ev"
  ;;
state) cat "$prefs"; echo ;;
shot) # shot NAME [WxH|hidden]: capture; fail if the window size is not the expected one
  want="${3:-}"
  p=$(pid) || { echo "launch first" >&2; exit 1; }
  if set -- "$2" $("$work/window" "$p") && [ $# -eq 6 ]; then
    screencapture -x -o -l "$2" "$ev/$1.png"
    got="$5x$6"
    echo "$1 window x=$3 y=$4 w=$5 h=$6"
  else
    got=hidden
    echo "$1 hidden"
  fi
  if [ -n "${want:-}" ] && [ "$want" != "$got" ]; then echo "FAIL: expected $want, got $got" >&2; exit 1; fi
  ;;
key) # key NAME [count]; NAME like Tab, Return, Right, Escape, Shift+Tab, Alt+K
  p=$(pid) || { echo "launch first" >&2; exit 1; }
  i=0
  while [ $i -lt "${3:-1}" ]; do
    case "$2" in *+*) verb=hotkey ;; *) verb=press-key ;; esac
    orca computer $verb --app "pid:$p" --key "$2" --no-screenshot --json >"$work/key.json" ||
      { echo "KEY NOT DELIVERED: $(grep -o '"code": *"[^"]*"' "$work/key.json")" >&2; exit 1; }
    i=$((i+1))
  done
  sleep 0.4
  ;;
cli) # second launch of the same copy, like typing `leo 15`
  shift; p=$(pid) || { echo "launch first" >&2; exit 1; }
  app=$(ps -p "$p" -o comm=)
  set +e; CFFIXED_USER_HOME="$home" "$app" "$@"; rc=$?; set -e
  echo "exit=$rc"; sleep 0.6
  ;;
stop)
  # leo quits on SIGTERM within about half a second. SIGKILL is only a fallback: seeing it is a bug.
  if p=$(pid); then
    kill "$p"; n=0
    while kill -0 "$p" 2>/dev/null; do
      n=$((n+1)); [ $n -eq 15 ] && { echo "SIGTERM ignored for 3 s, using SIGKILL" >&2; kill -9 "$p"; }; sleep 0.2
    done
  fi
  rm -f "$pidfile"; rm -rf "$home"
  ;;
*) sed -n '2,4p' "$0"; exit 2 ;;
esac
