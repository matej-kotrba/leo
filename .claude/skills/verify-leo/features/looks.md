# Looks

Every state should read cleanly on light and dark desktops.

## Sub-features

- `look-states` picker, full, half, last 30 s, controls, paused, done, settings.
- `look-variants` 3 styles x 3 themes x 3 sizes.

## How to get to it (user POV)

- Any use of the app.

## Driving it with verify.sh

Preconditions: `$V build`.

- **Render.** `$V render` writes `<state>_<style>_<theme>_<size>.png` under `evidence/<run>/render/`.
- **Sheets.** `swift .claude/skills/verify-leo/scripts/sheet.swift ring.png render/{full-60,half,last30s,expanded,paused,done,done-expanded}_ring_mint_100.png`; repeat for capsule, blocks, other themes, 80 and 125, and settings.
- **Zoom.** `sips -c 50 110 --cropOffset 45 185 render/half_blocks_mint_125.png --out nub.png && sips -z 300 660 nub.png` enlarges the empty segments.

## Gotchas

- Renders skip the window shape and the transitions. Compare a few live `shot`s against them.
- Comfortaa's "p" looks like a rho. That is the font, not a clipping bug.
