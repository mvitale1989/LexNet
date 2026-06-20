{
  name = "Testing testers";
  nodes = {
    n1 = { pkgs, ... }: {
      lexnet.install = true;
      virtualisation.cores = 6;
    };
  };
  node.pkgsReadOnly = false;
  enableDebugHook = true;
  interactive.sshBackdoor.enable = true;

  # TODO implement: add to nsswitch, give an identity, check that it resolves
  testScript = ''
    start_all()
    n1.wait_for_unit("multi-user.target")
    n1.succeed("which lexnet-resolve")
    n1.succeed("which lexnet-configure")
  '';
}
