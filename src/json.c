#include "ecg.h"

static void tableau_reels(FILE *f, const char *nom, const double *t, int n)
{
    fprintf(f, "\"%s\": [", nom);
    for (int i = 0; i < n; i++)
        fprintf(f, "%s%.4f", i ? "," : "", t[i]);
    fprintf(f, "],\n");
}

static void tableau_entiers(FILE *f, const char *nom, const int *t, int n)
{
    fprintf(f, "\"%s\": [", nom);
    for (int i = 0; i < n; i++)
        fprintf(f, "%s%d", i ? "," : "", t[i]);
    fprintf(f, "],\n");
}

void ecrire_json_analyse(FILE *f, const Signal *brut, const Signal *lisse, double seuil,
                         const Analyse *a, const char *source, const char *anomalie,
                         const double x[NB_CARAC], int prediction)
{
    fprintf(f, "{\n");
    fprintf(f, "\"source\": \"%s\",\n", source);
    fprintf(f, "\"anomalie\": \"%s\",\n", anomalie);
    fprintf(f, "\"fs\": %.2f,\n", brut->fs);
    fprintf(f, "\"seuil\": %.4f,\n", seuil);
    tableau_reels(f, "brut", brut->valeurs, brut->n);
    tableau_reels(f, "lisse", lisse->valeurs, lisse->n);
    tableau_entiers(f, "pics", a->pics, a->nb_pics);
    tableau_reels(f, "rr", a->rr, a->nb_rr);
    tableau_reels(f, "fc", a->fc, a->nb_rr);
    tableau_entiers(f, "type_rr", a->type_rr, a->nb_rr);
    tableau_reels(f, "caracteristiques", x, NB_CARAC);
    fprintf(f, "\"rr_moyen\": %.4f,\n", a->rr_moyen);
    fprintf(f, "\"fc_moyenne\": %.2f,\n", a->fc_moyenne);
    fprintf(f, "\"nb_prematures\": %d,\n", a->nb_prematures);
    fprintf(f, "\"nb_pauses\": %d,\n", a->nb_pauses);
    fprintf(f, "\"bradycardie\": %d,\n", a->bradycardie);
    fprintf(f, "\"tachycardie\": %d,\n", a->tachycardie);
    fprintf(f, "\"classe\": \"%s\",\n", nom_classe(a->classe));
    if (prediction >= 0) fprintf(f, "\"prediction\": \"%s\"\n}\n", nom_classe(prediction));
    else                 fprintf(f, "\"prediction\": null\n}\n");
}

void ecrire_json_evaluation(FILE *f, const Modele *m, double precision,
                            int confusion[NB_CLASSES][NB_CLASSES])
{
    fprintf(f, "{\n\"k\": %d,\n\"n_apprentissage\": %d,\n", m->k, m->n);
    fprintf(f, "\"precision\": %.4f,\n", precision);
    tableau_reels(f, "min", m->min, NB_CARAC);
    tableau_reels(f, "max", m->max, NB_CARAC);

    fprintf(f, "\"confusion\": [");
    for (int i = 0; i < NB_CLASSES; i++) {
        fprintf(f, "%s[", i ? "," : "");
        for (int j = 0; j < NB_CLASSES; j++)
            fprintf(f, "%s%d", j ? "," : "", confusion[i][j]);
        fprintf(f, "]");
    }
    fprintf(f, "],\n");

    fprintf(f, "\"points\": [");
    for (int i = 0; i < m->n; i++)
        fprintf(f, "%s[%.4f,%.4f,%d]", i ? "," : "",
                m->exemples[i].x[0], m->exemples[i].x[4], m->exemples[i].classe);
    fprintf(f, "]\n}\n");
}
