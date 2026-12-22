# leo verification map

Baseline: `$V build`, then each journey starts with its own `$V launch` and ends with `$V stop`.
`F` below is the settings line `0 0 0 1 0 2 1 20 1 0 3 16` (5 minutes selected).

| Feature | Covers |
| --- | --- |
| [picker-and-cli](picker-and-cli.md) | Choosing a duration, command line, relaunch |
| [timer-controls](timer-controls.md) | Pause, resume, stop, hide and restore |
| [expiry](expiry.md) | Finished state, restart, change time, expiry while hidden |
| [settings](settings.md) | Styles, themes, size, position, sound, shortcut, persistence |
| [looks](looks.md) | Visual review of every state |

## Not covered by this harness

Report these as not verified every time: mouse click, hover open/close, dragging, focus-loss collapse, the global shortcut firing, always-on-top over other apps, typing elsewhere during expiry, audible sound, several monitors, sleep and wake, animations, Dock icon, Windows and Linux. `tests/` has scripts for some of these on Linux.
