#ifndef ECG_H
#define ECG_H

#include <stdio.h>

#define MAX_PICS   1000
#define NB_CARAC   5
#define NB_CLASSES 5
#define K_MAX      15

enum Classe { NORMAL, PREMATURE, PAUSE, BRADYCARDIE, TACHYCARDIE };

typedef struct {
    double *valeurs;
    int n;
    double fs;
} Signal;

typedef struct {
    int pics[MAX_PICS];
    int nb_pics;
    double rr[MAX_PICS];
    double fc[MAX_PICS];
    int type_rr[MAX_PICS];
    int nb_rr;
    double rr_moyen;
    double fc_moyenne;
    int nb_prematures;
    int nb_pauses;
    int bradycardie;
    int tachycardie;
    int classe;
} Analyse;

typedef struct {
    double x[NB_CARAC];
    int classe;
} Exemple;

typedef struct {
    Exemple *exemples;
    int n;
    int k;
    double min[NB_CARAC];
    double max[NB_CARAC];
} Modele;

int    charger_signal(const char *nom_fichier, Signal *s, double fs);
void   generer_signal(Signal *s, double fs, double duree, double fc, double bruit,
                      int anomalie, int position);
void   sauvegarder_signal(const char *nom_fichier, const Signal *s);
void   lisser(const Signal *entree, Signal *sortie);
double calculer_seuil(const Signal *s);
void   liberer_signal(Signal *s);

int    detecter_pics(const Signal *s, double seuil, int *pics);
void   calculer_rr(Analyse *a, double fs);

void   detecter_anomalies(Analyse *a);
void   analyser(const Signal *brut, Signal *lisse, double *seuil, Analyse *a);
void   produire_rapport(const char *nom_fichier, const Signal *s, double seuil,
                        const Analyse *a, int prediction);
const char *nom_classe(int classe);

void   extraire_caracteristiques(const Analyse *a, double x[NB_CARAC]);
int    generer_exemples(Exemple **exemples, int par_classe);
void   entrainer(Modele *m, const Exemple *exemples, int n, int k);
int    predire(const Modele *m, const double x[NB_CARAC]);
double evaluer(const Modele *m, const Exemple *test, int n,
               int confusion[NB_CLASSES][NB_CLASSES]);
void   sauvegarder_modele(const Modele *m, const char *nom_fichier);
int    charger_modele(Modele *m, const char *nom_fichier);
void   liberer_modele(Modele *m);

void   ecrire_json_analyse(FILE *f, const Signal *brut, const Signal *lisse, double seuil,
                           const Analyse *a, const char *source, const char *anomalie,
                           const double x[NB_CARAC], int prediction);
void   ecrire_json_evaluation(FILE *f, const Modele *m, double precision,
                              int confusion[NB_CLASSES][NB_CLASSES]);

int    lancer_serveur(int port);

#endif
