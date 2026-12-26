# SPDX-License-Identifier: GPL-2.0-or-later
{ pkgs ? import <nixpkgs> { } }:
pkgs.stdenv.mkDerivation {
  pname = "bebert";
  version = "0.1.0";
  src = pkgs.lib.cleanSourceWith {
    src = ./.;
    filter = path: type: !(builtins.elem (baseNameOf path) [ ".git" "build" "__pycache__" "result" ]);
  };
  nativeBuildInputs = [ pkgs.pkg-config ];
  buildInputs = [ pkgs.speechd pkgs.libxml2 ];
  nativeCheckInputs = [ pkgs.python3 ];
  enableParallelBuilding = true;
  doCheck = true;
  checkPhase = "make -j$NIX_BUILD_CORES test";
  makeFlags = [ "PREFIX=$(out)" ];
  meta = {
    description = "Voix française à formants pour Speech Dispatcher";
    license = [ pkgs.lib.licenses.gpl2Plus pkgs.lib.licenses.lgpl21Plus ];
    platforms = pkgs.lib.platforms.linux;
    mainProgram = "bebert";
  };
}
