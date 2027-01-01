#include "ecg.h"

const char *nom_classe(int classe)
{
    const char *noms[] = { "NORMAL", "PREMATURE", "PAUSE", "BRADYCARDIE", "TACHYCARDIE" };
    return noms[classe];
}

void detecter_anomalies(Analyse *a)
{
    a->nb_prematures = 0;
    a->nb_pauses = 0;

    for (int k = 0; k < a->nb_rr; k++) {
        a->type_rr[k] = NORMAL;
        if (a->rr[k] < 0.8 * a->rr_moyen) {
            a->type_rr[k] = PREMATURE;
            a->nb_prematures++;
        } else if (a->rr[k] > 1.2 * a->rr_moyen) {
            a->type_rr[k] = PAUSE;
            a->nb_pauses++;
        }
    }

    a->bradycardie = (a->nb_rr > 0 && a->fc_moyenne < 60);
    a->tachycardie = (a->nb_rr > 0 && a->fc_moyenne > 100);

    if (a->tachycardie)            a->classe = TACHYCARDIE;
    else if (a->bradycardie)       a->classe = BRADYCARDIE;
    else if (a->nb_prematures > 0) a->classe = PREMATURE;
    else if (a->nb_pauses > 0)     a->classe = PAUSE;
    else                           a->classe = NORMAL;
}

void analyser(const Signal *brut, Signal *lisse, double *seuil, Analyse *a)
{
    lisser(brut, lisse);
    *seuil = calculer_seuil(lisse);
    a->nb_pics = detecter_pics(lisse, *seuil, a->pics);
    calculer_rr(a, brut->fs);
    detecter_anomalies(a);
}

static void ecrire_rapport(FILE *f, const Signal *s, double seuil, const Analyse *a, int prediction)
{
    fprintf(f, "\n================ RAPPORT D'ANALYSE ECG ================\n");
    fprintf(f, " Mesures              : %d a %.0f Hz (%.2f s)\n", s->n, s->fs, s->n / s->fs);
    fprintf(f, " Seuil                : %.3f\n", seuil);
    fprintf(f, " Battements detectes  : %d\n\n", a->nb_pics);

    fprintf(f, "   n  |  RR (s) | FC (bpm) | remarque\n");
    for (int k = 0; k < a->nb_rr; k++) {
        const char *remarque = "";
        if (a->type_rr[k] == PREMATURE) remarque = "PREMATURE";
        if (a->type_rr[k] == PAUSE)     remarque = "PAUSE";
        fprintf(f, "  %3d | %7.3f | %8.1f | %s\n", k + 1, a->rr[k], a->fc[k], remarque);
    }

    fprintf(f, "\n RR moyen             : %.3f s\n", a->rr_moyen);
    fprintf(f, " FC moyenne           : %.1f bpm\n", a->fc_moyenne);
    fprintf(f, " Battements prematures: %d\n", a->nb_prematures);
    fprintf(f, " Pauses               : %d\n", a->nb_pauses);
    fprintf(f, " Bradycardie          : %s\n", a->bradycardie ? "OUI" : "non");
    fprintf(f, " Tachycardie          : %s\n", a->tachycardie ? "OUI" : "non");
    fprintf(f, "\n CONCLUSION (regles)  : %s\n", nom_classe(a->classe));
    fprintf(f, " PREDICTION (k-NN)    : %s\n", prediction >= 0 ? nom_classe(prediction) : "modele non entraine");
    fprintf(f, "=======================================================\n");
}

void produire_rapport(const char *nom_fichier, const Signal *s, double seuil,
                      const Analyse *a, int prediction)
{
    ecrire_rapport(stdout, s, seuil, a, prediction);

    FILE *f = fopen(nom_fichier, "w");
    ecrire_rapport(f, s, seuil, a, prediction);
    fclose(f);
}
