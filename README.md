# Bébert

Voix française à formants, en C11, pour Speech Dispatcher et Orca. Le son est entièrement
calculé (44,1 kHz), sans enregistrement ni eSpeak.

    texte -> src/text.c -> src/phonetique.c -> src/voix.c -> src/formant.c -> son

- `src/text.c` : UTF-8, ponctuation, épellation, découpage et marques d'Orca.
- `src/phonetique.c`, `src/tables.h` : règles de lecture de Synthé 3 (Michel Morel).
- `src/voix.c` : distingue é/è, o/ô, eu/oe/e, les glissantes et gn.
- `src/formant.c` : le moteur ; la table `sons` règle le timbre de chaque son.
- `src/module.c` : module Speech Dispatcher.
- `tools/parler.c` : console.

## Construire et tester

    nix develop path:. --command make -j4
    nix develop path:. --command make -j6 test
    nix build path:.

## Essayer

    build/parler                     # tape du texte, l'entend (pw-play)
    build/parler "Bonjour."
    build/parler -p "Bonjour."       # affiche aussi les sons
    build/parler -s "b on j ou r"    # entrée en sons
    build/parler -o sortie.wav "Bonjour."

Options : `-v` vitesse, `-h` hauteur en Hz, `-m` mélodie, `-n` muet.

## NixOS

Importer `nixosModules.default`, puis :

    services.speechd.bebert.enable = true;

`makeDefault = true` en fait la voix par défaut.

## Licence

GPLv2 pour l'ensemble ; détails et crédits dans [PROVENANCE.md](PROVENANCE.md).
