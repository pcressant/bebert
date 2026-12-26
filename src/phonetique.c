/* Build with -fsigned-char: tables and phoneme sentinels use signed bytes. */
/*
 * Synthé 3 - A speech synthetizer software for french
 *
 * Copyright (C) 1985-2015 by Michel MOREL <michel.morel@unicaen.fr>.
 *
 * Synthé 3 comes with ABSOLUTELY NO WARRANTY.
 *
 * This is free software, placed under the terms of the
 * GNU Lesser General Public License, as published by the Free Software
 * Foundation; either version 2.1 of the License, or (at your option) any
 * later version. Please see the file LICENSE-LGPL for details.
 *
 * Web Page: https://github.com/acceslibreinfo/synthe3
 *
 * This software is maintained by Shérab <Sebastien.Hinderer@ens-lyon.org>.
 */
/* Phonétique de Synthé 3, extraite de src/engine.c de Synthé3-ng 0.6.x.
 * La partie acoustique (diphones) est retirée ; chaque phonème écrit retient
 * en plus la position du texte lue à cet instant. Une seule instance. */
#include "phonetique.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NM_CAR_TEX 10000
#define NM_CAR_TEX_1 (NM_CAR_TEX - 1)
#define NM_CAR_TEX_2 (NM_CAR_TEX - 2)
#define NM_CAR_TEX_8 (NM_CAR_TEX - 8)
#define MARQ_MARQ ((char)248)
#define MARQ_INDEX ((char)237)
#include "tables.h"
static int (*poll_stop)(void);
static short readShort(const char *p) {
    return (short)((unsigned char)p[0] | ((unsigned char)p[1] << 8));
}
#define BVRD 1 // teste le mode bavard
#define NABR 2 // teste le mode non abréviations
#define VOYM 3 // voyelle "mouillée"
#define VOY 4  // voyelle
#define LET 5  // lettre
#define CNS 5  // lettre
#define PONC 6 // ponctuation
#define SYMB 7 // symbole
#define CHIF 8 // chiffre
#define TTT 8  // tout
#define PG 80  // programme (retour au cas général)
#define RB 81  // arbre
#define DC 82  // dictionnaire
#define VOYP 0 // voyelles
#define GLIP 1 // glissantes
#define CNSP 2 // consonnes
#define OU 0
#define WW 0
#define OO 1
#define UU 2
#define II 3
#define AA 4
#define AN 5
#define ON 6
#define EU 7
#define EE 8
#define UN 9
#define YY 10
#define FF 11
#define SS 12
#define HH 13
#define VV 14
#define ZZ 15
#define JJ 16
#define PP 17
#define TT 18
#define KK 19
#define BB 20
#define DD 21
#define GG 22
#define MM 23
#define NN 24
#define LL 25
#define RR 26
#define VR 27 // virgule phon
#define PL 28 // allongement
#define INDEX '_'
#define NULP -2 // nul phon

static char *tTab;

static short aTWin;
static short aTCat;
static short aTPhon1;
static short aTPhon2;
static short aTCatP1;
static short aTCatP2;
static short aChLst1;
static short aChLst2;
static short aChLst3;

static short aCh01;
static short aCh1S;
static short aCh100;
static short aCh100Z;
static short aTabVol;
static short aTabVit;
static short aTabHau;
static short aCateg;
static short aFinAmp;
static short aFinTim;
static short aTraAmp;
static short aTraTim;
static short aDebAmp;
static short aDebTim;
static short aTabAmp;
static short aAdAmp;
static short aTabDeb;
static short a_Huit1;
static short a_Dix1;
static short aXChif;
static short lgTab;
static char *texteLec;
static char *texteEcr;
static short iLec;
static short iEcr;
static unsigned char carac;
static unsigned char categ;
static short ctBava;
static char liaison;
static char *ptArbre;
static char nombre[12];
static short positions[NM_CAR_TEX];

static unsigned char FOIS;
static unsigned char carSuiv(void);
static char tab_tCat(unsigned char c);
static char *tab_chListUnit(char c);
static char *tab_chListDiz(char c);
static char *tab_chListMil(unsigned short int n);
static char *tab_ch01();
static char *tab_ch1S();
static char *tab_ch100();
static char *tab_ch100Z();
static char *tab_getPtTabDeb(unsigned char c);
static char *tab_getPtArbre(char *ptArbre);
static char *tab_getPtArbreRoot(char *ptArbre, unsigned char carac);
static char *tab__Huit1();
static char *tab__Dix1();
static char *tab_XChif();
static void minMajNFois(char *texteAlphaLec, char *texteAlphaEcr);
static void graphemePhoneme(char *texte, char *texPhon);
static void traiteNombre();
static void finNombre(short unsigned int *iN);
static void phonChif(char *ptChif);
static void ecritPhon(char c);
static void ecrit(char c);
static unsigned char tab_tWin(unsigned char carac) {
    if (carac < 32)
        carac = 32;
    if (carac >= 'a' && carac <= 'z')
        carac -= 32;
    if (carac < 123)
        return carac;
    return ((unsigned char *)tTab + aTWin)[carac - 123];
}

static char tab_tCat(unsigned char c) {
    if (c < 32 || c > FOIS)
        return PONC;
    return (tTab + aTCat)[c - 32];
}

static char *tab_chListUnit(char c) { return tTab + readShort(tTab + aChLst1 + 2 * (c - 48)); }

static char *tab_chListDiz(char c) { return tTab + readShort(tTab + aChLst2 + 2 * (c - 49)); }

static char *tab_chListMil(unsigned short int n) {
    return tTab + readShort(tTab + aChLst3 + 2 * (n));
}

static char *tab_ch01() { return tTab + aCh01; }

static char *tab_ch1S() { return tTab + aCh1S; }

static char *tab_ch100() { return tTab + aCh100; }

static char *tab_ch100Z() { return tTab + aCh100Z; }












static char *tab_getPtTabDeb(unsigned char c) {
    short adr = readShort(tTab + aTabDeb + 2 * (c - 32));
    return tTab + adr;
}

static char *tab_getPtArbre(char *ptArbre) {
    short adr = readShort(ptArbre);
    return tTab + adr;
}

static char *tab_getPtArbreRoot(char *ptArbre, unsigned char carac) {
    short adr = readShort(ptArbre);
    adr = readShort(tTab + adr + 2 * (carac - 32));
    return tTab + adr;
}

/* Isolated accented vowels: "e accent aigu" instead of "é aigu", "a accent grave"
 * instead of "a grave"; "e tréma" instead of "é tréma". The historical tables are
 * unchanged: only the final rule (TTT) of these word-start trees is replaced,
 * and its continuation, which names the diacritic, is kept. */
static const struct {
    unsigned char latin1;
    char letter, accent; // accent: insert "accent" before the diacritic
} isolated_vowels[] = {
    {0xE0, AA, 1}, {0xE2, AA, 1}, {0xE1, AA, 1}, {0xE8, EE, 1}, {0xEA, EE, 1},
    {0xEB, EE, 0}, {0xEC, II, 1}, {0xEE, II, 1}, {0xED, II, 1}, {0xF2, OO, 1},
    {0xF4, OO, 1}, {0xF3, OO, 1}, {0xF9, UU, 1}, {0xFB, UU, 1}, {0xFA, UU, 1},
};
static struct {
    const char *rule; // body of the replaced rule in tTab
    char retract;     // phoneme already written by a shared prefix rule, or -1
    char body[12];
} rule_overrides[16];
static size_t rule_override_count;

/* Body (after the condition) of the TTT rule of a tree, or NULL. */
static const char *tab_ruleTTT(const char *tree) {
    for (int rule = 0; rule < 64; rule++) {
        char condition = *tree++;
        const char *body = tree;
        while (*tree < PG)
            tree++;
        if (condition == TTT)
            return body;
        tree += 3;
    }
    return NULL;
}

static void add_override(const char *rule, int skip, char retract, char letter, int accent) {
    static const char name[] = {PL, AA, KK, SS, AN};
    char *p = rule_overrides[rule_override_count].body;
    /* The continuation must start with a pause before the diacritic name. */
    const char *next = tab_getPtArbre((char *)rule + skip + 1);
    if (rule[skip] != RB || next[0] != TTT || next[1] != PL)
        return;
    if (letter == EE) {
        *p++ = EU; // letter name "e"
        *p++ = EU;
    } else
        *p++ = letter;
    if (accent)
        for (size_t i = 0; i < sizeof name; i++)
            *p++ = name[i];
    memcpy(p, rule + skip, 3);
    rule_overrides[rule_override_count].rule = rule;
    rule_overrides[rule_override_count++].retract = retract;
}

static void init_rule_overrides(void) {
    rule_override_count = 0;
    for (size_t i = 0; i < sizeof isolated_vowels / sizeof *isolated_vowels; i++) {
        const char *rule = tab_ruleTTT(tab_getPtTabDeb(tab_tWin(isolated_vowels[i].latin1)));
        if (rule && rule[0] == isolated_vowels[i].letter)
            add_override(rule, 1, -1, isolated_vowels[i].letter, isolated_vowels[i].accent);
    }
    /* "é" is written by the shared rule of every word starting with é; the
     * isolated case is the TTT rule of its continuation tree. */
    const char *rule = tab_ruleTTT(tab_getPtTabDeb(tab_tWin(0xE9)));
    if (rule && rule[0] == EE && rule[1] == RB) {
        rule = tab_ruleTTT(tab_getPtArbre((char *)rule + 2));
        if (rule)
            add_override(rule, 0, EE, EE, 1);
    }
}

static char *rule_override(char *rule) {
    for (size_t i = 0; i < rule_override_count; i++)
        if (rule == rule_overrides[i].rule) {
            if (rule_overrides[i].retract >= 0) {
                if (!iEcr || texteEcr[iEcr - 1] != rule_overrides[i].retract + 65)
                    return rule;
                iEcr--;
            }
            return rule_overrides[i].body;
        }
    return rule;
}

static char *tab__Huit1() { return tTab + a_Huit1; }

static char *tab__Dix1() { return tTab + a_Dix1; }

static char *tab_XChif() { return tTab + aXChif; }

static void minMajNFois(char *texteAlphaLec, char *texteAlphaEcr) {
    short nbFois;
    char chaine[8]; // pour nbFois
    short iLecCherche;

    texteLec = texteAlphaLec;
    texteEcr = texteAlphaEcr;
    iLec = 0;
    iEcr = 0;
    while (true) {
        carac = (unsigned char)texteLec[iLec];
        if (carac)
            iLec++;
        if ((char)carac == MARQ_MARQ) {
            if (texteLec[iLec] == MARQ_INDEX) {
                if (iEcr < NM_CAR_TEX_2) {
                    texteEcr[iEcr++] = MARQ_MARQ;
                    texteEcr[iEcr++] = MARQ_INDEX;
                }
                iLec++;
                continue;
            }
        }
        if (carac == 0)
            break;
        if ((carac < 48 && carac > 32) || carac > 57) { // pas les chiffres ni esp ni tab
            if (texteLec[iLec] == carac) {
                if (texteLec[iLec + 1] == carac) {
                    nbFois = 3; // déjà trois fois
                    for (iLecCherche = iLec + 2; texteLec[iLecCherche] == carac; iLecCherche++)
                        nbFois++;
                    if (iEcr < NM_CAR_TEX_8) {
                        sprintf(chaine, "%d", nbFois);
                        texteEcr[iEcr] = 0; // pour concaténer
                        strcat(texteEcr, chaine);
                        iEcr += strlen(chaine);
                        texteEcr[iEcr++] = FOIS;
                        texteEcr[iEcr++] = (char)tab_tWin(carac);
                        texteEcr[iEcr++] = ' ';
                        iLec = iLecCherche;
                        continue;
                    }
                }
            }
        }
        carac = tab_tWin(carac);
        ecrit(carac);
    }
    texteEcr[iEcr] = 0;
}

static void graphemePhoneme(char *texte, char *texPhon) {
    char cArbre;
    unsigned char caracAnc = 0;
    unsigned char categAnc = 0;
    char *ptArbreAnc = NULL;
    short iLecAnc = 0;
    short iEcrAnc = 0;
    bool sigle = false; // pas de sigle au départ
    short bavard = 0;
    short abrev = 1 - 0;

    texteLec = texte;
    texteEcr = texPhon;
    ctBava = 0;  // pas de bavard provisoire
    liaison = 0; // normal
    iLec = 0;
    iEcr = 0;
    ptArbre = tab_getPtTabDeb(' '); // comme si on était derrière un espace
    if (!carSuiv()) {
        texPhon[iEcr] = 0;
        return;
    }
    while (true) { // traite caractère par caractère
        if (poll_stop && poll_stop()) {
            texPhon[iEcr] = 0;
            return;
        }
        while (true) { // cherche la règle qui s'applique
            cArbre = *ptArbre++;
            if ((unsigned char)cArbre == carac) {
                iLecAnc = iLec;
                iEcrAnc = iEcr;
                ptArbreAnc = ptArbre;
                caracAnc = carac;
                categAnc = categ; // garde anciennes valeurs pour dico non
                carSuiv();
                break; // caractère trouvé
            }
            if (cArbre <= TTT && cArbre >= categ)
                break; // catégorie trouvée
            if (cArbre == BVRD && bavard)
                break;
            if (cArbre == NABR && !abrev)
                break;
            while (true) { // règle non validée, passer à la suivante
                cArbre = *ptArbre++;
                if (cArbre >= PG)
                    break;
            }
            ptArbre += 2;
        }
        while (true) {     // traite la règle validée et prépare l'adresse suivante
            ptArbre = rule_override(ptArbre);
            while (true) { // lit les phonèmes et les écrit
                cArbre = *ptArbre++;
                if (cArbre >= PG)
                    break;
                ecritPhon(cArbre);
            }
            ptArbre = tab_getPtArbre(ptArbre); // prépare adresse suivante
            if (cArbre == RB) {                // arbre : branche
                break;
            } else if (cArbre == PG) { // arbre : racine
                if (*ptArbre > 0)
                    liaison = *ptArbre;
                ptArbre++;
                if (carac == 0) { // fin de l'énoncé
                    liaison = -1;
                    break;
                }
                if (categ == CHIF)
                    traiteNombre();
                else {
                    ptArbre = tab_getPtArbreRoot(ptArbre, carac); // racine
                    if (ptArbre == tab_getPtTabDeb(carac)) {      // début de mot : cherche si sigle
                        if (categ == CNS) {
                            iLecAnc = iLec;
                            iEcrAnc = iEcr;
                            while (true) {
                                carSuiv();
                                if (categ != CNS) {
                                    if (categ == VOY || categ == VOYM)
                                        sigle = false;
                                    else
                                        sigle = true;
                                    break;
                                }
                            }
                            iLec = iLecAnc;
                            iEcr = iEcrAnc;
                        }
                    }
                    carSuiv();
                    if (sigle) {
                        if (categ == LET)
                            categ = PONC;
                        else
                            sigle = false;
                    }
                }
                break;
            } else if (cArbre == DC) {  // dictionnaire
                while (*ptArbre != 0) { // vérifie si la chaine correspond
                    if ((unsigned char)*ptArbre != carac)
                        break;
                    ptArbre++;
                    carSuiv();
                }
                if (*ptArbre == 0) {
                    ptArbre++;
                    sigle = false;
                    continue; // le mot est dans le dico
                } else {      // dico non, restaure les anciennes valeurs
                    carac = caracAnc;
                    categ = categAnc;
                    ptArbre = ptArbreAnc + 3; // début règle suivante
                    iLec = iLecAnc;
                    iEcr = iEcrAnc;
                    break;
                }
            }
        }
        if (liaison < 0)
            break;
    }
    texPhon[iEcr] = 0;
}

static void traiteNombre() {
    unsigned short int nbC = 0;   // nombre de chiffres dans le dernier groupe de 3 chiffres (1 à 3)
    unsigned short int nbGr3 = 0; // nombre de groupes de 3 chiffres (1 à 3)
    unsigned short int iN = 0;    // indice chiffre du nombre
    unsigned short int groupe = 0;    // compte les chiffres dans un groupe continu
    bool petitGroupeInterdit = false; // groupe <3 chiffres interdit (sauf au début)
    short iLecPrec = 0;
    short iEcrPrec = 0;
    short iLecAnc = 0;
    short iEcrAnc = 0;
    unsigned short int nbCAnc = 0;
    unsigned short int nbGr3Anc = 0;
    char c;  // chiffre
    char c1; // chiffre
    char c2; // chiffre

    while (
        true) { // Fabrique un nombre de 12 chiffres max, en enlevant les séparateurs en mode compta
        /* A space may introduce a thousands group, never a punctuation mark
         * or a letter. Speech Dispatcher's symbol pass can insert "5 ,58". */
        if (categ != CHIF) {
            iLec = iLecPrec;
            iEcr = iEcrPrec; // reprend les valeurs avant carSuiv
            break;           // et arrête le nombre
        }
        if (nbC == 3) {
            if (nbGr3 == 3) {              // dépasse la taille max du nombre
                if (petitGroupeInterdit) { // il y a déjà eu au moins un séparateur (mode compta)
                    nbGr3 = nbGr3Anc;
                    nbC = nbCAnc;
                    iLec = iLecAnc;
                    iEcr = iEcrAnc; // reprend les valeurs anciennes
                    break;          // et arrête le nombre
                }
                iLec = iLecPrec;
                iEcr = iEcrPrec; // reprend les valeurs avant carSuiv
                break;           // et arrête le nombre
            } else {
                nbGr3++;
                nbC = 1;
            }
        } else
            nbC++;
        nombre[iN++] = carac;
        groupe++;
        iLecPrec = iLec;
        iEcrPrec = iEcr; // sauvegarde
        carSuiv();
        if (1) {
            if (carac == ' ') {                // séparateur
                if (groupe != 3) {             // pas groupe 3 chiffres
                    if (petitGroupeInterdit) { // c'est interdit
                        nbGr3 = nbGr3Anc;
                        nbC = nbCAnc;
                        iLec = iLecAnc;
                        iEcr = iEcrAnc;      // reprend les valeurs anciennes
                        break;               // et arrête le nombre
                    } else if (groupe > 3) { // groupe>3
                        iLec = iLecPrec;
                        iEcr = iEcrPrec; // reprend les valeurs avant carSuiv
                        break;           // et arrête le nombre
                    }
                }
                groupe = 0;
                petitGroupeInterdit = true; // maintenant, groupe<3 chiffres interdit
                nbGr3Anc = nbGr3;
                nbCAnc = nbC;
                iLecAnc = iLecPrec;
                iEcrAnc = iEcrPrec; // sauve les valeurs actuelles (avant carSuiv précédent)
                carSuiv();
            } else if (categ != CHIF) {                    // fin obligée
                if (groupe == 3 || !petitGroupeInterdit) { // groupe OK
                    iLec = iLecPrec;
                    iEcr = iEcrPrec; // reprend les valeurs avant carSuiv
                    break;           // et arrête le nombre
                } else {             // interdit
                    nbGr3 = nbGr3Anc;
                    nbC = nbCAnc;
                    iLec = iLecAnc;
                    iEcr = iEcrAnc; // reprend les valeurs anciennes
                    break;          // et arrête le nombre
                }
            }
        }
    }
    iN = 0;
    while (nombre[iN] == '0') { // nombre commençant par zéro
        phonChif(tab_ch01());   //"zéro"
        iN++;
        nbC--;
        if (nbC == 0) {
            nbC = 3;
            if (nbGr3 == 0) {
                finNombre(&(iN));
                return;
            } else {
                nbGr3--;
            }
        }
    }
    while (true) {
        c = nombre[iN++]; // nbC=1, 2, 3
        switch (nbC) {
        case 3: //... nnn ...
            nbC--;
            if (c == '0')
                continue;              //... 0nn ...
            else if (c == '1')         //... 1nn ...
                phonChif(tab_ch100()); //"sâ[t]"
            else {
                phonChif(tab_chListUnit(c)); //"de:", "trwa:", "kat", ...
                phonChif(tab_ch100Z());      //"sâ:[z]"
            }
            break;
        case 2: //...nn ...
            nbC--;
            if (c == '0')
                continue;                          //...0n ...
            else if (c == '1' && nombre[iN] < '7') //...10 ... à ...16 ...
                break;
            else {
                phonChif(tab_chListDiz(c)); //"diz", "vî:[t]", "trât", "karâ:t", ...
                if (c == '2') {             //...2n ...
                    if (nombre[iN] > '0')   //...21 ... à ...29 ...
                        ecritPhon(TT);
                } else if ((c == '7' || c == '9') && nombre[iN] > '6')
                    phonChif(tab_chListDiz('1'));
            }
            break;
        case 1: //...n ...
            nbC--;
            c1 = 0;
            c2 = 0;
            if (iN > 1)
                c1 = nombre[iN - 2];
            if (iN > 2)
                c2 = nombre[iN - 3];
            if (c == '1') {
                if (c1 > '1' && c1 < '8') { //...21 ... à ...71 ...
                    ecritPhon(EE);
                    ecritPhon(PL);    //"é:"
                } else if (c1 == '8') //...81 ...
                    ecritPhon(VR);    //","
            }
            if (c < '7' &&
                (c1 == '1' || c1 == '7' ||
                 c1 == '9')) //...10 ... à ...16 ..., ...70 ... à ...76 ..., ...90 ... à ...96 ...
                phonChif(tab_chListUnit(c + 10)); //"di", "ô:z", "dùz", ...
            else if (iN == 1 ||
                     (c1 == '0' && c2 == '0')) { // n, n nnn, n nnn nnn, n nnn nnn nnn, ... 00n ...
                if (c == '1') {                  // 1, 1 nnn, 1 nnn nnn, 1 nnn nnn nnn, ... 001 ...
                    if (nbGr3 != 1)
                        phonChif(tab_ch1S()); //"î:"
                } else
                    phonChif(tab_chListUnit(c)); //"de:", "trwa:", "kat", ...
            } else
                phonChif(tab_chListUnit(c)); //"î", "de:", "trwa:", "kat", ...
            if (nbGr3 == 0) {
                finNombre(&(iN));
                return;
            } else { //... nnn
                nbGr3--;
                nbC = 3;
                if (c != '0' || c1 != '0' || c2 != '0') // sauf ... 000 ...
                    phonChif(tab_chListMil(nbGr3));     //"mil", "milyô", "milya::r"
            }
        }
    }
}

static void finNombre(short unsigned int *iN) {
    char c;
    char c1;

    c = nombre[--(*iN)];
    if (c == '8')
        ptArbre = tab__Huit1();
    else {
        c1 = 0;
        if ((*iN) > 0)
            c1 = nombre[(*iN) - 1];
        if ((c1 == '0' || (c1 > '1' && c1 < '7') || c1 == '8' || c1 == 0) && c == '5')
            ecritPhon(KK);
        if (((c1 == '1' || c1 == '7' || c1 == '9') && c == '0') ||
            (c1 != '1' && c1 != '7' && c1 != '9' && c == '6'))
            ptArbre = tab__Dix1();
        else
            ptArbre = tab_XChif();
    }
    carSuiv();
}

static void phonChif(char *ptChif) {
    char c;

    if (*ptChif == 80)
        return; //...0
    while (true) {
        c = *ptChif++;
        if (c == 80)
            break;
        ecritPhon(c);
    }
    liaison = *ptChif;
}

static unsigned char carSuiv(void) {
    while (true) {
        carac = (unsigned char)texteLec[iLec];
        if (carac)
            iLec++;
        if ((char)carac == MARQ_MARQ) {
            if (texteLec[iLec] == MARQ_INDEX) {
                ecrit(INDEX);
                iLec++;
                continue;
            }
        }
        break;
    }
    categ = tab_tCat(carac);
    return carac;
}

static void ecritPhon(char c) {
    if (liaison > 0) {
        if ((liaison < 10 && c > 9) || (liaison > 9 && c < 10)) { // liaison possible
            ecrit(liaison + 65); // évite 0 et rend visibles les caractères
        }
    }
    ecrit(c + 65); // évite 0 et rend visibles les caractères
    liaison = 0;
}

static void ecrit(char c) {
    if (iEcr < NM_CAR_TEX_1) {
        positions[iEcr] = iLec;
        texteEcr[iEcr++] = c;
    }
}

void phonetique_init(void) {
    tTab = (char *)voice_tables;
    aTWin = readShort(tTab + 0);
    aTCat = readShort(tTab + 2);
    aTPhon1 = readShort(tTab + 4);
    aTPhon2 = readShort(tTab + 6);
    aTCatP1 = readShort(tTab + 8);
    aTCatP2 = readShort(tTab + 10);
    aChLst1 = readShort(tTab + 12);
    aChLst2 = readShort(tTab + 14);
    aChLst3 = readShort(tTab + 16);
    aCh01 = readShort(tTab + 18);
    aCh1S = readShort(tTab + 20);
    aCh100 = readShort(tTab + 22);
    aCh100Z = readShort(tTab + 24);
    aTabVol = readShort(tTab + 26);
    aTabVit = readShort(tTab + 28);
    aTabHau = readShort(tTab + 30);
    aCateg = readShort(tTab + 32);
    aFinAmp = readShort(tTab + 34);
    aFinTim = readShort(tTab + 36);
    aTraAmp = readShort(tTab + 38);
    aTraTim = readShort(tTab + 40);
    aDebAmp = readShort(tTab + 42);
    aDebTim = readShort(tTab + 44);
    aTabAmp = readShort(tTab + 46);
    aAdAmp = readShort(tTab + 48);
    aTabDeb = readShort(tTab + 50);
    a_Huit1 = readShort(tTab + 52);
    a_Dix1 = readShort(tTab + 54);
    aXChif = readShort(tTab + 56);
    lgTab = readShort(tTab + 58);
    FOIS = (unsigned char)tTab[60];
    init_rule_overrides();
}

int phonetiser(const char *latin1, int (*stop)(void), Phonetique *r) {
    static char indexed[1024], alpha[NM_CAR_TEX], phon[NM_CAR_TEX];
    size_t n = strlen(latin1), j = 0;
    if (n > 240)
        return -1;
    memset(indexed, 0, sizeof indexed);
    memset(alpha, 0, sizeof alpha);
    memset(phon, 0, sizeof phon);
    /* Marques automatiques de fin de mot, comme l'original : elles ont un effet
     * sur les règles. La k-ième marque '_' correspond à fins[k]. */
    r->nb_mots = 0;
    bool word = false;
    for (size_t i = 0; i < n; ++i) {
        bool valid = latin1[i] != ' ' && latin1[i] != '\n' && latin1[i] != '\r';
        if (!valid && word) {
            r->fins[r->nb_mots++] = i;
            indexed[j++] = MARQ_MARQ;
            indexed[j++] = MARQ_INDEX;
        }
        word = valid;
        indexed[j++] = latin1[i];
    }
    r->fins[r->nb_mots++] = n;
    indexed[j++] = MARQ_MARQ;
    indexed[j++] = MARQ_INDEX;
    poll_stop = stop;
    minMajNFois(indexed, alpha);
    graphemePhoneme(alpha, phon);
    r->sons = phon;
    r->positions = positions;
    r->texte = alpha;
    return stop && stop() ? 1 : 0;
}
unsigned char phonetique_lettre(unsigned char latin1) { return tab_tWin(latin1); }
