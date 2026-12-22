# Picker and command line

Six durations, chosen by keyboard or given on the command line.

## Sub-features

- `pick-keys` arrows move a focus ring, Return starts.
- `pick-cli` `leo 60` starts when idle and is ignored while running.
- `pick-bad` an invalid argument exits 2 with usage.
- `pick-relaunch` launching again shows the running timer, not a second one.

## How to get to it (user POV)

- Open leo. Run `leo <minutes>` in a terminal.

## Driving it with verify.sh

Preconditions: `$V launch`.

- **Picker.** `$V shot picker 340x170`: 15 is filled.
- **Move.** `$V key Right`, `$V shot focus 340x170`: ring on 30.
- **Start.** `$V key Return`, `$V shot running 76x76`: shows 30.
- **Ignored while running.** `$V cli 60` prints `exit=0`; `$V shot still 76x76` still shows 30.
- **Bad argument.** `$V cli abc` prints usage and `exit=2`.
- **From idle.** Relaunch, `$V cli 60`, `$V shot cli 76x76` shows 60 and `$V state` starts with `5`.

## Gotchas

- The dark filled cell is the last used duration, not the keyboard focus.
