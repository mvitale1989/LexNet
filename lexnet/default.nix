{
  pkgs,
  stdenv,
  openssl,
  pkg-config,
  makeWrapper,
  ...
}:

stdenv.mkDerivation (finalAttrs: {
  pname = "lexnet";
  version = "0.0.1";

  src = builtins.path {
    name = "lexnet";
    path = ./.;
  };

  nativeBuildInputs = [ pkg-config makeWrapper ];
  buildInputs = [ openssl ];
  makeFlags = [ "PREFIX=$(out)" ];

  postInstall = ''
    wrapProgram $out/bin/lexnet-configure \
      --prefix PATH : "${pkgs.lib.makeBinPath (with pkgs; [ systemd coreutils envsubst netplan openssl cfssl jq step-cli avahi ])}" \
      --prefix PATH : "$out/bin"
  '';

  meta = {
    mainProgram = "lexnet-resolve";
    platforms = pkgs.lib.platforms.all;
  };
})
