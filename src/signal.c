#include <stdlib.h>
#include <math.h>
#include "ecg.h"

int charger_signal(const char *nom_fichier, Signal *s, double fs)
{
    FILE *f = fopen(nom_fichier, "r");
    if (f == NULL) return 0;

    int capacite = 1000;
    double v;
    s->valeurs = malloc(capacite * sizeof(double));
    s->n = 0;
    s->fs = fs;

    while (fscanf(f, "%lf", &v) == 1) {
        if (s->n == capacite) {
            capacite = capacite * 2;
            s->valeurs = realloc(s->valeurs, capacite * sizeof(double));
        }
        s->valeurs[s->n] = v;
        s->n++;
    }
    fclose(f);

    if (s->n == 0) {
        liberer_signal(s);
        return 0;
    }
    return 1;
}

static double bosse(double t, double centre, double largeur)
{
    double d = (t - centre) / largeur;
    return exp(-0.5 * d * d);
}

void generer_signal(Signal *s, double fs, double duree, double fc, double bruit,
                    int anomalie, int position)
{
    if (anomalie == BRADYCARDIE && fc >= 60) fc = 45;
    if (anomalie == TACHYCARDIE && fc <= 100) fc = 130;

    s->fs = fs;
    s->n = (int)(duree * fs);
    s->valeurs = calloc(s->n, sizeof(double));

    double rr = 60.0 / fc;
    if (position < 0) position = (int)(duree / rr) / 2;

    double t_battement = 0.4;
    for (int k = 0; t_battement < duree; k++) {
        for (int i = 0; i < s->n; i++) {
            double t = i / fs;
            s->valeurs[i] += 0.15 * bosse(t, t_battement - 0.16, 0.025)
                           + 1.00 * bosse(t, t_battement, 0.010)
                           + 0.30 * bosse(t, t_battement + 0.25, 0.040);
        }
        if (k == position && anomalie == PREMATURE)  t_battement += 0.6 * rr;
        else if (k == position && anomalie == PAUSE) t_battement += 1.7 * rr;
        else                                         t_battement += rr;
    }

    for (int i = 0; i < s->n; i++)
        s->valeurs[i] += bruit * (2.0 * rand() / RAND_MAX - 1.0);
}

void sauvegarder_signal(const char *nom_fichier, const Signal *s)
{
    FILE *f = fopen(nom_fichier, "w");
    for (int i = 0; i < s->n; i++)
        fprintf(f, "%.5f\n", s->valeurs[i]);
    fclose(f);
}

void lisser(const Signal *entree, Signal *sortie)
{
    sortie->n = entree->n;
    sortie->fs = entree->fs;
    sortie->valeurs = malloc(entree->n * sizeof(double));

    for (int i = 0; i < entree->n; i++) {
        double somme = 0;
        int compte = 0;
        for (int j = i - 2; j <= i + 2; j++) {
            if (j >= 0 && j < entree->n) {
                somme += entree->valeurs[j];
                compte++;
            }
        }
        sortie->valeurs[i] = somme / compte;
    }
}

double calculer_seuil(const Signal *s)
{
    double max = s->valeurs[0];
    for (int i = 1; i < s->n; i++)
        if (s->valeurs[i] > max) max = s->valeurs[i];
    return 0.6 * max;
}

void liberer_signal(Signal *s)
{
    free(s->valeurs);
    s->valeurs = NULL;
    s->n = 0;
}
