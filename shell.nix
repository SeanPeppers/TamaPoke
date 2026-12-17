# Tools for building, testing and linting: nix-shell
{
  pkgs ? import ./nixpkgs.nix,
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
