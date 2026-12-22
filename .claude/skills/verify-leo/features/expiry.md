# Expiry

At zero the timer becomes a round restart button; Change time returns to the picker.

## Sub-features

- `exp-done` the restart button appears.
- `exp-restart` restarts the same duration.
- `exp-change` returns to the picker.
- `exp-hidden` expiring while hidden stays hidden and shows restart on return.

## How to get to it (user POV)

- Let a countdown reach zero.

## Driving it with verify.sh

Preconditions: `$V launch "$F" --fast`, `$V key Return`.

- **Done.** `sleep 12`, `$V shot done 52x52`.
- **Restart.** `$V key Return`, `$V shot again 76x76`.
- **Change time.** From done: `$V key Tab`, `$V shot more 180x110`, `$V key Right`, `$V key Return`, `$V shot picker 340x170`.
- **Hidden expiry.** Before expiry: `$V key Tab`, `$V key Right 2`, `$V key Return`; `sleep 12`; `$V shot gone hidden`; `$V cli --toggle`; `$V shot back 52x52`.

## Gotchas

- "Change time" is the journey most often hit by a lost key press.
- With `--fast`, open and hide within 10 s.
