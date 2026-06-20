{
  inputs = {
    # TODO revert to official nixpkgs after PR is merged
    nixpkgs.url = "github:mvitale1989/nixpkgs/update-netplan-1.2.1";
    flake-utils.url = "github:numtide/flake-utils";
  };
  outputs = {self, nixpkgs, flake-utils, ...}:
    let
      supportedSystems = with nixpkgs.lib.platforms; nixpkgs.lib.lists.intersectLists linux (x86_64 ++ aarch64 ++ riscv64);
    in
    flake-utils.lib.eachSystem (supportedSystems) (system:
      let pkgs = nixpkgs.legacyPackages.${system}; in
      {
        packages.default = pkgs.callPackage ./lexnet/. {};
        checks.default = pkgs.testers.runNixOSTest ((import ./nixos/test.nix) // {
          # Inject flake-provided modules and packages
          extraBaseModules = { config, ... }: {
            imports = [self.nixosModules.default];
            nixpkgs.overlays = [self.overlays.default];
          };
        });
      }
    )
    // flake-utils.lib.eachDefaultSystemPassThrough(system: {
        nixosModules.default = import ./nixos/default.nix;
        overlays.default = (f: p: { lexnet = self.packages.${system}.default; });
      }
    );
}
