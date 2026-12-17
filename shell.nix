# Tools for building, testing and linting: nix-shell
# Pinned, so that the formatter gives the same result everywhere.
{
  pkgs ? import (fetchTarball "https://github.com/NixOS/nixpkgs/archive/b6018f87da91d19d0ab4cf979885689b469cdd41.tar.gz") { },
}:
pkgs.mkShell {
  packages = with pkgs; [
    arduino-cli
    clang-tools
    cppcheck
    esptool
    gcc
    gnumake
    ruff
    (python3.withPackages (p: [ p.pillow ]))
  ];
}
