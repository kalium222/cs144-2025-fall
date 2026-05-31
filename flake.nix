{
  description = "cs144 lab env";

  inputs.nixpkgs.url = "github:nixos/nixpkgs?ref=nixos-25.11";

  outputs =
    { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
    in
    {
      devShells.${system}.default = pkgs.mkShell {
        name = "cs144-lab";
        packages = with pkgs; [
          cmake
          clang-tools
          pkgconf
        ];
        shellHook = ''
          command -v zsh > /dev/null 2>&1 && export SHELL=`command -v zsh`
          exec zsh
        '';
      };
    };
}
