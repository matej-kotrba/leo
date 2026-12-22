---
name: verify-leo
description: Verify the leo countdown timer (native macOS SDL desktop app) end to end, both behavior and looks. Use after changing anything in src/, assets/ or CMakeLists.txt, before a release, or when asked to check the app for bugs or visual glitches.
---

# Verify leo

Two passes. Do both.

1. **Look pass** (offscreen): every state x style x theme x size through the app's own `paint()`.
2. **Live pass**: a private copy of the real app, driven by keyboard and command line.

macOS only. Needs `orca` with Accessibility and Screen Recording permission, plus Command Line Tools. All commands run from the repo root:

```sh
V=.claude/skills/verify-leo/scripts/verify.sh
```

## Launch

```sh
$V build                 # copies src/ to build/verify/work and compiles; 1-3 min the first time
$V launch                # ready when it prints "OK pid=..."
$V stop                  # always run this when done
```

The copy has its own lock, settings folder and bundle ID, so the user's running leo is safe. Never `pkill leo`.

`build` changes two things in the copy, and only there: the lock directory, and "close the panel on focus loss" is turned off (Orca focuses the window only for the instant of each key press).

Run one instance at a time, or set a distinct `LEO_RUN` for separate evidence folders (the lock is still shared, so they cannot run at once).

`launch "<settings>" [--fast]` seeds preferences. Fields in order:
`choice style color size screen anchor top volume mute key mods margin`.
The default is `2 0 0 1 0 2 1 20 1 0 3 16`: 15 min, Ring, Mint, 100 %, right, **muted**, **global shortcut off**.
`--fast` runs the clock 30x, so 5 minutes takes 10 s.

## Doctor

```sh
$V doctor
```

## Drive

| Command | Does |
| --- | --- |
| `$V key Tab 3` | Key presses (`Tab`, `Shift+Tab`, `Return`, `Space`, `Escape`, arrows, `Alt+K`) |
| `$V cli 15`, `$V cli --toggle` | Second launch of the same copy |
| `$V shot name 332x134` | Screenshot, and fail if the window is not that size |
| `$V state` | Saved preferences line |

**Give `shot` an expected size after every step that changes state.** Key delivery is not guaranteed: a press can be lost while another app is in front. A size mismatch means stop, relaunch and retry that journey once. If it fails twice, investigate it as a bug.

Mouse clicks and hover do not work in the background. Do not move the user's pointer.

Window sizes in points at 100 %:

| State | Size |
| --- | --- |
| Picker | 340x170 |
| Ring / Capsule / Blocks | 76x76 / 176x52 / 132x42 |
| Controls open (running or paused) | 332 x (timer height + 58) |
| Finished / with Change time | 52x52 / 180x110 |
| Settings | 418 x (timer height + 510) |
| Hidden | `hidden` |

## Look pass

```sh
$V render                          # 243 PNGs, each on a light and a dark desktop
swift .claude/skills/verify-leo/scripts/sheet.swift out.png a.png b.png   # contact sheet
```

Make one sheet per style, one per theme and one for sizes, and **read every sheet**. Then crop and enlarge anything doubtful with `sips -c H W --cropOffset Y X` and `sips -z`. Sheets shrink small defects out of sight, so enlarge at least one empty, partial and full segment, and one label with descenders.

Judge: stray pixels, clipping, overlap, uneven spacing or alignment, contrast on both desktops, crowding at 80 %, consistency between styles.

## Evidence

Everything goes to `build/verify/evidence/<LEO_RUN or default>/` and survives `stop`. A proof is a screenshot before the action and after it, plus `$V state` when a setting should persist. Report each feature as passed, failed or **not verified**, with the file name. A skipped path is never a pass.

## Cleanup

`$V stop` kills only the PID this run started and deletes its private settings. Evidence stays.

## Feature map

[features/README.md](features/README.md). Run every file for a full check.
