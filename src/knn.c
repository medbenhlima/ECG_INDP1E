#include <stdlib.h>
#include <math.h>
#include "ecg.h"

static double alea(double a, double b)
{
    return a + (b - a) * rand() / (double) RAND_MAX;
}

void extraire_caracteristiques(const Analyse *a, double x[NB_CARAC])
{
    for (int j = 0; j < NB_CARAC; j++) x[j] = 0;
    if (a->nb_rr == 0) return;

    double rr_min = a->rr[0], rr_max = a->rr[0], variance = 0;
    for (int k = 0; k < a->nb_rr; k++) {
        if (a->rr[k] < rr_min) rr_min = a->rr[k];
        if (a->rr[k] > rr_max) rr_max = a->rr[k];
        variance += (a->rr[k] - a->rr_moyen) * (a->rr[k] - a->rr_moyen);
    }

    x[0] = a->fc_moyenne;
    x[1] = a->rr_moyen;
    x[2] = rr_min / a->rr_moyen;
    x[3] = rr_max / a->rr_moyen;
    x[4] = sqrt(variance / a->nb_rr);
}

int generer_exemples(Exemple **exemples, int par_classe)
{
    static Analyse a;
    int n = par_classe * NB_CLASSES;
    *exemples = malloc(n * sizeof(Exemple));

    for (int i = 0; i < n; i++) {
        int c = i / par_classe;
        double fc = alea(62, 95);
        if (c == BRADYCARDIE) fc = alea(38, 56);
        if (c == TACHYCARDIE) fc = alea(106, 150);
        int nb_battements = (int)(10 * fc / 60);
        int position = 2 + rand() % (nb_battements - 4);

        Signal brut, lisse;
        double seuil;
        generer_signal(&brut, 250, 10, fc, alea(0.02, 0.15), c, position);
        analyser(&brut, &lisse, &seuil, &a);
        extraire_caracteristiques(&a, (*exemples)[i].x);
        (*exemples)[i].classe = c;
        liberer_signal(&brut);
        liberer_signal(&lisse);
    }

    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Exemple tmp = (*exemples)[i];
        (*exemples)[i] = (*exemples)[j];
        (*exemples)[j] = tmp;
    }
    return n;
}

static void normaliser(const Modele *m, const double x[NB_CARAC], double z[NB_CARAC])
{
    for (int j = 0; j < NB_CARAC; j++) {
        double etendue = m->max[j] - m->min[j];
        z[j] = (etendue > 0) ? (x[j] - m->min[j]) / etendue : 0;
    }
}

void entrainer(Modele *m, const Exemple *exemples, int n, int k)
{
    m->n = n;
    m->k = (k > K_MAX) ? K_MAX : k;
    m->exemples = malloc(n * sizeof(Exemple));

    for (int j = 0; j < NB_CARAC; j++) {
        m->min[j] = exemples[0].x[j];
        m->max[j] = exemples[0].x[j];
        for (int i = 1; i < n; i++) {
            if (exemples[i].x[j] < m->min[j]) m->min[j] = exemples[i].x[j];
            if (exemples[i].x[j] > m->max[j]) m->max[j] = exemples[i].x[j];
        }
    }

    for (int i = 0; i < n; i++) {
        normaliser(m, exemples[i].x, m->exemples[i].x);
        m->exemples[i].classe = exemples[i].classe;
    }
}

static double distance(const double a[NB_CARAC], const double b[NB_CARAC])
{
    double somme = 0;
    for (int j = 0; j < NB_CARAC; j++)
        somme += (a[j] - b[j]) * (a[j] - b[j]);
    return sqrt(somme);
}

int predire(const Modele *m, const double x[NB_CARAC])
{
    double z[NB_CARAC];
    double dist_proches[K_MAX];
    int classe_proches[K_MAX];
    int nb = 0;
    int k = (m->k < m->n) ? m->k : m->n;

    normaliser(m, x, z);

    for (int i = 0; i < m->n; i++) {
        double d = distance(z, m->exemples[i].x);
        if (nb < k) nb++;
        else if (d >= dist_proches[k - 1]) continue;

        int j = nb - 1;
        while (j > 0 && dist_proches[j - 1] > d) {
            dist_proches[j] = dist_proches[j - 1];
            classe_proches[j] = classe_proches[j - 1];
            j--;
        }
        dist_proches[j] = d;
        classe_proches[j] = m->exemples[i].classe;
    }

    int votes[NB_CLASSES] = {0};
    for (int j = 0; j < nb; j++)
        votes[classe_proches[j]]++;

    int gagnant = classe_proches[0];
    for (int c = 0; c < NB_CLASSES; c++)
        if (votes[c] > votes[gagnant]) gagnant = c;
    return gagnant;
}

double evaluer(const Modele *m, const Exemple *test, int n,
               int confusion[NB_CLASSES][NB_CLASSES])
{
    int bons = 0;
    for (int i = 0; i < NB_CLASSES; i++)
        for (int j = 0; j < NB_CLASSES; j++)
            confusion[i][j] = 0;

    for (int i = 0; i < n; i++) {
        int p = predire(m, test[i].x);
        confusion[test[i].classe][p]++;
        if (p == test[i].classe) bons++;
    }
    return (double) bons / n;
}

void sauvegarder_modele(const Modele *m, const char *nom_fichier)
{
    FILE *f = fopen(nom_fichier, "w");
    fprintf(f, "%d %d\n", m->k, m->n);
    for (int j = 0; j < NB_CARAC; j++) fprintf(f, "%f ", m->min[j]);
    fprintf(f, "\n");
    for (int j = 0; j < NB_CARAC; j++) fprintf(f, "%f ", m->max[j]);
    fprintf(f, "\n");
    for (int i = 0; i < m->n; i++) {
        for (int j = 0; j < NB_CARAC; j++) fprintf(f, "%f ", m->exemples[i].x[j]);
        fprintf(f, "%d\n", m->exemples[i].classe);
    }
    fclose(f);
}

int charger_modele(Modele *m, const char *nom_fichier)
{
    FILE *f = fopen(nom_fichier, "r");
    if (f == NULL) return 0;
    if (fscanf(f, "%d %d", &m->k, &m->n) != 2 || m->n <= 0) {
        fclose(f);
        return 0;
    }

    for (int j = 0; j < NB_CARAC; j++) fscanf(f, "%lf", &m->min[j]);
    for (int j = 0; j < NB_CARAC; j++) fscanf(f, "%lf", &m->max[j]);
    m->exemples = malloc(m->n * sizeof(Exemple));
    for (int i = 0; i < m->n; i++) {
        for (int j = 0; j < NB_CARAC; j++) fscanf(f, "%lf", &m->exemples[i].x[j]);
        fscanf(f, "%d", &m->exemples[i].classe);
    }
    fclose(f);
    return 1;
}

void liberer_modele(Modele *m)
{
    free(m->exemples);
    m->exemples = NULL;
    m->n = 0;
}
