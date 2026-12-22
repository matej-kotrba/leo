{ pkgs ? import <nixpkgs> {} }:
with pkgs;
stdenv.mkDerivation {
  pname = "leo";
  version = "0.1.1"; # x-release-please-version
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
    install -Dm755 leo $out/bin/leo
    install -Dm644 ../assets/seal.png $out/share/icons/hicolor/1024x1024/apps/leo.png
    install -Dm644 ../packaging/linux/leo.desktop $out/share/applications/leo.desktop
    substituteInPlace $out/share/applications/leo.desktop --replace-fail Exec=leo Exec=$out/bin/leo
  '';
}
