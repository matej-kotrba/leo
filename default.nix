{ pkgs ? import <nixpkgs> {} }:
with pkgs;
stdenv.mkDerivation {
  pname = "minutka";
  version = "0.1.0";
  src = lib.cleanSourceWith {
    src = ./.;
    filter = path: type: !(builtins.elem (baseNameOf path) [ "dist" "win" "build" ]);
  };
  nativeBuildInputs = [ cmake pkg-config wayland-scanner ];
  buildInputs = [ xorg.libX11 xorg.libXext xorg.libXcursor xorg.libXi
    xorg.libXrandr xorg.libXfixes xorg.libXScrnSaver libxkbcommon wayland
    wayland-protocols alsa-lib libGL dbus glib ];
  cmakeFlags = [ "-DSDL_X11_SHARED=OFF" "-DSDL_WAYLAND_SHARED=OFF" "-DSDL_ALSA_SHARED=OFF" ];
  doCheck = true;
  installPhase = ''
    install -Dm755 minutka $out/bin/minutka
    install -Dm644 ../seal.png $out/share/icons/hicolor/1024x1024/apps/minutka.png
    install -Dm644 ../minutka.desktop $out/share/applications/minutka.desktop
    substituteInPlace $out/share/applications/minutka.desktop --replace-fail Exec=minutka Exec=$out/bin/minutka
  '';
}
