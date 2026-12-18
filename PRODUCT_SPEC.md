# leo product specification and implementation brief

Build a working native desktop application called leo. First verify window behavior on the target systems, then deliver a buildable project, tests and packages. This brief is self-contained and assumes no prior conversation.

## Purpose

Before starting work, I want to decide how much time to spend on it. While writing in an editor or reading in a browser, a glance at the top of the screen should tell me whether I have most of my time left, about half or just a little. The timer must never interrupt typing. The last ten seconds should feel as calm as the first ten.

## From launch to the next countdown

Show six rounded cells in two rows of three under “How many minutes?”. Put 5, 10 and 15 on top and 30, 45 and 60 below. Clicking a cell or pressing Enter on the selection starts immediately. Arrow keys move the selection. Highlight the last duration used, initially 15. Omit custom times, sliders, scroll-wheel adjustments and extensions during a countdown.

The picker becomes a floating widget. After about 180 ms of hovering, expand the controls toward the interior of the screen. Offer Pause or Resume, Stop, Hide and Settings. Put Quit in the menu. Keep the panel open as the pointer moves onto its buttons. When the pointer leaves the entire area, wait 300 ms before collapsing unless keyboard focus remains inside. Support click and keyboard access. The visible area always catches clicks. Dragging the body moves the window where supported. Hovering must leave typing in another app uninterrupted.

Pause freezes the number and indicator and adds a small pause symbol. Resume continues from the exact remaining time. Stop returns silently to the picker. Treat the last minute like any other. At expiry replace the widget with a compact circular arrow button with the accessible name “Restart”. One click starts the same duration again. On hover also offer “Change time”. Never restart automatically.

## Hiding without stopping

Use **Ctrl + Alt + M** on Windows and Linux and **Control + Option + M** on macOS. Let users record another combination, disable it or restore the default. Verify registration. On conflict keep the working shortcut and suggest another. Ignore key repeats.

Visibility is independent of the countdown. A hidden widget catches no clicks, reserves no space and keeps time. Restore its position and current state without taking focus. If it expires while hidden, respect sound settings, keep the window hidden and show Restart on return.

Test the GlobalShortcuts portal on Wayland. If registration fails, explain how to bind `leo --toggle` in the user's desktop environment. Relaunching must always restore the existing timer without creating a second one.

## Timer styles

All styles use standalone borderless floating windows. Include three equally prominent live previews in the first release. Select Ring initially. Allow switching during a countdown and remember the last choice. Keep the time and anchor unchanged when switching.

**Capsule** is about 176 × 52 logical pixels with a 26 px radius. Place a number around 26 px high on the left and ten small rounded vertical segments on the right. Omit titles, units, logos and persistent buttons. Keep three digits readable even at the smallest size.

Numeric styles round remaining minutes up. Show 25 at 24 minutes 59 seconds, 24 at exactly 24 minutes and 1 from 60 seconds through the last fraction of a second. Show zero only at expiry. Keep long durations in minutes.

Draw the exact fraction of time remaining independently of minute rounding. Capsule empties from the right, with the rightmost active segment draining smoothly from top to bottom. After 7 minutes 30 seconds of a 15-minute countdown, show 8 and five full segments. With 30 seconds left, show 1 and one third of the last segment. Keep animation speed and color steady through the end.

**Ring** is about 76 px across. Center the number inside a thin ring with rounded ends. The empty track grows clockwise from twelve o'clock. At halfway the left semicircle remains.

**Blocks** is a purely graphical window about 132 × 42 px. Ten equal rounded squares drain from the right as in Capsule. Omit numbers and units in every state, including the final minute and expiry. Replace the blocks with the same restart arrow as the other styles. Let users compare all three previews at full time, halfway and 5% remaining without changing the real countdown.

## Visual design and settings

Draw inspiration from the playful geometry of Nothing products. Give leo its own character through segment spacing, rounded ends and legible digits. Use Comfortaa Bold with Czech diacritics or a similar rounded font. Verify embedding rights and include the license. Reserve stable digit space so transitions from 100 to 99 and 10 to 9 never shift the indicator or window. Match the visual weight of the number to the filled indicator.

| Theme | Background | Text | Fill | Empty track |
| --- | --- | --- | --- | --- |
| Mint (default) | #E5F4EB | #203A33 | #39816A | #C9DED4 |
| Apricot | #FCE8DA | #482F29 | #B96143 | #EBCDBF |
| Lilac | #EEE9FC | #352D50 | #7963BA | #D8CFED |

Use one theme at a time. Check readability on light and dark desktops. Add a subtle outline. Avoid glass effects, gradients, heavy shadows and flashing. Use about 93% opacity for the pastel background and full opacity for text, symbols and progress. Fall back to an opaque pastel background when transparency is unavailable.

Group settings under Appearance, Position, Sound and Shortcut. Offer indicator styles, theme swatches, sizes of 80%, 100% and 125%, monitor selection, top-left, top-center and top-right anchors and an Always on top toggle. Default to the upper right with a 16 logical pixel inset from the work area, clear of the system bar. Preview changes immediately without restarting. Keep every action keyboard accessible and show focus in the panel.

## Motion and mascot

Preserve the impression of one object. Fade the other cells while the selected cell becomes the widget. Slide controls out gently, slowing down with up to 3% overshoot before settling. To hide, move 8 px toward the edge while shrinking and fading. Reverse on return. Use transitions of roughly 180–300 ms and reverse smoothly during rapid toggling. Respect system reduced motion settings. Keep digits stable and the mascot still. Avoid special motion at expiry.

The approved icon shows a dark plum swimming seal on a rounded lilac square. Preserve the curved body, forked tail on the left, cream belly and bubble above the snout on the right. Use leo as the working name. Show the icon in the system and duration picker. Leave the countdown area for digits and progress. Check the silhouette at 16 and 32 px and simplify facial details if necessary.

The first three pages of the [original design PDF](https://chatgpt.com/library?file_id=libfile_fde3_f-ff3d7d7d529081918d03cd4a5f87bb24_2d7f8e8ca8a481918a79e44d655af852\&account_id=personal) contain the selected icon and control previews.

## Sound

At zero play a soft two-note chime once, for example C5 and E5 spaced 150 ms apart with a gentle attack and a total duration including decay of at most 0.8 seconds. Start at 20% app volume. Offer Mute, volume and Play sample. Omit ticking, final warnings, system notifications and pop-ups. Keep counting without an audio device.

## Implementation and platform risks

Prefer C++20, CMake and statically linked SDL3. Keep the implementation small with custom shapes and lightweight, statically linked font rasterization. Embed the font, icon and sound or synthesize the sound. Support keyboard control of cells and buttons. Document specific accessibility limitations of custom drawing.

Separate timing from rendering, preference storage and platform window handling. First verify transparent corners, scaling, position, pinning above ordinary windows and typing in another app. Updates and expiry must never activate the widget. Explicitly opening Settings may focus the panel. Exclude lock screens, system dialogs and exclusive fullscreen from overlay requirements.

Prioritize Windows and Linux. Verify topmost behavior without activation on Windows and window manager compliance on X11. On Wayland focus on Hyprland. For compatible compositors test a dedicated anchored wlr-layer-shell surface that reserves no space and requests no keyboard focus in passive mode. The panel may use a separate regular window. Verify whether changing an existing SDL window flag is sufficient. Offer anchors and margins where movement is restricted. Where pinning is unavailable, use a regular window and explain the limitation and any applicable window rule in Settings. Leave compositor configuration untouched. Address macOS after verifying both primary platforms.

## Accuracy and resource use

Calculate remaining time from a deadline using a monotonic clock that includes suspend time or a platform equivalent. System clock changes must have no effect. Recalculate on wake. If the deadline passed during sleep, show zero without a delayed sound. Paused timers remain unchanged through sleep.

Wait for input or the next visible change. Avoid a continuous game loop. While paused or finished, redraw only on events. Measure CPU and memory while idle and running. Save settings locally in the user's configuration directory. Allow startup with corrupt settings. Move the widget to an available display after monitor removal. Discard unfinished countdowns on process exit.

## Distribution

Build separately for each OS and architecture. Portable builds must run directly without installation, internet access, an adjacent data folder or manual runtime installation. Link third-party dependencies statically wherever licenses and platforms permit. OS libraries are acceptable. Document actual dynamic dependencies and minimum supported environments.

- **Windows** — Supply a standalone GUI-only `leo.exe` with static MSVC runtime throughout its dependencies and no bundled third-party DLLs. An optional per-user installer creates a Start menu entry and offers a desktop shortcut and user PATH integration.
- **Linux** — Supply a `leo` executable and per-user installation in `~/.local/bin` with a desktop entry and icon in XDG directories. Check PATH and offer shell-specific instructions if needed. Provide a NixOS package or flake with command and desktop entry. Test separately outside conventional FHS distributions.
- **macOS** — Deliver a portable `leo.app` and optional `leo` command symlink. Distinguish locally verified builds from signed and notarized releases.

The `leo` command and launcher open the picker or restore the existing instance without losing state. `leo 15` starts only when inactive. Accept only the six preset lengths. `leo --toggle` toggles an existing instance. Give clear errors for invalid arguments. Register in the application menu. Optional login startup opens the picker and defaults to off. No system service or persistent helper is needed. Uninstall only the app's own shortcuts and PATH changes, preserving unrelated entries.

## Deliverables and acceptance checks

Provide sources, reproducible build commands, installation and removal instructions, licenses, controlled-clock tests and screenshots of the picker, running timer, pause and expiry. For each platform distinguish tested behavior, available builds and outstanding limitations. Mark untested platforms accordingly.

- Verify all six durations, including 60 displayed in minutes. From 61 to 60 seconds only the regular number and progress should change. Test pause, manual stop, a single completion sound, restart, hiding while running and paused, hidden expiry, shortcut conflicts and restoration through the launcher.
- Switch between ordinary windows while typing in an editor and let the timer expire. On supported systems the widget stays visible and the editor receives every keystroke.
- Check 100%, 150% and 200% scaling, monitor removal, missing audio, mute and waking after the deadline.
- Test the portable build on a clean system without developer tools. Launch the installed build from the application menu and a fresh terminal.

Limit the first release to one countdown. Omit accounts, network services, statistics, tasks, automatic Pomodoro cycles and reminders.
