{ lib, stdenv, kdePackages, cmake, ninja, pkg-config, libepoxy, wayland, libdrm }:
stdenv.mkDerivation {
  pname = "kwin-bloom";
  version = "0.2.0";
  src = lib.cleanSource ./.;
  nativeBuildInputs = [ cmake ninja pkg-config kdePackages.extra-cmake-modules ];
  buildInputs = (with kdePackages; [ kwin qtbase qtdeclarative kconfig kcoreaddons kconfigwidgets kglobalaccel kcmutils ki18n kwindowsystem kdecoration ]) ++ [ libepoxy wayland libdrm ];
  dontWrapQtApps = true;
  meta = { description = "Per-window colour-preserving bloom for KWin"; license = lib.licenses.gpl2Plus; platforms = lib.platforms.linux; };
}
