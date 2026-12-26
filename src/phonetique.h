/* SPDX-License-Identifier: LGPL-2.1-or-later */
#ifndef PHONETIQUE_H
#define PHONETIQUE_H
#include <stddef.h>
/* Texte Latin-1 (240 octets au plus) -> phonèmes de Synthé 3.
 * sons : code + 65 ; '_' marque une fin de mot. positions[i] : indice atteint
 * dans texte (majuscules normalisées) quand sons[i] a été écrit. */
typedef struct {
    const char *sons, *texte;
    const short *positions;
    size_t fins[242], nb_mots;
} Phonetique;
enum { S_OU, S_OO, S_UU, S_II, S_AA, S_AN, S_ON, S_EU, S_EE, S_UN, S_YY, S_FF, S_SS, S_HH, S_VV,
       S_ZZ, S_JJ, S_PP, S_TT, S_KK, S_BB, S_DD, S_GG, S_MM, S_NN, S_LL, S_RR, S_VR, S_PL,
       S_MOT = '_' - 65 };
void phonetique_init(void);
/* 0 : fait ; 1 : interrompu par stop ; -1 : texte trop long. */
int phonetiser(const char *latin1, int (*stop)(void), Phonetique *);
/* Forme normalisée d'une lettre, telle qu'elle apparaît dans texte. */
unsigned char phonetique_lettre(unsigned char latin1);
#endif
