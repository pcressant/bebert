/* SPDX-License-Identifier: GPL-2.0-or-later
 * Console : texte français ou sons -> haut-parleurs (pw-play) ou fichier WAV. */
#define _POSIX_C_SOURCE 200809L
#include "text.h"
#include "voix.h"
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static FReglages r = {1, 120, 1, 1};
static FILE *sortie;
static size_t ecrits;
static int montre, mode_sons, muet;
static volatile sig_atomic_t coupe;
static void sur_int(int s) { (void)s; coupe = 1; }
static int arret(void) { return coupe; }
static void affiche(void) {
    size_t n;
    const FPhone *p = voix_sons(&n);
    for (size_t i = 0; i < n; i++)
        printf("%s%s ", formant_noms[p[i].son], p[i].fin_mot ? "'" : "");
    puts("");
}
static int vide(void) {
    int16_t s[1024];
    size_t n;
    while (!coupe && (n = voix_lire(s, 1024))) {
        if (sortie && fwrite(s, 2, n, sortie) != n)
            return 1;
        ecrits += n;
    }
    return coupe;
}
static int emet(void *c, const char *t, const S3Mark *m, size_t n) {
    (void)c, (void)m, (void)n;
    int e = voix_debut(t, &r, arret);
    if (e)
        return e;
    if (montre)
        affiche();
    return vide();
}
static int marque(void *c, const S3Mark *m) { (void)c, (void)m; return 0; }
static int stop(void *c) { (void)c; return coupe; }
static int dire_sons(char *l) {
    static FPhone p[2000];
    size_t n = 0;
    for (char *m = strtok(l, " \t"); m && n < 2000; m = strtok(NULL, " \t")) {
        int i = 0;
        while (i < F_NB && strcmp(m, formant_noms[i]))
            i++;
        if (i == F_NB) {
            fprintf(stderr, "Son inconnu : « %s »\n", m);
            return 1;
        }
        p[n++].son = (FSon)i;
    }
    return formant_debut(p, n, &r) || vide();
}
static int dire(char *l) {
    if (mode_sons)
        return dire_sons(l);
    S3Text t = {.emit = emet, .emit_mark = marque, .stop = stop};
    s3_text_append(&t, l);
    s3_text_finish(&t);
    s3_text_clear(&t);
    return t.status;
}
static int joue(char *l) {
    if (!muet && !(sortie = popen("exec pw-play --raw --format s16 --rate 44100 --channels 1 -", "w"))) {
        perror("pw-play");
        return 1;
    }
    int e = dire(l);
    if (!muet && pclose(sortie) && !coupe)
        e = 1, fputs("pw-play a échoué\n", stderr);
    sortie = NULL;
    return e;
}
static void le32(FILE *f, uint32_t v, int n) { while (n--) putc(v & 255, f), v >>= 8; }
static void entete(FILE *f) {
    uint32_t o = (uint32_t)(ecrits * 2);
    rewind(f);
    fputs("RIFF", f), le32(f, 36 + o, 4), fputs("WAVEfmt ", f), le32(f, 16, 4), le32(f, 1, 2);
    le32(f, 1, 2), le32(f, F_FREQ, 4), le32(f, F_FREQ * 2, 4), le32(f, 2, 2), le32(f, 16, 2);
    fputs("data", f), le32(f, o, 4);
}
static void aide(void) {
    puts("parler [options] [\"texte\"]      sans texte : lit chaque ligne tapée\n"
         "  -o fichier.wav   écrit un fichier au lieu de jouer\n"
         "  -v 1.0           vitesse (0.3 à 6)\n"
         "  -h 120           hauteur en Hz (50 à 500)\n"
         "  -m 1.0           mélodie (0 plate, 2 marquée)\n"
         "  -s               l'entrée est une suite de sons : b on j ou r\n"
         "  -p               affiche les sons prononcés\n"
         "  -n               ne joue rien");
}
int main(int argc, char **argv) {
    const char *wav = NULL;
    int o;
    while ((o = getopt(argc, argv, "o:v:h:m:spn")) != -1)
        switch (o) {
        case 'o': wav = optarg; break;
        case 'v': r.vitesse = fmin(6, fmax(.3, atof(optarg))); break;
        case 'h': r.hauteur = fmin(500, fmax(50, atof(optarg))); break;
        case 'm': r.melodie = fmin(3, fmax(0, atof(optarg))); break;
        case 's': mode_sons = 1; break;
        case 'p': montre = 1; break;
        case 'n': muet = 1; break;
        default: aide(); return 2;
        }
    sigaction(SIGINT, &(struct sigaction){.sa_handler = sur_int}, NULL);
    signal(SIGPIPE, SIG_IGN);
    voix_init();
    int e = 0, tty = isatty(0);
    if (wav) {
        if (!(sortie = fopen(wav, "wb"))) {
            perror(wav);
            return 1;
        }
        entete(sortie);
    }
    if (optind < argc)
        e = wav ? dire(argv[optind]) : joue(argv[optind]);
    else {
        char *l = NULL;
        size_t c = 0;
        if (tty)
            puts("Tapez du texte, Entrée pour l'entendre, Ctrl-D pour sortir.");
        for (;;) {
            coupe = 0;
            if (tty)
                fputs("voix> ", stdout), fflush(stdout);
            if (getline(&l, &c, stdin) < 0) {
                if (coupe && !feof(stdin)) {
                    clearerr(stdin), puts("");
                    continue;
                }
                break;
            }
            l[strcspn(l, "\n")] = 0;
            if (*l)
                e = wav ? dire(l) : joue(l);
        }
        free(l);
    }
    if (wav) {
        entete(sortie);
        if (fclose(sortie))
            perror(wav), e = 1;
    }
    voix_ferme();
    return e ? 1 : 0;
}
