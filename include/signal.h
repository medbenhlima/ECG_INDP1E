/*
 * signal.h  -  Partie 1 du projet ECG
 *
 *   F1 : chargement ou generation du signal   -> charger_signal(), generer_signal()
 *   F2 : nettoyage (moyenne sur 5 mesures)    -> lisser()
 *   F3 : fixation du seuil (60 % du maximum)  -> calculer_seuil()
 */
#ifndef SIGNAL_H
#define SIGNAL_H

/* Un signal = un tableau de mesures alloue dynamiquement + sa frequence. */
typedef struct {
    double *valeurs;   /* les mesures (une par echantillon)          */
    int     n;         /* nombre de mesures                          */
    double  fs;        /* frequence d'echantillonnage en Hz (ex 250) */
} Signal;

/* Anomalies que l'on peut injecter dans un signal genere. */
enum Anomalie { NORMAL = 0, PREMATURE, PAUSE, BRADYCARDIE, TACHYCARDIE };

#define DEMI_FENETRE  2      /* fenetre de lissage = 2*2+1 = 5 mesures */
#define POURCENT_SEUIL 0.60  /* seuil = 60 % du maximum                 */

/* ---------- F1 ---------- */
int  charger_signal(const char *nom_fichier, Signal *s, double fs);
int  generer_signal(Signal *s, double fs, double duree, double fc,
                    double bruit, int anomalie);

/* ---------- F2 ---------- */
int  lisser(const Signal *entree, Signal *sortie);

/* ---------- F3 ---------- */
double calculer_seuil(const Signal *s);

/* ---------- Outils ---------- */
double valeur_max(const Signal *s);
double valeur_min(const Signal *s);
const char *nom_anomalie(int anomalie);
int  sauvegarder_signal(const char *nom_fichier, const Signal *s);
int  exporter_visualisation(const char *nom_fichier, const Signal *brut,
                            const Signal *lisse, double seuil,
                            const char *source, const char *anomalie);
void liberer_signal(Signal *s);

#endif
