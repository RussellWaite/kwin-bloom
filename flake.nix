{
  description = "KWin Window Bloom effect";
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/26.11";
  outputs = { self, nixpkgs }: let
    system = "x86_64-linux";
    pkgs = import nixpkgs { inherit system; };
  in {
    packages.${system}.default = pkgs.callPackage ./package.nix {};
    nixosModules.default = { pkgs, ... }: {
      environment.systemPackages = [ (pkgs.callPackage ./package.nix {}) ];
    };
  };
}
