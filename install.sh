#!/bin/sh
set -eu
cd "$(dirname "$0")"
data=${XDG_DATA_HOME:-"$HOME/.local/share"}
config=${XDG_CONFIG_HOME:-"$HOME/.config"}
bin=$HOME/.local/bin
app=$data/applications/minutka.desktop
icon=$data/icons/hicolor/1024x1024/apps/minutka.png
auto=$config/autostart/minutka.desktop
case ${1:-install} in
 remove)
 for f in "$auto" "$app"; do
 if grep -qs '^X-Minutka-Owner=yes$' "$f"; then rm -- "$f"; fi
 done
 if cmp -s seal.png "$icon"; then rm -- "$icon"; fi
 if cmp -s minutka "$bin/minutka"; then rm -- "$bin/minutka"; fi
 exit;;
 install|autostart) ;;
 *) exit 2;;
esac
for f in "$bin/minutka" "$app" "$icon"; do
 if test -e "$f" && ! grep -qs '^X-Minutka-Owner=yes$' "$app"; then echo "Soubor již existuje: $f";exit 1;fi
done
install -Dm755 minutka "$bin/minutka"
install -Dm644 seal.png "$icon"
mkdir -p "$(dirname "$app")"
escaped=$(printf %s "$bin/minutka" | sed 's/[&|\\]/\\&/g')
sed "s|^Exec=.*|Exec=\"$escaped\"|" minutka.desktop >"$app"
echo X-Minutka-Owner=yes >>"$app"
if test "${1:-}" = autostart; then
 if test -e "$auto" && ! grep -qs '^X-Minutka-Owner=yes$' "$auto"; then exit 1;fi
 install -Dm644 "$app" "$auto"
fi
if ! command -v minutka; then
 case "${SHELL:-sh}" in
 *fish) echo 'fish_add_path ~/.local/bin';;
 *zsh) echo 'Do ~/.zshrc přidejte export PATH="$HOME/.local/bin:$PATH"';;
 *) echo 'Do ~/.profile přidejte export PATH="$HOME/.local/bin:$PATH"';;
 esac
fi
