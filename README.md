# leo 0.1

A floating countdown timer that works offline without an account or system notifications.

Choose 5, 10, 15, 30, 45 or 60 minutes. Use the arrow keys to select a duration and Enter or Space to start. Tab and Shift+Tab move between controls. Open the three-dot menu for settings or to quit.

Hover over the timer for about 180 ms, click it or press Tab while the window has focus to show the controls. Press Esc to close them. Pause freezes the countdown. Stop returns to the duration picker. You can drag the widget in regular window mode. When time runs out, click the arrow to restart or hover to change the duration.

Changing styles preserves the remaining time. The percentages below the gallery preview progress. Those below the colors adjust the widget size. Click the monitor and margin buttons to cycle through their values.

**Ctrl + Alt + M** toggles visibility (Control + Option + M on macOS). To change it, click the shortcut in Settings and press Ctrl or Alt with a letter A–Z, optionally adding Shift. Choose Disable or Default to turn it off or reset it.

On Wayland, the desktop portal manages shortcuts. If registration fails, bind `leo --toggle` or its absolute path in your system settings. For Hyprland, use `bind = CTRL ALT, M, exec, leo --toggle`. The app leaves your configuration untouched.

## Project resources

- [Product specification](PRODUCT_SPEC.md)
- [Verification results and limitations](VERIFICATION.md)
- [Screenshots](screenshots/)

## Commands

```sh
leo
leo 15
leo --toggle
```

Launching leo again shows the existing window. A number starts a countdown only when choosing a duration or after the timer finishes. With no running instance, `--toggle` does nothing. Invalid arguments return exit code 2.

Quitting discards the countdown. Preferences survive uninstall in the SDL user data folder under `leo/leo/settings`. The default base directories are `~/.local/share` on Linux, `AppData/Roaming` on Windows and `~/Library/Application Support` on macOS.

## Installation

### macOS

Extract the archive and run leo.app directly or drag it to Applications. The bundle targets macOS 13 or later and uses an ad hoc signature without Developer ID or notarization. For command-line access after installing in /Applications, add a symlink in your PATH.

```sh
mkdir -p "$HOME/.local/bin"
ln -s /Applications/leo.app/Contents/MacOS/leo "$HOME/.local/bin/leo"
```

To start at login, add leo to Login Items in System Settings. To uninstall, quit leo, remove its login item, then delete the bundle and any symlink you created.

### Windows

On 64-bit Windows 10 or 11, choose x64 or ARM64 for your processor and run `leo.exe`. Compatibility is unverified. To build the installer, place the executable beside `leo.iss` and run `ISCC.exe leo.iss` with Inno Setup 6. The installer adds a Start menu entry and offers a desktop shortcut, a user PATH entry and startup at login. Remove it through Installed Apps or delete the portable executable. The installer is untested.

### Linux

Extract the archive for your architecture and run `./leo`. The original build was tested on Debian 12. It requires glibc 2.36, X11, libwayland-client and GIO/GLib even when using only one backend. See ldd.txt for startup dependencies. SDL loads additional graphics, audio and system drivers as needed. The timer works without audio.

```sh
./install.sh
# or start at login
./install.sh autostart
command -v leo
# remove from the same extracted directory
./install.sh remove
```

The installer uses ~/.local/bin and XDG directories. Follow its shell-specific PATH instructions and open a new terminal if needed. Removal preserves modified binaries and icons and leaves PATH unchanged.

On NixOS, run `nix-build default.nix` from the source directory and launch `./result/bin/leo`, or add `(pkgs.callPackage ./default.nix {})` to your user packages. This definition depends on local nixpkgs and is untested.

## Building from source

Use CMake 3.22+ and C++20. The source includes SDL 3.2.20, stb_truetype and the font and icon embedded in assets.h. Builds require no downloads. See linux-build.sh for Debian development packages. The script expects a disposable container with sources in /src and output in /out. GIO enables portal support. wayland-scanner and wayland-client enable the custom surface.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 4
ctest --test-dir build -C Release --output-on-failure
cmake --build build --target window_probe
```

On macOS with Command Line Tools, add `-DCMAKE_OSX_ARCHITECTURES='arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0` when configuring. Sign locally with `codesign --force --sign - build/leo.app`.

For Visual Studio 2022, use separate build directories with `-A x64` or `-A ARM64`. The project uses the static MSVC runtime. To cross-compile from macOS, add LLVM-MinGW 20250613 UCRT's bin directory to PATH and run the following commands.

```sh
arch=x86_64 # or aarch64
target=$arch-w64-mingw32
cmake -S . -B "win-$arch" -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR="$arch" \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER="$target-clang" \
  -DCMAKE_CXX_COMPILER="$target-clang++" -DCMAKE_RC_COMPILER="$target-windres"
cmake --build "win-$arch" -j 4
llvm-objdump -p "win-$arch/leo.exe"
```

## Sources and licenses

- SDL 3.2.20 from sdl.org uses the zlib license in SDL3-3.2.20/LICENSE.txt. Source tar.gz SHA-256 is 467600ae090dd28616fa37369faf4e3143198ff1da37729b552137e47f751a67.
- stb_truetype from nothings/stb is available under MIT or in the public domain. See the end of the header.
- Comfortaa from google/fonts, ofl/comfortaa. The static 700 weight generated with fontTools uses the internal name MinutkaRounded to respect the reserved font name. See OFL.txt for SIL OFL 1.1.
- The seal icon comes from page one of the original Minutka.pdf, with transparent corners for system icons. Rights remain with the original owners.
- layer.xml from swaywm/wlr-protocols includes its license. The namespace argument was renamed to app_namespace for C++ compatibility.
- Packages include additional license texts. The author has not assigned a public license to leo's own source code.
