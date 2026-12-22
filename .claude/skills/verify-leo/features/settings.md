# Settings

Appearance, position, sound and shortcut. Changes apply at once and persist.

## Sub-features

- `set-look` style, theme, size, progress preview.
- `set-pos` monitor, always on top, anchor, margin.
- `set-sound` mute, volume (buttons and draggable bar), sample (audible even when muted).
- `set-key` record, disable, default.
- `set-persist` survives relaunch; a corrupt file falls back to defaults.

## How to get to it (user POV)

- "•••" on the picker, or Settings in the timer panel.

## Driving it with verify.sh

Preconditions: `$V launch`, `$V key Return`, `sleep 1`, `$V key Tab`, `$V key Right 3`, `$V key Return`, `$V shot settings 418x605`.

Focus starts on Done (position 0). Move with `$V key Tab n`, activate with `$V key Return`, check `$V state`.

| Position | Control | Position | Control |
| --- | --- | --- | --- |
| 0, 1 | Done, Quit | 16-18 | Left, Center, Right |
| 2, 6, 10 | Ring, Capsule, Blocks | 19 | Margin |
| 3, 7, 11 | 100 %, 50 %, 5 % preview | 20, 21 | Mute, Play sample |
| 4, 8, 12 | Mint, Apricot, Lilac | 22, 23 | Volume - and + |
| 5, 9, 13 | 80 %, 100 %, 125 % | 24 | Record shortcut (then `$V key Alt+K`) |
| 14, 15 | Monitor, Always on top | 25, 26 | Disable, Default |

- **Persist.** `$V stop`, `$V launch "2 2 2 0 0 1 1 20 1 0 3 16"`: Lilac picker, centred.
- **Corrupt.** `$V launch garbage`, `$V shot defaults 340x170`: Mint, 15.
- **Quit.** Position 1 then Return: "End timer?" while a countdown runs. Return again; `$V doctor` must fail.

## Gotchas

- Avoid Default (26): it registers Ctrl+Alt+M, which the user's own leo may hold.
- Play sample and unmuted expiry make real sound. Ask first.
