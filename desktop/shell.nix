# Tools for building the desktop game: nix-shell desktop/shell.nix
# Both programs are static, so that they run anywhere without installing anything.
{
  pkgs ? import ../nixpkgs.nix,
}:
let
  linux = pkgs.pkgsStatic;
  windows = pkgs.pkgsCross.mingwW64;
  mcf = windows.windows.mcfgthreads;
in
pkgs.mkShellNoCC {
  packages = [
    pkgs.python3
    pkgs.wayland-scanner
  ];
  LINUX = "${linux.stdenv.cc}/bin/${linux.stdenv.cc.targetPrefix}";
  WINDOWS = "${windows.stdenv.cc}/bin/${windows.stdenv.cc.targetPrefix}";
  WAYLAND_FLAGS = "-I${pkgs.lib.getDev linux.wayland}/include -L${pkgs.lib.getLib linux.wayland}/lib -L${pkgs.lib.getLib linux.libffi}/lib -lwayland-client -lffi";
  MCF_FLAGS = "-isystem ${pkgs.lib.getDev mcf}/include -L${pkgs.lib.getLib mcf}/lib";
  MINIZ = pkgs.miniz.src;
  WAYLAND_PROTOCOLS = "${pkgs.wayland-protocols}/share/wayland-protocols";
  WLR_PROTOCOLS = "${pkgs.wlr-protocols}/share/wlr-protocols";
}
