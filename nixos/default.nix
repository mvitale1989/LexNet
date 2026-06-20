{ config, pkgs, lib, ... }:

let
  cfg = config.lexnet;
in {
  ### Options
  options.lexnet.install = lib.mkEnableOption { default = false; };
  options.lexnet.enable = lib.mkEnableOption { default = false; };
  options.lexnet.certificates = lib.mkOption { type = lib.types.listOf lib.types.str; default = []; };

  config = lib.mkIf cfg.install {

    ### Prerequisite: grant static+transient hostname control to lexnet
    networking.hostName = lib.mkForce "";
    environment.etc."hostname".source = lib.mkIf cfg.enable "/run/lexnet/lexid";
    systemd.services.systemd-hostnamed.postStart = "${pkgs.systemd}/bin/hostnamectl hostname --transient $(${pkgs.systemd}/bin/hostnamectl hostname --static)";

    ### Prerequisite: configure certificates
    environment.etc."lexnet/ca".source = pkgs.lib.genAttrs cfg.certificates (cert: pkgs.writeText "lexnet-ca" text);
    security.pki.certificates = cfg.certificates;

    ### Lexnet configuration
    environment.systemPackages = [ pkgs.lexnet ];
    system.nssModules = [ pkgs.lexnet ];
    system.nssDatabases.hosts = lib.mkBefore [ "lexnet" ];

    systemd.tmpfiles.settings."lexnet-persistent"."/var/lexnet".d = {
      user = "root";
      group = "root";
      mode = "0700";
    };
    systemd.tmpfiles.settings."lexnet-transient"."/run/lexnet".d = {
      user = "root";
      group = "root";
      mode = "0755";
    };
    systemd.tmpfiles.settings."lexnet-transient"."/run/lexnet/neighbours".d = {
      user = "root";
      group = "root";
      mode = "0755";
    };

    systemd.services.lexnet = lib.mkIf cfg.enable {
      description = "Configure system based on the LexAutonomica LexID";
      wantedBy = ["local-fs.target"];
      after = ["local-fs.target" "systemd-tmpfiles-setup.service"];
      before = ["sysinit.target"];
      unitConfig.DefaultDependencies = false;
      unitConfig.StartLimitIntervalSec = "0";
      serviceConfig = {
        Type = "oneshot";
        ExecStart = "${pkgs.lexnet}/bin/lexnet-configure";
        RuntimeDirectory = "lexnet-configure";
        RuntimeDirectoryMode = "0700";
      };
    };
    systemd.paths.lexnet = lib.mkIf cfg.enable {
      description = "Activation of LexAutonomica system configuration";
      requiredBy = ["lexnet.service"];
      conflicts = ["shutdown.target"];
      before = ["sysinit.target" "paths.target" "shutdown.target"];
      unitConfig.DefaultDependencies = false;
      pathConfig = {
        PathChanged = "/var/lexnet/lexid.pem";
      };
    };


    ### Netplan configuration
    networking.netplan.install = true;


    ### systemd-hostnamed configuration
    # NB, every time this restarts, avahi must also restart afterwards
    systemd.services.systemd-hostnamed = {
      serviceConfig = {
        ExecStartPost = "${pkgs.systemd}/bin/systemctl try-restart avahi-daemon.service --no-block";
      };
    };

    ### Avahi configuration
    # NB, the default user config for avahi doesn't matter: it will be overridden at runtime by the lexnet configuration script
    # NB, ensure that its service can only be started after systemd-hostnamed has run, on boot!
    services.avahi.enable = true;
    systemd.tmpfiles.settings."avahi-overrides"."/run/lexnet/avahi/services/.next".d = {
      user = "root";
      group = "root";
      mode = "0755";
    };
    systemd.services.avahi-daemon = {
      after = ["systemd-hostnamed.service"];
      requires = ["systemd-hostnamed.service"];
      serviceConfig = {
        ExecStartPre = [
          "-${pkgs.bash}/bin/bash -c 'exec rm -f /run/lexnet/avahi/services/*.service'"
          "-${pkgs.bash}/bin/bash -c 'exec install --mode=0644 /run/lexnet/avahi/services/.next/*.service /run/lexnet/avahi/services/'"
        ];
        ExecStart = lib.mkForce"${pkgs.avahi}/bin/avahi-daemon --syslog -f /run/lexnet/avahi/avahi-daemon.conf";
        PrivateMounts = "yes";
        RuntimeDirectoryMode = "0700";
        BindPaths = "/run/lexnet/avahi/services:/etc/avahi/services";
      };
    };
    # Also disable systemd-resolved's mDNS stack
    services.resolved.settings.Resolve.MulticastDNS = "no";
    services.resolved.settings.Resolve.LLMNR = "no";
  };
}
