# leo

A floating countdown timer that works offline without an account or system notifications.

## Download

Open [GitHub Releases](https://github.com/matej-kotrba/leo/releases) and choose a file under **Assets**. The prebuilt files appear after the first version tag is published. GitHub's **Source code** archives require a compiler.

| Platform | Download |
| --- | --- |
| [Windows](#windows) on Intel or AMD | `leo-windows-x64-Setup.exe` or portable `leo-windows-x64.exe` |
| [Windows](#windows) on ARM | `leo-windows-arm64-Setup.exe` or portable `leo-windows-arm64.exe` |
| [macOS](#macos) on Apple silicon or Intel | `leo-macos-universal.dmg` |
| [Linux](#linux) on x86_64 or ARM64 | `leo-linux-x64.tar.gz` or `leo-linux-arm64.tar.gz` |

## Using leo

Choose 5, 10, 15, 30, 45 or 60 minutes. Use the arrow keys to select a duration and Enter or Space to start. Tab and Shift+Tab move between controls. In Settings, the arrow keys move to the nearest control in that direction. Open the three-dot menu for settings or to quit.

Hover over the timer for about 180 ms, click it or press Tab while the window has focus to show the controls. Press Esc to close them. Pause freezes the countdown. Stop returns to the duration picker. You can drag the widget in regular window mode, also to another monitor. It stays there after a restart until you pick a monitor, side or margin in Settings. When time runs out, click the arrow to restart or hover to change the duration.

Changing styles preserves the remaining time. The buttons below the gallery preview progress. Those below the colors adjust the widget size. Click the monitor and margin buttons to cycle through their values. Drag the volume bar or use its buttons. Play sample is audible even when muted. Quit asks once more during a countdown.

**Ctrl + Alt + M** toggles visibility (Control + Option + M on macOS). To change it, click the shortcut in Settings and press Ctrl or Alt with a letter A–Z, optionally adding Shift. Choose Disable or Default to turn it off or reset it.

On Wayland, the desktop portal manages shortcuts. If registration fails, bind `leo --toggle` or its absolute path in your system settings. For Hyprland, use `bind = CTRL ALT, M, exec, leo --toggle`. The app leaves your configuration untouched.

## Project resources

- [Product specification](docs/PRODUCT_SPEC.md)
- [Verification results and limitations](docs/VERIFICATION.md)
- [Screenshots](docs/screenshots/)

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

On macOS 13 or later, open the disk image, drag `leo.app` to Applications and eject the image. You can also copy the app to another folder. The app has an ad hoc signature without Developer ID or notarization, so Gatekeeper may block it. For command-line access after installing in /Applications, add a symlink in your PATH.

```sh
mkdir -p "$HOME/.local/bin"
ln -s /Applications/leo.app/Contents/MacOS/leo "$HOME/.local/bin/leo"
```

To start at login, add leo to Login Items in System Settings. To uninstall, quit leo, remove its login item, then delete the bundle and any symlink you created.

### Windows

On 64-bit Windows 10 or 11, download the **Setup** file for your processor and double-click it. The wizard installs leo for your account without administrator privileges.

1. Keep the suggested folder or choose another location.
2. Choose whether to create a desktop shortcut, start leo when you sign in, or add it to your PATH. All three are off by default.
3. Click **Install**, then **Finish**. Leave **Launch leo** checked to open the timer immediately.

Setup always adds leo to the Start menu. To open it later, press the Windows key, type `leo` and press Enter. To uninstall, use **Settings → Apps → Installed apps**.

For portable use, double-click the executable without `-Setup`. You can rename it to `leo.exe` for the command examples above. Delete it to remove it. Windows builds are unsigned. The installer and ARM64 runtime have not been verified locally.

### Linux

Extract the archive, open the extracted `leo` folder and run `./leo` directly or use the included installer below. Releases target Debian 12 with glibc 2.36, X11, libwayland-client and GIO/GLib even when using only one backend. See ldd.txt for startup dependencies. SDL loads additional graphics, audio and system drivers as needed. The timer works without audio.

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

Use CMake 3.22+ and C++20. The source includes SDL 3.2.20, stb_truetype and the font and icon embedded in src/assets.h. Builds require no downloads. See scripts/linux-build.sh for Debian development packages. The script expects a disposable container with sources in /src and output in /out. GIO enables portal support. wayland-scanner and wayland-client enable the custom surface.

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

For a local Windows installer, place the built `leo.exe` in `packaging/windows/` and run `ISCC.exe packaging/windows/leo.iss` from the project root with Inno Setup 6.

## Publishing a release

[release-please](https://github.com/googleapis/release-please) manages versions from [Conventional Commits](https://www.conventionalcommits.org). Pushing `feat:` or `fix:` commits to `main` opens or updates a release pull request with the next version and changelog. Merging it tags the version, creates the GitHub Release and builds the packages. The repository setting **Actions > General > Allow GitHub Actions to create and approve pull requests** must be enabled.

The [release workflow](.github/workflows/release.yml) uses the tag for the app and installer version. It runs CTest on Windows x64, macOS and both Linux architectures. Windows ARM64 is cross-compiled. Linux also runs the X11 smoke test and checks installation and removal. Packages are attached to the release only after every build succeeds. If a build fails, rerun the failed jobs. Running the workflow manually builds the packages without publishing them. Check [Actions](https://github.com/matej-kotrba/leo/actions) for build logs.

## Sources and licenses

- SDL 3.2.20 from sdl.org uses the zlib license in third_party/SDL3-3.2.20/LICENSE.txt. Source tar.gz SHA-256 is 467600ae090dd28616fa37369faf4e3143198ff1da37729b552137e47f751a67.
- stb_truetype from nothings/stb is available under MIT or in the public domain. See the end of the header.
- Comfortaa from google/fonts, ofl/comfortaa. The static 700 weight generated with fontTools uses the internal name MinutkaRounded to respect the reserved font name. See assets/OFL.txt for SIL OFL 1.1.
- The seal icon comes from page one of the original Minutka.pdf, with transparent corners for system icons. Rights remain with the original owners.
- src/platform/layer.xml from swaywm/wlr-protocols includes its license. The namespace argument was renamed to app_namespace for C++ compatibility.
- Packages include additional license texts. The author has not assigned a public license to leo's own source code.
