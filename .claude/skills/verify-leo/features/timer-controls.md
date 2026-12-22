# Timer controls

A running timer opens a panel with Pause, Stop, Hide and Settings.

## Sub-features

- `ctl-pause` freezes the time and shows a pause mark.
- `ctl-stop` returns to the picker.
- `ctl-hide` removes the window while time continues; `--toggle` or relaunch restores it.

## How to get to it (user POV)

- Hover, click, or press Tab on the timer.

## Driving it with verify.sh

Preconditions: `$V launch "$F"`, `$V key Return`, `sleep 1`.

- **Open.** `$V key Tab`, `$V shot open 332x134`.
- **Pause.** `$V key Return`, `$V shot paused 332x134`: "Resume" and pause mark. Wait 70 s, shot again: still 5.
- **Resume.** `$V key Return`, wait 62 s, shot: 4 or lower.
- **Stop.** Panel open, `$V key Right`, `$V key Return`, `$V shot stopped 340x170`.
- **Hide.** Panel open, `$V key Right 2`, `$V key Return`, `$V shot gone hidden`.
- **Restore.** `$V cli --toggle`, `$V shot back 76x76`. Also plain `$V cli`.

## Gotchas

- A restored window takes no keyboard focus by design, so later `key` calls do nothing. Relaunch for the next journey.
- If the panel is closed, the first Return only opens it.
- Keys sent within 230 ms of starting are ignored (transition).
- Orca cannot send keys to the Blocks timer (too small for it to list). Its panel is covered by the look pass only.
