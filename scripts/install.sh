#!/bin/sh
set -eu
cd "$(dirname "$0")"
data=${XDG_DATA_HOME:-"$HOME/.local/share"}
config=${XDG_CONFIG_HOME:-"$HOME/.config"}
bin=$HOME/.local/bin
app=$data/applications/leo.desktop
icon=$data/icons/hicolor/1024x1024/apps/leo.png
auto=$config/autostart/leo.desktop
case ${1:-install} in
 remove)
 for f in "$auto" "$app"; do
 if grep -qs '^X-leo-Owner=yes$' "$f"; then rm -- "$f"; fi
 done
 if cmp -s seal.png "$icon"; then rm -- "$icon"; fi
 if cmp -s leo "$bin/leo"; then rm -- "$bin/leo"; fi
 exit;;
 install|autostart) ;;
 *) exit 2;;
esac
for f in "$bin/leo" "$app" "$icon"; do
 if test -e "$f" && ! grep -qs '^X-leo-Owner=yes$' "$app"; then echo "File already exists: $f";exit 1;fi
done
install -Dm755 leo "$bin/leo"
install -Dm644 seal.png "$icon"
mkdir -p "$(dirname "$app")"
escaped=$(printf %s "$bin/leo" | sed 's/[&|\\]/\\&/g')
sed "s|^Exec=.*|Exec=\"$escaped\"|" leo.desktop >"$app"
echo X-leo-Owner=yes >>"$app"
if test "${1:-}" = autostart; then
 if test -e "$auto" && ! grep -qs '^X-leo-Owner=yes$' "$auto"; then exit 1;fi
 install -Dm644 "$app" "$auto"
fi
if ! command -v leo; then
 case "${SHELL:-sh}" in
 *fish) echo 'fish_add_path ~/.local/bin';;
 *zsh) echo 'Add to ~/.zshrc: export PATH="$HOME/.local/bin:$PATH"';;
 *) echo 'Add to ~/.profile: export PATH="$HOME/.local/bin:$PATH"';;
 esac
fi
