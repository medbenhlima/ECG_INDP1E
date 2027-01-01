#include "ecg.h"

int detecter_pics(const Signal *s, double seuil, int *pics)
{
    int nb = 0;
    int distance_min = (int)(0.2 * s->fs);
    double *v = s->valeurs;

    for (int i = 1; i < s->n - 1 && nb < MAX_PICS; i++) {
        if (v[i] > seuil && v[i] >= v[i - 1] && v[i] > v[i + 1]) {
            if (nb == 0 || i - pics[nb - 1] >= distance_min) {
                pics[nb] = i;
                nb++;
            } else if (v[i] > v[pics[nb - 1]]) {
                pics[nb - 1] = i;
            }
        }
    }
    return nb;
}

void calculer_rr(Analyse *a, double fs)
{
    double somme_rr = 0, somme_fc = 0;
    a->nb_rr = 0;
    a->rr_moyen = 0;
    a->fc_moyenne = 0;

    for (int k = 0; k < a->nb_pics - 1; k++) {
        a->rr[k] = (a->pics[k + 1] - a->pics[k]) / fs;
        a->fc[k] = 60.0 / a->rr[k];
        somme_rr += a->rr[k];
        somme_fc += a->fc[k];
        a->nb_rr++;
    }

    if (a->nb_rr > 0) {
        a->rr_moyen = somme_rr / a->nb_rr;
        a->fc_moyenne = somme_fc / a->nb_rr;
    }
}
