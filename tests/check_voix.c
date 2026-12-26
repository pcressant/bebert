/* SPDX-License-Identifier: GPL-2.0-or-later
 * Prononciations de référence, puis entrées Latin-1 aléatoires (à lancer avec ASan/UBSan). */
#include "voix.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int fautes;
static void attend(const char *latin1, const char *attendu) {
    static const FReglages r = {1, 120, 1, 1};
    char s[2000] = "";
    size_t n;
    assert(!voix_debut(latin1, &r, NULL));
    const FPhone *p = voix_sons(&n);
    for (size_t i = 0; i < n; i++) {
        if (i)
            strcat(s, " ");
        strcat(s, formant_noms[p[i].son]);
    }
    if (strcmp(s, attendu)) {
        printf("%s\n  obtenu  : %s\n  attendu : %s\n", latin1, s, attendu);
        fautes++;
    }
}
static int annule(void) { return 1; }
int main(int argc, char **argv) {
    /* Nombre de textes et graine : les lots se lancent en parallèle. */
    int tours = argc > 1 ? atoi(argv[1]) : 300;
    srand(argc > 2 ? (unsigned)atoi(argv[2]) : 1);
    voix_init();
    attend("bonjour", "b on j ou r");
    attend("les amis", "l é z a m i");
    attend("la for\xeat", "l a f o r è");
    attend("une rose jaune", "u n r ô z j ô n");
    attend("la peur, le feu", "l a p oe r , l e f eu");
    attend("trois oiseaux", "t r w a z w a z ô");
    attend("la montagne", "l a m on t a gn");
    attend("lui", "l ui i");
    attend("il est content", "i l è k on t an");
    attend("les poules du couvent couvent", "l é p ou l d u k ou v an k ou v");
    attend("deux", "d eu");
    attend("brosse", "b r o s");
    attend("grosse", "g r ô s");
    attend("le jeu", "l e j eu");
    attend("je mange", "j e m an j");
    attend("j'ai mang\xe9", "j é m an j é");
    size_t n;
    int16_t s[1000];
    const int16_t zero[1000] = {0};
    for (int k = 0; k < tours; k++) {
        char t[241];
        int l = rand() % 241;
        for (int i = 0; i < l; i++)
            t[i] = (char)(1 + rand() % 255);
        t[l] = 0;
        FReglages r = {(double[]){.5, 1, 4.5}[rand() % 3], (double[]){60, 120, 240}[rand() % 3],
                       rand() % 3, 1};
        assert(!voix_debut(t, &r, NULL));
        size_t total = 0, avant = 0;
        for (size_t o = 0; o <= (size_t)l; o++) {
            size_t p = voix_position(o);
            assert(p >= avant);
            avant = p;
        }
        while ((n = voix_lire(s, 1 + rand() % 1000)) && total < 200000)
            total += n;
        voix_sons(&n);
        assert(n < 10000);
        /* Abandon en cours de route : l'énoncé suivant repart proprement. */
        if (!(k % 10)) {
            attend("bonjour", "b on j ou r");
            assert(voix_lire(s, 1000) == 1000 && memcmp(s, zero, sizeof s));
        }
    }
    static const FReglages r = {1, 120, 1, 1};
    assert(voix_debut("Bonjour.", &r, annule) == 1);
    assert(!voix_debut("", &r, NULL) && !voix_lire(s, 1000));
    assert(!voix_debut("...", &r, NULL));
    voix_ferme();
    printf("%d prononciation(s) fautive(s), %d textes aléatoires\n", fautes, tours);
    return fautes != 0;
}
