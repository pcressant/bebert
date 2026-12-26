/* SPDX-License-Identifier: GPL-2.0-or-later
 * Affine les phonèmes de Synthé 3 (é/è, o/ô, eu/oe/e, glissantes, gn) à partir
 * de l'orthographe et de la syllabe, puis confie les sons au moteur à formants. */
#include "voix.h"
#include "phonetique.h"
#include <string.h>
#define MAX_SONS 10000
static FPhone sons[MAX_SONS];
static size_t nb;
static Phonetique ph;
static size_t son_du_mot[242]; /* premier son après la k-ième fin de mot */

typedef struct { signed char code; unsigned char allonge; short debut, fin; unsigned char fin_mot; } Brut;
static Brut b[MAX_SONS];

static int lettre(const Brut *x, int latin1) {
    unsigned char c = phonetique_lettre((unsigned char)latin1);
    return x->fin > x->debut && memchr(ph.texte + x->debut, c, (size_t)(x->fin - x->debut)) != NULL;
}
static int suite(const Brut *x, const char *deux) {
    for (int i = x->debut; i + 1 < x->fin; i++)
        if (ph.texte[i] == deux[0] && ph.texte[i + 1] == deux[1])
            return i + 1;
    return 0;
}
static int voy(int c) { return c >= S_OU && c <= S_UN; }
static int glis(size_t i, size_t n) { /* ou, u, i devant voyelle du même mot */
    return b[i].code == S_YY ||
           ((b[i].code == S_OU || b[i].code == S_UU) && !b[i].fin_mot && i + 1 < n && voy(b[i + 1].code));
}
/* La voyelle i est-elle suivie d'une consonne de la même syllabe ? */
static int fermee(size_t i, size_t n) {
    if (b[i].fin_mot || i + 1 >= n)
        return 0;
    int c = b[i + 1].code;
    if (c < S_YY || c >= S_VR)
        return 0;
    if (b[i + 1].fin_mot || i + 2 >= n)
        return 1;
    int d = b[i + 2].code;
    if (voy(d) || d == S_YY)
        return 0;
    if (d >= S_VR)
        return 1;
    int groupe = (d == S_LL || d == S_RR) && c != S_LL && c != S_RR && c != S_MM && c != S_NN;
    return !groupe || b[i + 2].fin_mot || i + 3 >= n || b[i + 3].code >= S_VR;
}
static int mot_est(const Brut *x) { /* « est » seul, ou après une apostrophe */
    for (int i = x->debut > 2 ? x->debut - 2 : 0; i < x->fin; i++)
        if (!strncmp(ph.texte + i, "EST", 3) && (!i || (unsigned char)ph.texte[i - 1] < 'A') &&
            ((unsigned char)ph.texte[i + 3] < 'A' || (unsigned char)ph.texte[i + 3] == 248))
            return 1;
    return 0;
}
static int abrege(const Brut *x) { /* chiffre, ou lettre suivie d'un point */
    for (int i = x->debut; i < x->fin; i++)
        if (ph.texte[i] == '.' || (ph.texte[i] >= '0' && ph.texte[i] <= '9'))
            return 1;
    return 0;
}
static FSon affine(size_t i, size_t n) {
    static const FSon simple[] = {
        [S_OU] = F_OU, [S_OO] = F_O, [S_UU] = F_U, [S_II] = F_I, [S_AA] = F_A, [S_AN] = F_AN,
        [S_ON] = F_ON, [S_EU] = F_EU, [S_EE] = F_E_AIGU, [S_UN] = F_IN, [S_YY] = F_Y, [S_FF] = F_F,
        [S_SS] = F_S, [S_HH] = F_CH, [S_VV] = F_V, [S_ZZ] = F_Z, [S_JJ] = F_J, [S_PP] = F_P,
        [S_TT] = F_T, [S_KK] = F_K, [S_BB] = F_B, [S_DD] = F_D, [S_GG] = F_G, [S_MM] = F_M,
        [S_NN] = F_N, [S_LL] = F_L, [S_RR] = F_R};
    const Brut *x = &b[i];
    int suivant = i + 1 < n && !x->fin_mot ? b[i + 1].code : -1;
    switch (x->code) {
    case S_OU:
        return glis(i, n) ? F_W : F_OU;
    case S_UU:
        return glis(i, n) ? F_UI : F_U;
    case S_EE:
        if (lettre(x, 0xE8) || lettre(x, 0xEA) || lettre(x, 0xEB))
            return F_E_GRAVE;
        if (lettre(x, 0xE9))
            return F_E_AIGU;
        if (suite(x, "AI") || suite(x, "EI")) {
            int k = suite(x, "AI"); /* « j'ai », « mangerai » : é */
            return k && x->fin_mot && !strchr("TSEX", ph.texte[k + 1]) ? F_E_AIGU : F_E_GRAVE;
        }
        if (x->fin_mot && x->debut > 0 && !strncmp(ph.texte + x->debut, "ET", 2) &&
            ph.texte[x->debut - 1] >= 'A')
            return F_E_GRAVE; /* « billet », mais pas « et » */
        if (mot_est(x))
            return F_E_GRAVE;
        return fermee(i, n) ? F_E_GRAVE : F_E_AIGU;
    case S_OO:
        for (int k = x->debut > 3 ? x->debut - 3 : 0; k < x->fin; k++)
            if (!strncmp(ph.texte + k, "GROS", 4) || !strncmp(ph.texte + k, "FOSSE", 5))
                return F_O_FERME; /* « grosse », « fosse » : ô devant ss */
        return lettre(x, 0xF4) || suite(x, "AU") || suivant == S_ZZ || !fermee(i, n)
                   ? (x->fin_mot || lettre(x, 0xF4) || suite(x, "AU") || suivant == S_ZZ ? F_O_FERME : F_O)
                   : F_O;
    case S_EU:
        /* Sans U mais avec E : e muet (« le », « petit »). Ni l'un ni l'autre :
         * chiffre ou abréviation (« 2 », « M. »). */
        if (!lettre(x, 'U') && !abrege(x) && !(i && b[i - 1].code == S_II))
            return F_E;
        return fermee(i, n) && suivant != S_ZZ ? F_OE : F_EU;
    default:
        return simple[(int)x->code];
    }
}
static void convertir(void) {
    size_t n = 0;
    int groupe = 0, precedent = 0;
    for (size_t i = 0; ph.sons[i] && n < MAX_SONS; i++) {
        int c = ph.sons[i] - 65, p = ph.positions[i];
        if (c == S_MOT || c < 0 || c > S_PL)
            continue;
        if (p != precedent) {
            groupe = precedent;
            precedent = p;
        }
        if (c == S_PL || (n && voy(c) && b[n - 1].code == c)) { /* allongement */
            if (n && b[n - 1].code != S_VR && b[n - 1].allonge < 4)
                b[n - 1].allonge++;
            if (n && p - 1 > b[n - 1].fin && c != S_PL)
                b[n - 1].fin = (short)(p - 1);
            continue;
        }
        b[n++] = (Brut){(signed char)c, 0, (short)(groupe ? groupe - 1 : 0), (short)(p - 1), 0};
    }
    /* Fin de mot : dernier son d'un groupe dont les lettres lues contiennent une
     * espace. La consonne de liaison appartient ainsi au mot suivant. */
    for (size_t i = 0; i < n; i++) {
        if (i + 1 == n || b[i + 1].code == S_VR)
            b[i].fin_mot = 1;
        int espace = -1;
        for (int j = b[i].debut; j < b[i].fin; j++)
            if (ph.texte[j] == ' ')
                espace = j;
        if (espace < 0)
            continue;
        int lettres = 0; /* lettres lues après l'espace : elles ouvrent le mot suivant */
        for (int j = espace + 1; j < b[i].fin; j++)
            lettres += (unsigned char)ph.texte[j] != 248 && (unsigned char)ph.texte[j] != 237;
        if (lettres) {
            if (i && b[i - 1].debut != b[i].debut)
                b[i - 1].fin_mot = 1;
        } else if (i + 1 == n || b[i + 1].debut != b[i].debut)
            b[i].fin_mot = 1;
    }
    /* Marques : k-ième couple 248,237 du texte -> premier son lu après lui. */
    size_t k = 0, texte = strlen(ph.texte), s = 0;
    static size_t brut_du_mot[242];
    for (size_t i = 0; i + 1 < texte && k < ph.nb_mots; i++)
        if ((unsigned char)ph.texte[i] == 248 && (unsigned char)ph.texte[i + 1] == 237) {
            while (s < n && b[s].debut < (short)i)
                s++;
            brut_du_mot[k++] = s;
        }
    while (k < ph.nb_mots)
        brut_du_mot[k++] = n;

    nb = 0;
    k = 0;
    for (size_t i = 0; i < n; i++) {
        while (k < ph.nb_mots && brut_du_mot[k] <= i)
            son_du_mot[k++] = nb;
        if (b[i].code == S_VR) {
            FSon f = F_HIATUS;
            for (; i < n && b[i].code == S_VR; i++) {
                if (lettre(&b[i], '?'))
                    f = F_QUESTION;
                else if (f != F_QUESTION && (lettre(&b[i], '.') || lettre(&b[i], '!')))
                    f = F_POINT;
                else if (f == F_HIATUS && (lettre(&b[i], ',') || lettre(&b[i], ';') || lettre(&b[i], ':')))
                    f = F_VIRGULE;
            }
            i--;
            sons[nb++] = (FPhone){f, 0, 0};
            continue;
        }
        if (b[i].code == S_NN && i + 1 < n && b[i + 1].code == S_YY && !b[i].fin_mot) {
            sons[nb++] = (FPhone){F_GN, 0, 0};
            i++;
            continue;
        }
        FSon f = affine(i, n);
        if (f < F_Y) { /* dernière voyelle pleine du mot ? */
            size_t j = i;
            while (j < n && !b[j].fin_mot && (j == i || !voy(b[j].code)))
                j++;
            int fin = j < n && b[j].fin_mot && (j == i || !voy(b[j].code));
            sons[nb++] = (FPhone){f, b[i].allonge, fin && f != F_E && i && !b[i - 1].fin_mot};
        } else
            sons[nb++] = (FPhone){f, 0, 0};
    }
    while (k < ph.nb_mots)
        son_du_mot[k++] = nb;
}
void voix_init(void) {
    phonetique_init();
    formant_init();
}
int voix_debut(const char *latin1, const FReglages *r, int (*stop)(void)) {
    int e = phonetiser(latin1, stop, &ph);
    if (e)
        return e;
    convertir();
    return formant_debut(sons, nb, r);
}
size_t voix_lire(int16_t *s, size_t max) { return formant_lire(s, max); }
size_t voix_position(size_t octet) {
    size_t r = 0;
    for (size_t k = 0; k < ph.nb_mots && ph.fins[k] <= octet; k++)
        r = formant_position(son_du_mot[k]);
    return r;
}
const FPhone *voix_sons(size_t *n) {
    *n = nb;
    return sons;
}
void voix_ferme(void) { formant_ferme(); }
