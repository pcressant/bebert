{
  description = "bebert : voix française à formants pour Speech Dispatcher";
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.05";
  outputs = { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" ];
      each = nixpkgs.lib.genAttrs systems;
    in {
      packages = each (system: rec {
        bebert = import ./default.nix { pkgs = nixpkgs.legacyPackages.${system}; };
        default = bebert;
      });
      nixosModules.default = import ./nix/module.nix;
      devShells = each (system:
        let pkgs = nixpkgs.legacyPackages.${system}; in {
          default = pkgs.mkShell {
            packages = with pkgs; [ gcc gnumake pkg-config speechd libxml2 python3 ];
          };
        });
    };
}
