# leo 0.1 verification

These results describe the original test runs. Commands, paths and labels below use the current English names.

| Platform | Completed | Still to verify |
| --- | --- | --- |
| Debian 12 ARM64, Xvfb and Openbox | Build, CTest, X11 shortcut and conflicts, geometry, pinning, typing, expiry, restart, installation and removal | Physical monitors, X11 compositor with transparency, longer measurements |
| Wayland ARM64, Sway with a virtual output | Dedicated layer-shell v4 role, transparency, anchoring and hiding. Communication with a GlobalShortcuts test service on a private bus and recovery without a portal | Hyprland, real system dialog, desktops without layer-shell |
| Emulated Debian 12 x86_64 | Build, CTest, launch under Xvfb, process survival through start, hide and show commands | Native x86_64 and the extended ARM64 test suite |
| Windows x64 and ARM64 | Cross-compilation, GUI subsystem and import checks. Both binaries use only system APIs including UCRT | All runtime tests, including focus, topmost behavior, conflicts, DPI, audio, clean installation, MSVC /MT and installer |
| macOS ARM64 | Probe window at 200%, model tests, final bundle launch, commands from a second process, resource measurements and local signature verification | Physical shortcut, Dock reopening, typing through expiry, Gatekeeper distribution |
| macOS Intel | Intel slice in the universal bundle and dependency checks | Execution on an Intel Mac |
| NixOS | Prepared default.nix | Build, driver availability outside FHS and menu launch |

## Results

- `tests/tests.cpp` supplies controlled times to the model. It covers all six durations, 61 and 60 seconds, the last millisecond, half and one thirtieth remaining, pause, hide, show, restart, stop, late wake, a single sound request, invalid input and corrupt preferences. Sound tests check requests only. Physical audio output remains unverified.
- `tests/x11-test.sh` uses `fast_test` to speed up only the model clock by 30×. Openbox reported `_NET_WM_STATE_ABOVE`. xterm retained focus through hiding, reopening from a second instance, expanding and expiry. It received all ten lines of `abc`. Clicking the arrow restarted the countdown. The tests exposed focus theft on reopening and duplicate XTest clicks. Both tests passed after fixes.
- With SDL scales of 1, 1.5 and 2, `tests/x11-extra.sh` measured ring diameters of 76, 114 and 152 px and margins of 16, 24 and 32 px. It opened the panel, clicked Pause, opened Settings, hid the widget and restored it. `check_collision` reserved another combination from a second X11 connection and confirmed that Ctrl+Alt+M survived a failed reassignment.
- `tests/sway-test.sh` captured a 1280 × 720 display with grim. Changes on hiding and restoring stayed within (1188, 16) and (1264, 92). `tests/portal-test.py` produced the same result with two Activated events, one Deactivated and another activation. See [Sway screenshots](screenshots/sway/). Without layer-shell v4, the compositor controls the position and pinning of a regular window. Wayland uses anchors in place of dragging. Output order may differ from SDL's.
- On a fresh Debian ARM64 installation with standard graphics libraries and no G++, `tests/clean-test.sh` launched a standalone copy, a desktop entry via `gio launch` and a command from a new shell with an updated PATH. `tests/install-test.sh` also checked optional autostart, removal and preservation of an unrelated file.
- On macOS, `window_probe` measured (1420, 49), matching the work area calculation. SDL reported scale 2, pinning enabled and no focus. This test used a separate passive window.
- The [screenshots](screenshots/) show the picker, three running styles, pause, settings and expiry. The app renderer used controlled time at 2× scale. On macOS the `capture` target writes BMP files to `/tmp`. These were converted to PNG for delivery. The Sway images are actual desktop captures. The icon was also checked at 16 and 32 px.

## Resource use

`tests/smoke.sh` sampled `ps` four seconds into the picker and five seconds after starting a 15-minute countdown. RSS is in KiB. CPU percentages include startup and on Linux represent averages over the process lifetime. The environments are not directly comparable.

| Environment | Picker CPU | Picker RSS | Running CPU | Running RSS |
| --- | ---: | ---: | ---: | ---: |
| Mac ARM64 | 3.0% | 78,672 | 0.0% | 77,712 |
| Linux ARM64 VM | 0.9% | 96,048 | 0.5% | 96,400 |
| Emulated Linux x64 | 63.7% | 218,844 | 31.2% | 218,488 |

The x64 figures include emulation. On the Mac, cumulative CPU time rose from 0.17 to 0.18 seconds over five seconds. At the time of measurement the running display refreshed every 500 ms and at minute changes, with faster updates during short transitions. The app waited for events while idle. Linux also checked shortcuts every 100 ms. Hidden countdowns required no rendering.

## Limitations

Custom controls lack individual UI Automation, VoiceOver and AT-SPI objects. At expiry the window title is “Restart”. Screen readers may miss its button role. Keyboard access depends on window focus. Reduced motion follows system settings on macOS and Windows and GNOME settings when available on Linux. Otherwise Linux transitions are disabled. Settings may exceed small work areas at high DPI.

Hardware checks remain for monitor removal, sleep past expiry, missing audio devices, mute and chime volume. Late sound suppression uses the gap between loop wakeups and the delay past the deadline. Very short sleep intervals can resemble normal waiting. Pinning excludes lock screens, exclusive fullscreen and secure dialogs.
