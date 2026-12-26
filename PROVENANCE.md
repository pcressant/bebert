# Provenance et licences

- `src/formant.c`, `src/voix.c`, `tools/parler.c` : nouveau moteur à formants, GPL-2.0-or-later.
- `src/phonetique.c` : règles de lecture de **Synthé 3**, Copyright (C) 1985-2015 Michel Morel
  (CRISCO, université de Caen), portage libre maintenu par Shérab (Sébastien Hinderer),
  LGPL-2.1-or-later. Extrait de `src/engine.c` de Synthé3-ng ; la partie diphones est retirée.
  Source : https://github.com/acceslibreinfo/synthe3
- `src/tables.h` : octets inchangés de `upstream/Synthe.tab`. Le projet amont, sous GPLv2, ne leur
  attribue pas de licence distincte. Les segments sonores `Michel.seg` ne sont pas utilisés.
- `src/text.c`, `src/text.h`, `src/module.c`, `src/compat/`, une partie des tests et du paquet Nix :
  repris de Synthé3-ng, GPL-2.0-or-later.

L'ensemble se distribue donc sous GPLv2. Textes complets dans `upstream/`.
