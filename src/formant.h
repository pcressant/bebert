/* SPDX-License-Identifier: GPL-2.0-or-later
 * Synthèse à formants, 44,1 kHz, produite au fil de l'eau. Une seule instance. */
#ifndef FORMANT_H
#define FORMANT_H
#include <stddef.h>
#include <stdint.h>
#define F_FREQ 44100
/* L'ordre suit les tables de formant.c. */
typedef enum {
    F_A, F_E_AIGU, F_E_GRAVE, F_I, F_U, F_OU, F_O, F_O_FERME, F_EU, F_OE, F_E, F_AN, F_ON, F_IN, F_UN,
    F_Y, F_W, F_UI, /* glissantes */
    F_P, F_T, F_K, F_B, F_D, F_G, F_F, F_S, F_CH, F_V, F_Z, F_J, F_M, F_N, F_GN, F_L, F_R,
    F_VIRGULE, F_POINT, F_QUESTION, F_HIATUS, F_NB
} FSon;
typedef struct {
    FSon son;
    unsigned char allonge; /* pas d'allongement (20 ms à vitesse 1) */
    unsigned char fin_mot; /* dernière voyelle d'un mot : léger accent */
} FPhone;
typedef struct {
    double vitesse; /* 1 = normale */
    double hauteur; /* Hz */
    double melodie; /* 0 = plate, 1 = normale, 2 = marquée */
    double volume;  /* 0 à 1 */
} FReglages;
extern const char *const formant_noms[F_NB];
void formant_init(void);
/* Prépare l'énoncé (aucun son calculé). 0, ou -1 si mémoire insuffisante. */
int formant_debut(const FPhone *, size_t, const FReglages *);
/* Échantillons suivants ; 0 à la fin. */
size_t formant_lire(int16_t *, size_t);
/* Premier échantillon du son i (i == n : fin de l'énoncé). */
size_t formant_position(size_t i);
void formant_ferme(void);
#endif
