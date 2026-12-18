#!/bin/sh
set -eu
bin="$1"
"$bin" &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
sleep 4
ps -p "$pid" -o pid,%cpu,rss,time
"$bin" 15
sleep 5
ps -p "$pid" -o pid,%cpu,rss,time
"$bin" --toggle
sleep 1
"$bin"
sleep 1
ps -p "$pid" -o pid,%cpu,rss,time
