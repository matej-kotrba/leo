#!/bin/sh
set -eu
export HOME=$(mktemp -d)
export SHELL=/bin/bash
export XDG_DATA_HOME="$HOME/.local/share"
export XDG_CONFIG_HOME="$HOME/.config"
export PATH="$HOME/.local/bin:$PATH"
cd /out
sh install.sh
test "$(command -v minutka)" = "$HOME/.local/bin/minutka"
test -f "$XDG_DATA_HOME/applications/minutka.desktop"
test ! -f "$XDG_CONFIG_HOME/autostart/minutka.desktop"
sh install.sh autostart
test -f "$XDG_CONFIG_HOME/autostart/minutka.desktop"
touch "$HOME/.local/bin/nechat"
sh install.sh remove
test ! -f "$XDG_DATA_HOME/applications/minutka.desktop"
test ! -f "$XDG_CONFIG_HOME/autostart/minutka.desktop"
test -f "$HOME/.local/bin/nechat"
test ! -f "$HOME/.local/bin/minutka"
echo 'Installation and removal OK'
