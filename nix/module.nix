# SPDX-License-Identifier: GPL-2.0-or-later
{ config, lib, pkgs, ... }:
let
  cfg = config.services.speechd.bebert;
  withVoice = package: package.overrideAttrs (old: {
    postInstall = (old.postInstall or "") + ''
      mkdir -p "$out/libexec/speech-dispatcher-modules" "$out/etc/speech-dispatcher/modules"
      ln -s ${cfg.package}/libexec/bebert/sd_bebert "$out/libexec/speech-dispatcher-modules/sd_bebert"
      cp ${../config/bebert.conf} "$out/etc/speech-dispatcher/modules/bebert.conf"
    '' + lib.optionalString cfg.makeDefault ''
      echo 'DefaultModule bebert' >> "$out/etc/speech-dispatcher/speechd.conf"
    '';
  });
in {
  options.services.speechd = {
    bebert = {
      enable = lib.mkEnableOption "Bébert";
      package = lib.mkOption {
        type = lib.types.package;
        default = import ../default.nix { inherit pkgs; };
        description = "Paquet Bébert.";
      };
      makeDefault = lib.mkOption { type = lib.types.bool; default = false; };
    };
    package = lib.mkOption { apply = package: if cfg.enable then withVoice package else package; };
  };
  config = lib.mkIf cfg.enable {
    services.speechd.enable = true;
    services.speechd.modules.bebert = builtins.readFile ../config/bebert.conf;
    environment.systemPackages = [ cfg.package ];
    assertions = [{
      assertion = !cfg.makeDefault || config.services.speechd.config == null;
      message = "Avec services.speechd.config explicite, utiliser DefaultModule bebert dans cette configuration et laisser bebert.makeDefault désactivé.";
    }];
  };
}
