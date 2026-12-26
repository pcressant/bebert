/* SPDX-License-Identifier: GPL-2.0-or-later
 * Texte Latin-1 (240 octets au plus) -> son. Une seule instance. */
#ifndef VOIX_H
#define VOIX_H
#include "formant.h"
void voix_init(void);
/* 0 : prêt à lire ; 1 : interrompu par stop ; -1 : erreur. */
int voix_debut(const char *latin1, const FReglages *, int (*stop)(void));
size_t voix_lire(int16_t *, size_t);
/* Échantillon où commence le mot qui suit cet octet du texte. */
size_t voix_position(size_t octet);
/* Sons du dernier texte, pour le diagnostic. */
const FPhone *voix_sons(size_t *n);
void voix_ferme(void);
#endif
