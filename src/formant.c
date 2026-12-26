/* SPDX-License-Identifier: GPL-2.0-or-later
 * Source glottique (Rosenberg) -> zéro et pôle nasals -> F1..F3 mobiles -> formants
 * supérieurs fixes -> présence ; bruits de friction et d'explosion en parallèle. */
#include "formant.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define PI 3.14159265358979323846
#define PAS 8     /* mise à jour des filtres mobiles, en échantillons */
#define SOUS 32   /* mises à jour par bloc */
#define BLOC (PAS * SOUS)
#define SUR 8     /* suréchantillonnage de la source : supprime le repliement */
#define NT 256    /* coefficients du filtre de décimation */
#define PN 270.0  /* pôle nasal ; un zéro à la même fréquence l'annule */
#define PRESENCE 7.0
#define COUPURE 12000.0
#define SOUFFLE 0.0007
#define NB_AIGUS 18

typedef enum { VOYELLE, GLISSE, SOURDE, SONORE, FRICT, NASALE, LIQUIDE, BORD } Genre;
typedef struct {
    Genre genre;
    double f1, f2, influence, f3; /* influence de la voyelle voisine sur F2 */
    double b1, b2, b3, zero, volume, duree;
    double rf1, rb1, rf2, rb2; /* bruit ; rf1 < 0 : suit F2 de la voyelle */
    double module, niveau;     /* part modulée par la voix ; 0 = pas de bruit */
} Son;
#define ORAL 70, 90, 130, PN
#define NAS(z) 125, 125, 170, z
#define SANS 0, 0, 0, 0, 0, 0
static const Son sons[F_VIRGULE] = {
    [F_A] = {VOYELLE, 740, 1300, 0, 2480, ORAL, 1, .105, SANS},
    [F_E_AIGU] = {VOYELLE, 380, 2050, 0, 2650, ORAL, 1, .095, SANS},
    [F_E_GRAVE] = {VOYELLE, 550, 1800, 0, 2550, ORAL, 1, .100, SANS},
    [F_I] = {VOYELLE, 280, 2250, 0, 3000, ORAL, 1, .090, SANS},
    [F_U] = {VOYELLE, 280, 1800, 0, 2150, ORAL, 1, .090, SANS},
    [F_OU] = {VOYELLE, 310, 800, 0, 2250, ORAL, 1, .095, SANS},
    [F_O] = {VOYELLE, 530, 1050, 0, 2400, ORAL, 1, .100, SANS},
    [F_O_FERME] = {VOYELLE, 380, 800, 0, 2300, ORAL, 1, .110, SANS},
    [F_EU] = {VOYELLE, 380, 1450, 0, 2250, ORAL, 1, .105, SANS},
    [F_OE] = {VOYELLE, 540, 1420, 0, 2350, ORAL, 1, .105, SANS},
    [F_E] = {VOYELLE, 420, 1420, 0, 2300, ORAL, .8, .065, SANS},
    [F_AN] = {VOYELLE, 630, 965, 0, 2580, NAS(445), 1, .130, SANS},
    [F_ON] = {VOYELLE, 495, 775, 0, 2530, NAS(435), 1, .130, SANS},
    [F_IN] = {VOYELLE, 600, 1550, 0, 2500, NAS(440), 1, .130, SANS},
    [F_UN] = {VOYELLE, 560, 1350, 0, 2400, NAS(440), 1, .130, SANS},
    [F_Y] = {GLISSE, 280, 2200, 0, 2950, ORAL, .65, .060, SANS},
    [F_W] = {GLISSE, 310, 720, 0, 2200, ORAL, .65, .060, SANS},
    [F_UI] = {GLISSE, 280, 1800, 0, 2150, ORAL, .65, .055, SANS},
    [F_P] = {SOURDE, 300, 750, .55, 2150, 100, 200, 250, PN, 0, .105, 600, 500, 1300, 900, 0, .05},
    [F_T] = {SOURDE, 300, 1750, .30, 2650, 100, 200, 250, PN, 0, .105, 3800, 1500, 5500, 2500, 0, .07},
    [F_K] = {SOURDE, 300, 300, .95, 2350, 100, 200, 250, PN, 0, .110, -1, 300, 0, 0, 0, .10},
    [F_B] = {SONORE, 200, 700, .40, 2100, 80, 300, 300, PN, .13, .075, 500, 500, 1200, 900, 0, .04},
    [F_D] = {SONORE, 200, 1750, .30, 2650, 80, 300, 300, PN, .13, .070, 3500, 1500, 5000, 2500, 0, .04},
    [F_G] = {SONORE, 200, 300, .95, 2350, 80, 300, 300, PN, .13, .075, -1, 400, 0, 0, 0, .055},
    [F_F] = {FRICT, 320, 1000, .50, 2250, 100, 200, 250, PN, 0, .105, 1500, 2000, 7500, 5000, 0, .020},
    [F_S] = {FRICT, 320, 1700, .25, 2600, 100, 200, 250, PN, 0, .110, 5600, 1500, 7800, 2500, 0, .050},
    [F_CH] = {FRICT, 300, 1700, .20, 2300, 100, 200, 250, PN, 0, .110, 2500, 500, 3700, 1000, 0, .085},
    [F_V] = {FRICT, 280, 1000, .50, 2250, 90, 160, 200, PN, .32, .070, 1500, 2000, 7500, 5000, .4, .008},
    [F_Z] = {FRICT, 280, 1700, .25, 2600, 90, 160, 200, PN, .27, .080, 5600, 1500, 7800, 2500, .4, .026},
    [F_J] = {FRICT, 290, 1650, .15, 2250, 90, 160, 200, PN, .26, .085, 2500, 500, 3600, 900, .4, .060},
    [F_M] = {NASALE, 480, 1150, .10, 2130, 50, 200, 200, 450, .38, .080, SANS},
    [F_N] = {NASALE, 480, 1450, .20, 2500, 50, 200, 200, 450, .38, .075, SANS},
    [F_GN] = {NASALE, 380, 2000, .15, 2750, 50, 200, 200, 450, .38, .090, SANS},
    [F_L] = {LIQUIDE, 330, 1400, .35, 2600, 80, 130, 180, PN, .55, .065, SANS},
    [F_R] = {LIQUIDE, 500, 1150, .15, 2400, 150, 170, 210, PN, .36, .080, 1100, 500, 0, 0, .2, .018},
};
const char *const formant_noms[F_NB] = {
    "a", "é", "è", "i", "u", "ou", "o", "ô", "eu", "oe", "e", "an", "on", "in", "un", "y", "w", "ui",
    "p", "t", "k", "b", "d", "g", "f", "s", "ch", "v", "z", "j", "m", "n", "gn", "l", "r",
    ",", ".", "?", "|"};

/* ---- trajectoires ---- */
#define NV 7
typedef struct { double t, v[NV]; } Cle;
typedef struct { Cle *cles; size_t n, capacite, i; int nv; } Piste;
static Piste formes = {.nv = 7}, volume = {.nv = 1}, ouverture = {.nv = 1}, hauteur = {.nv = 1},
             gain = {.nv = 1};
static int erreur;
static void *agrandit(void *p, size_t *capacite, size_t taille) {
    size_t c = *capacite ? *capacite * 2 : 256;
    void *q = realloc(p, c * taille);
    if (!q) {
        erreur = 1;
        return NULL;
    }
    *capacite = c;
    return q;
}
static void cle(Piste *p, double t, const double *v) {
    if (p->n == p->capacite) {
        Cle *q = agrandit(p->cles, &p->capacite, sizeof *q);
        if (!q)
            return;
        p->cles = q;
    }
    Cle *k = &p->cles[p->n++];
    k->t = t;
    memcpy(k->v, v, p->nv * sizeof *v);
}
static void cle1(Piste *p, double t, double v) { cle(p, t, &v); }
/* Transition douce entre les cibles ; t ne recule jamais au cours d'un énoncé. */
static void evalue(Piste *p, double t, double *v) {
    while (p->i + 1 < p->n && t >= p->cles[p->i + 1].t)
        p->i++;
    const Cle *a = &p->cles[p->i], *b = a + 1;
    if (t <= a->t || p->i + 1 >= p->n) {
        memcpy(v, a->v, p->nv * sizeof *v);
        return;
    }
    double k = .5 - .5 * cos(PI * (t - a->t) / (b->t - a->t));
    for (int i = 0; i < p->nv; i++)
        v[i] = a->v[i] + (b->v[i] - a->v[i]) * k;
}

/* ---- bruits ---- */
typedef struct {
    double t[4], v[4], f[2], b[2], module, echelle;
    int nr, lance;
    double y1[2], y2[2], c[2][3], avant;
} Bruit;
static Bruit *bruits;
static size_t nb_bruits, cap_bruits, premier_bruit;

/* ---- filtres ---- */
typedef struct { double b0, b1, b2, a1, a2, x1, x2, y1, y2; } Biquad;
static float fir[NT], fin[NT + BLOC * SUR];
static float glotte[8193];
static double phase, g_avant;
static double pz[2], pp[2], pf[3][2]; /* états : zéro, pôle nasal, F1..F3 */
static struct { double a, b, c, y1, y2; } aigus[NB_AIGUS];
static Biquad presence, coupe[2], sourd[2];
static double gains[F_VIRGULE], echelle;
static uint32_t alea = 1;
static double bruit_blanc(void) { /* variance 1 */
    alea ^= alea << 13;
    alea ^= alea >> 17;
    alea ^= alea << 5;
    return ((double)alea / 4294967296.0 - .5) * 3.4641016151377544;
}
static void coefs(double f, double bw, double *c) {
    double r = exp(-PI * bw / F_FREQ);
    c[2] = -r * r;
    c[1] = 2 * r * cos(2 * PI * f / F_FREQ);
    c[0] = 1 - c[1] - c[2];
}
static void passe_bas(Biquad *q, double fc, double facteur) {
    double w = 2 * PI * fc / F_FREQ, c = cos(w), al = sin(w) / (2 * facteur), a0 = 1 + al;
    *q = (Biquad){.b0 = (1 - c) / 2 / a0, .b1 = (1 - c) / a0, .b2 = (1 - c) / 2 / a0,
                  .a1 = -2 * c / a0, .a2 = (1 - al) / a0};
}
static void plateau(Biquad *q, double fc, double db) {
    double A = pow(10, db / 40), w = 2 * PI * fc / F_FREQ, c = cos(w);
    double r = 2 * sqrt(A) * sin(w) / 2 * sqrt(2), a0 = A + 1 - (A - 1) * c + r;
    *q = (Biquad){.b0 = A * (A + 1 + (A - 1) * c + r) / a0,
                  .b1 = -2 * A * (A - 1 + (A + 1) * c) / a0,
                  .b2 = A * (A + 1 + (A - 1) * c - r) / a0,
                  .a1 = 2 * (A - 1 - (A + 1) * c) / a0,
                  .a2 = (A + 1 - (A - 1) * c - r) / a0};
}
static void biquad(Biquad *q, const double *x, double *y, int n) {
    Biquad s = *q;
    for (int i = 0; i < n; i++) {
        double e = x[i], r = s.b0 * e + s.b1 * s.x1 + s.b2 * s.x2 - s.a1 * s.y1 - s.a2 * s.y2;
        s.x2 = s.x1;
        s.x1 = e;
        s.y2 = s.y1;
        s.y1 = r;
        y[i] = r;
    }
    *q = s;
}
static void silence(void) { /* remet tous les états à zéro */
    memset(fin, 0, sizeof fin);
    memset(pz, 0, sizeof pz);
    memset(pp, 0, sizeof pp);
    memset(pf, 0, sizeof pf);
    phase = g_avant = 0;
    for (int i = 0; i < NB_AIGUS; i++)
        aigus[i].y1 = aigus[i].y2 = 0;
    Biquad *q[] = {&presence, &coupe[0], &coupe[1], &sourd[0], &sourd[1]};
    for (int i = 0; i < 5; i++)
        q[i]->x1 = q[i]->x2 = q[i]->y1 = q[i]->y2 = 0;
}

/* Un bloc de voix ; forme/f0/ouv ont une valeur par sous-bloc (ouv : une de plus). */
static void voix_bloc(double (*forme)[NV], const double *f0, const double *ouv, double *x,
                      double *pulsation) {
    memmove(fin, fin + BLOC * SUR, NT * sizeof *fin);
    float *f = fin + NT;
    for (int s = 0; s < SOUS; s++) {
        double inc = f0[s] / (F_FREQ * SUR), niveau = SUR * 120 / f0[s];
        for (int i = 0; i < PAS * SUR; i++) {
            if (!(i % SUR))
                pulsation[s * PAS + i / SUR] = phase;
            phase += inc;
            if (phase >= 1)
                phase -= 1;
            double p = phase * 8192;
            int j = (int)p;
            double g = glotte[j] + (glotte[j + 1] - glotte[j]) * (p - j);
            *f++ = (float)((g - g_avant) * niveau);
            g_avant = g;
        }
    }
    for (int i = 0; i < BLOC; i++) {
        const float *e = fin + i * SUR;
        float r[8] = {0};
        for (int j = 0; j < NT; j += 8)
            for (int k = 0; k < 8; k++)
                r[k] += fir[j + k] * e[j + k];
        x[i] = (double)r[0] + r[1] + r[2] + r[3] + r[4] + r[5] + r[6] + r[7] +
               SOUFFLE * ouv[i / PAS] * bruit_blanc();
    }
    double cn[3];
    coefs(PN, 100, cn);
    for (int s = 0; s < SOUS; s++) {
        double *y = x + s * PAS, c[3];
        coefs(forme[s][6], 100, c);
        for (int i = 0; i < PAS; i++) {
            double e = y[i], z = (e - c[1] * pz[0] - c[2] * pz[1]) / c[0];
            pz[1] = pz[0];
            pz[0] = e;
            z = cn[0] * z + cn[1] * pp[0] + cn[2] * pp[1];
            pp[1] = pp[0];
            y[i] = pp[0] = z;
        }
        for (int k = 0; k < 3; k++) {
            coefs(forme[s][k], forme[s][3 + k], c);
            for (int i = 0; i < PAS; i++) {
                double r = c[0] * y[i] + c[1] * pf[k][0] + c[2] * pf[k][1];
                pf[k][1] = pf[k][0];
                y[i] = pf[k][0] = r;
            }
        }
    }
    for (int k = 0; k < NB_AIGUS; k++) {
        double a = aigus[k].a, b = aigus[k].b, c = aigus[k].c, y1 = aigus[k].y1, y2 = aigus[k].y2;
        for (int i = 0; i < BLOC; i++) {
            double r = a * x[i] + b * y1 + c * y2;
            y2 = y1;
            x[i] = y1 = r;
        }
        aigus[k].y1 = y1;
        aigus[k].y2 = y2;
    }
    biquad(&presence, x, x, BLOC);
    biquad(&coupe[0], x, x, BLOC);
    biquad(&coupe[1], x, x, BLOC);
    /* Bouche fermée (m, n, b...) : seule la version sourde passe. */
    double d[BLOC];
    biquad(&sourd[0], x, d, BLOC);
    biquad(&sourd[1], d, d, BLOC);
    for (int i = 0; i < BLOC; i++) {
        int s = i / PAS;
        double o = ouv[s] + (ouv[s + 1] - ouv[s]) * (i % PAS) / PAS;
        x[i] = d[i] + (x[i] - d[i]) * o;
    }
}

void formant_init(void) {
    double total = 0, h[NT];
    for (int i = 0; i < NT; i++) {
        double t = i - (NT - 1) / 2.0, w = 2 * PI * i / (NT - 1);
        h[i] = sin(2 * PI * 17000 / (F_FREQ * SUR) * t) / (PI * t) *
               (.42 - .5 * cos(w) + .08 * cos(2 * w));
        total += h[i];
    }
    for (int i = 0; i < NT; i++)
        fir[i] = (float)(h[i] / total);
    for (int i = 0; i <= 8192; i++) {
        double p = i / 8192.0;
        glotte[i] = (float)(p < .4 ? .5 * (1 - cos(PI * p / .4))
                                   : p < .56 ? cos(PI / 2 * (p - .4) / .16) : 0);
    }
    for (int i = 0; i < NB_AIGUS; i++) {
        double f = 3500 + 1000 * i, c[3];
        coefs(f, i == 0 ? 175 : i == 1 ? 220 : 500 + .12 * (f - 5500), c);
        aigus[i].a = c[0];
        aigus[i].b = c[1];
        aigus[i].c = c[2];
    }
    plateau(&presence, 2200, PRESENCE);
    passe_bas(&coupe[0], COUPURE, .54);
    passe_bas(&coupe[1], COUPURE, 1.31);
    passe_bas(&sourd[0], 2500, .54);
    passe_bas(&sourd[1], 2500, 1.31);

    /* Mesure chaque voyelle tenue pour rapprocher leurs niveaux. */
    double rms[F_P], crete[F_P], maxi = 0;
    for (int v = 0; v < F_P; v++) {
        double forme[SOUS][NV], f0[SOUS], ouv[SOUS + 1], x[BLOC], puls[BLOC], somme = 0;
        const Son *s = &sons[v];
        for (int i = 0; i <= SOUS; i++)
            ouv[i] = 1;
        for (int i = 0; i < SOUS; i++) {
            memcpy(forme[i], (double[]){s->f1, s->f2, s->f3, s->b1, s->b2, s->b3, s->zero},
                   sizeof forme[i]);
            f0[i] = 120;
        }
        silence();
        crete[v] = 0;
        for (int b = 0; b < 14; b++) {
            voix_bloc(forme, f0, ouv, x, puls);
            for (int i = 0; b >= 5 && i < BLOC; i++) {
                somme += x[i] * x[i];
                crete[v] = fmax(crete[v], fabs(x[i]));
            }
        }
        rms[v] = sqrt(somme / (9 * BLOC));
    }
    for (int v = 0; v < F_P; v++) {
        gains[v] = pow(rms[F_A] / rms[v], .6);
        maxi = fmax(maxi, gains[v] * crete[v]);
    }
    echelle = 1 / maxi;
}

/* ---- planification ---- */
static size_t *positions, cap_positions, nb_positions;
static uint64_t pos, fin_enonce;
static double niveau_sortie;
static int voyelle(FSon s) { return s < F_Y; }
static int doux(Genre g) { return g == VOYELLE || g == GLISSE || g == LIQUIDE; }

static void ajoute_bruit(const Son *s, double f2v, const double *t, const double *v) {
    if (nb_bruits == cap_bruits) {
        Bruit *q = agrandit(bruits, &cap_bruits, sizeof *q);
        if (!q)
            return;
        bruits = q;
    }
    Bruit *b = &bruits[nb_bruits++];
    memset(b, 0, sizeof *b);
    memcpy(b->t, t, sizeof b->t);
    memcpy(b->v, v, sizeof b->v);
    b->nr = s->rb2 > 0 ? 2 : 1;
    b->module = s->module;
    coefs(s->rf1 < 0 ? fmax(1450, f2v + 100) : s->rf1, s->rb1, b->c[0]);
    if (b->nr == 2)
        coefs(s->rf2, s->rb2, b->c[1]);
    /* Énergie de la réponse impulsionnelle : le niveau demandé est exact. */
    double y1[2] = {0}, y2[2] = {0}, somme = 0;
    for (int i = 0; i < 600; i++) {
        double e = i == 0 ? 1 : i == 1 ? -1 : 0, r = 0;
        for (int k = 0; k < b->nr; k++) {
            double y = b->c[k][0] * e + b->c[k][1] * y1[k] + b->c[k][2] * y2[k];
            y2[k] = y1[k];
            y1[k] = y;
            r += y;
        }
        somme += r * r;
    }
    b->echelle = 1 / sqrt(somme);
}
static double duree(const FPhone *p, int derniere, int apres, int finale, double vitesse) {
    const Son *s = &sons[p->son];
    double d = s->duree + .020 * (p->allonge > 4 ? 4 : p->allonge);
    if (derniere)
        d *= p->allonge ? 1.15 : finale ? 1.7 : 1.4;
    else if (apres)
        d *= finale ? 1.5 : 1.1;
    else if (p->fin_mot)
        d *= 1.08;
    /* À grande vitesse les consonnes se compriment moins : elles portent le sens. */
    if (vitesse > 1)
        return voyelle(p->son) ? fmax(d / vitesse, .024) : fmax(d / pow(vitesse, .8), .022);
    return d / vitesse;
}
static double marge_forme(Genre g, Genre autre, double d) {
    double m = g == VOYELLE ? (autre == VOYELLE || autre == GLISSE ? .040 : .045)
               : g == LIQUIDE && (autre == SOURDE || autre == SONORE) ? .035
               : g == GLISSE || g == LIQUIDE ? .012 : .004;
    return fmin(m, .42 * d);
}
static double marge_volume(Genre g, Genre autre, double d) {
    return fmin(doux(g) && doux(autre) ? .022 : .007, .4 * d);
}
static double segment(const FPhone *ph, size_t n, FSon ponctuation, double t, const FReglages *r,
                      size_t indice) {
    size_t derniere = n;
    for (size_t i = 0; i < n; i++)
        if (voyelle(ph[i].son))
            derniere = i;
    /* mélodie */
    double debut = t, td = t, total = 0, H = r->hauteur;
    for (size_t i = 0; i < n; i++) {
        if (i == derniere)
            td = t + total;
        total += duree(&ph[i], i == derniere, derniere < n && i > derniere, i + 1 == n, r->vitesse);
    }
    static const double fins[][2] = {{1.02, 1.17}, {1.08, .80}, {1.00, 1.42}, {1.04, 1.02}};
    const double *f = fins[ponctuation - F_VIRGULE];
#define HAUT(x) (H * pow((x), r->melodie))
    cle1(&hauteur, debut, HAUT(.98));

    int muet_avant = 0;
    for (size_t i = 0; i < n; i++) {
        FSon p = ph[i].son;
        const Son *s = &sons[p];
        double d = duree(&ph[i], i == derniere, derniere < n && i > derniere, i + 1 == n, r->vitesse);
        double a = t, b = t + d;
        Genre avant = i ? sons[ph[i - 1].son].genre : BORD;
        Genre apres = i + 1 < n ? sons[ph[i + 1].son].genre : BORD;
        positions[indice + i] = (size_t)(a * F_FREQ);
        if (ph[i].fin_mot && i != derniere && a > debut + .02 && b < td - .02) {
            double base = 1.03 - .05 * (a - debut) / total;
            cle1(&hauteur, a, HAUT(base * .985));
            cle1(&hauteur, b, HAUT(base * 1.05));
        }
        if (i == derniere && td > debut + .02)
            cle1(&hauteur, td, HAUT(f[0]));

        /* F2 de la voyelle voisine : la suivante, sinon la précédente */
        double f2v = sons[F_E].f2;
        int trouve = 0;
        for (size_t j = i + 1; j < n && !trouve; j++)
            if (ph[j].son < F_P)
                f2v = sons[ph[j].son].f2, trouve = 1;
        for (size_t j = i; j-- > 0 && !trouve;)
            if (ph[j].son < F_P)
                f2v = sons[ph[j].son].f2, trouve = 1;
        double f2 = s->influence >= .9 ? s->f2 + s->influence * f2v
                                       : s->f2 + s->influence * (f2v - s->f2);
        double f3 = s->f3;
        if (p == F_K || p == F_G) { /* F2 et F3 se rejoignent : signature du k et du g */
            f2 = fmax(1450, f2);
            f3 = f2 < 1800 ? 1950 : 2750;
        } else if (p == F_R && i) { /* le r garde la trace de l'occlusive qui précède */
            FSon q = ph[i - 1].son;
            f2 += q == F_K || q == F_G ? 230 : q == F_P || q == F_B || q == F_F || q == F_V ? -230 : 0;
        }
        const double v7[NV] = {s->f1, f2, f3, s->b1, s->b2, s->b3, s->zero};
        cle(&formes, a + marge_forme(s->genre, avant, d), v7);
        cle(&formes, b - marge_forme(s->genre, apres, d), v7);

        int muet_apres = i + 1 < n && ph[i + 1].son >= F_P && !sons[ph[i + 1].son].volume;
        int voisin_muet = muet_avant || muet_apres;
        double vol = p == F_R && voisin_muet ? .24 : s->volume;
        if (!i) {
            cle1(&volume, a, 0);
            cle1(&volume, a + fmin(.025, .4 * d), vol);
        } else
            cle1(&volume, a + marge_volume(s->genre, avant, d), vol);
        if (i + 1 == n) {
            cle1(&volume, b - fmin(p < F_P ? .12 : .08, .55 * d), .9 * vol);
            cle1(&volume, b, 0);
        } else
            cle1(&volume, b - marge_volume(s->genre, apres, d), vol);

        double o = s->genre == NASALE || s->genre == SONORE ? 0 : 1;
        cle1(&ouverture, a + .006, o);
        cle1(&ouverture, b - .006, o);
        if (voyelle(p))
            cle1(&gain, (a + b) / 2, gains[p]);

        if (s->niveau > 0) {
            double niv = s->niveau, m;
            if (s->genre == SOURDE) {
                double deb = b - fmin(p == F_P ? .014 : p == F_T ? .022 : .028, .4 * d);
                m = fmin(.008, (b - deb) * .6);
                ajoute_bruit(s, f2v, (double[]){deb, deb + .002, deb + m, b + .004},
                             (double[]){0, niv, .6 * niv, 0});
            } else if (s->genre == SONORE) {
                if (i + 1 == n) /* en finale, rien ne couvre l'explosion */
                    niv *= .5;
                /* le g se relâche plus lentement que b et d */
                ajoute_bruit(s, f2v,
                             p == F_G ? (double[]){b - .010, b - .002, b + .008, b + .022}
                                      : (double[]){b - .003, b, b + .012, b + .013},
                             p == F_G ? (double[]){0, niv, .7 * niv, 0}
                                      : (double[]){0, niv, .08 * niv, 0});
            }
            else {
                if (p == F_R && voisin_muet)
                    niv *= 1.4;
                m = fmin(p == F_R ? 1 : .03, .4 * d);
                ajoute_bruit(s, f2v, (double[]){a - .010, a + m, b - m, b + .008},
                             (double[]){0, niv, niv, 0});
            }
        }
        muet_avant = p >= F_P && !s->volume;
        t = b;
    }
    cle1(&hauteur, t, HAUT(f[1]));
    return t;
}
int formant_debut(const FPhone *ph, size_t n, const FReglages *r) {
    Piste *p[] = {&formes, &volume, &ouverture, &hauteur, &gain};
    for (int i = 0; i < 5; i++)
        p[i]->n = p[i]->i = 0;
    nb_bruits = premier_bruit = 0;
    erreur = 0;
    pos = fin_enonce = 0;
    alea = 2463534242u;
    silence();
    nb_positions = n + 1;
    while (cap_positions < nb_positions) {
        size_t *q = agrandit(positions, &cap_positions, sizeof *q);
        if (!q)
            return -1;
        positions = q;
    }
    double t = .012, lent = r->vitesse > 1 ? pow(r->vitesse, .8) : r->vitesse;
    cle1(&volume, 0, 0);
    cle1(&ouverture, 0, 1);
    for (size_t i = 0; i < n;) {
        size_t j = i;
        while (j < n && ph[j].son < F_VIRGULE)
            j++;
        FSon fin_seg = j < n ? ph[j].son : F_HIATUS;
        if (j > i)
            t = segment(ph + i, j - i, fin_seg, t, r, i);
        size_t reste = j;
        while (reste < n && ph[reste].son >= F_VIRGULE)
            positions[reste++] = (size_t)(t * F_FREQ);
        if (reste < n) {
            static const double pauses[] = {.17, .34, .34, .035};
            t += pauses[fin_seg - F_VIRGULE] / lent;
        }
        i = reste;
    }
    t += .012; /* laisse finir le dernier bruit */
    positions[n] = (size_t)(t * F_FREQ);
    if (!gain.n)
        cle1(&gain, 0, 1);
    if (erreur)
        return -1;
    if (!formes.n) /* rien à prononcer */
        return 0;
    niveau_sortie = .8 * r->volume;
    fin_enonce = positions[n];
    return 0;
}
size_t formant_position(size_t i) { return i < nb_positions ? positions[i] : 0; }

static void ajoute_bruits(double *x, const double *pulsation) {
    while (premier_bruit < nb_bruits && bruits[premier_bruit].t[3] * F_FREQ < (double)pos)
        premier_bruit++;
    /* Les bruits se chevauchent de peu : deux ou trois candidats suffisent. */
    for (size_t e = premier_bruit; e < nb_bruits && e < premier_bruit + 6; e++) {
        Bruit *b = &bruits[e];
        double d0 = b->t[0] * F_FREQ - (double)pos, d1 = b->t[3] * F_FREQ - (double)pos;
        if (d0 >= BLOC || d1 <= 0)
            continue;
        int i0 = d0 > 0 ? (int)d0 : 0, i1 = d1 < BLOC ? (int)d1 : BLOC, k = 0;
        for (int i = b->lance ? i0 : i0 - 300; i < i1; i++) {
            double blanc = bruit_blanc(), ex = blanc - b->avant, y = 0;
            b->avant = blanc;
            for (int f = 0; f < b->nr; f++) {
                double z = b->c[f][0] * ex + b->c[f][1] * b->y1[f] + b->c[f][2] * b->y2[f];
                b->y2[f] = b->y1[f];
                b->y1[f] = z;
                y += z;
            }
            if (i < i0) /* mise en régime des filtres */
                continue;
            double t = (double)(pos + i) / F_FREQ;
            while (k < 2 && t >= b->t[k + 1])
                k++;
            double env = b->v[k] + (b->v[k + 1] - b->v[k]) * (t - b->t[k]) / (b->t[k + 1] - b->t[k]);
            if (b->module > 0)
                env *= 1 - b->module * (.5 + .5 * cos(2 * PI * pulsation[i]));
            if (env > 0)
                x[i] += y * b->echelle * env;
        }
        b->lance = 1;
    }
}
static int16_t bloc[BLOC];
static size_t formant_bloc(void) {
    double forme[SOUS][NV], f0[SOUS], ouv[SOUS + 1], vol[SOUS + 1], gg[SOUS + 1], x[BLOC], puls[BLOC];
    for (int s = 0; s <= SOUS; s++) {
        double t = (double)(pos + s * PAS) / F_FREQ;
        if (s < SOUS) {
            evalue(&formes, t, forme[s]);
            evalue(&hauteur, t, &f0[s]);
            f0[s] = fmin(800, fmax(30, f0[s]));
        }
        evalue(&ouverture, t, &ouv[s]);
        evalue(&volume, t, &vol[s]);
        evalue(&gain, t, &gg[s]);
        vol[s] *= gg[s] * echelle;
    }
    voix_bloc(forme, f0, ouv, x, puls);
    for (int i = 0; i < BLOC; i++) {
        int s = i / PAS;
        x[i] *= vol[s] + (vol[s + 1] - vol[s]) * (i % PAS) / PAS;
    }
    ajoute_bruits(x, puls);
    for (int i = 0; i < BLOC; i++) {
        double y = x[i] * niveau_sortie, a = fabs(y);
        if (a > .85) /* limiteur doux */
            y = copysign(.85 + .14 * tanh((a - .85) / .14), y);
        bloc[i] = (int16_t)lrint(y * 32767);
    }
    size_t n = fin_enonce - pos < BLOC ? (size_t)(fin_enonce - pos) : BLOC;
    pos += BLOC;
    return n;
}
size_t formant_lire(int16_t *s, size_t max) {
    static size_t dispo, lu;
    size_t n = 0;
    if (!pos)
        dispo = lu = 0;
    while (n < max) {
        if (lu == dispo) {
            if (pos >= fin_enonce)
                break;
            dispo = formant_bloc();
            lu = 0;
        }
        size_t m = dispo - lu < max - n ? dispo - lu : max - n;
        memcpy(s + n, bloc + lu, m * sizeof *s);
        n += m;
        lu += m;
    }
    return n;
}
void formant_ferme(void) {
    Piste *p[] = {&formes, &volume, &ouverture, &hauteur, &gain};
    for (int i = 0; i < 5; i++) {
        free(p[i]->cles);
        p[i]->cles = NULL;
        p[i]->n = p[i]->capacite = 0;
    }
    free(bruits);
    free(positions);
    bruits = NULL;
    positions = NULL;
    nb_bruits = cap_bruits = nb_positions = cap_positions = 0;
    pos = fin_enonce = 0;
}
