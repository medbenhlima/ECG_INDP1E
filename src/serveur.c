#include <winsock2.h>
#include <stdlib.h>
#include <string.h>
#include "ecg.h"

#define FICHIER_RAPPORT "resultats/rapport.txt"
#define FICHIER_MODELE  "resultats/modele_knn.txt"
#define FICHIER_ANALYSE "resultats/analyse.json"
#define FICHIER_EVAL    "resultats/evaluation.json"
#define FICHIER_GENERE  "donnees/signal_genere.txt"

static char dernier_fichier[200] = "";
static char derniere_source[200] = "";
static char derniere_anomalie[20] = "";
static double dernier_fs = 250;

static double param(const char *q, const char *nom, double defaut)
{
    char motif[50];
    sprintf(motif, "%s=", nom);
    const char *p = strstr(q, motif);
    return p ? atof(p + strlen(motif)) : defaut;
}

static void param_texte(const char *q, const char *nom, char *sortie, int taille)
{
    char motif[50];
    int n = 0;
    sprintf(motif, "%s=", nom);
    const char *p = strstr(q, motif);
    if (p != NULL) {
        for (p += strlen(motif); *p && *p != '&' && n < taille - 1; p++)
            if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
                (*p >= '0' && *p <= '9') || *p == '.' || *p == '_' || *p == '-')
                sortie[n++] = *p;
    }
    sortie[n] = '\0';
}

static void repondre(SOCKET s, const char *type, const char *corps, long taille)
{
    char entete[200];
    int n = sprintf(entete, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %ld\r\n"
                            "Connection: close\r\n\r\n", type, taille);
    send(s, entete, n, 0);
    while (taille > 0) {
        int envoye = send(s, corps, (int) taille, 0);
        if (envoye <= 0) break;
        corps += envoye;
        taille -= envoye;
    }
}

static void repondre_erreur(SOCKET s, const char *message)
{
    char corps[200];
    int n = sprintf(corps, "{\"erreur\": \"%s\"}", message);
    repondre(s, "application/json", corps, n);
}

static void repondre_fichier(SOCKET s, const char *chemin, const char *type)
{
    FILE *f = fopen(chemin, "rb");
    if (f == NULL) {
        repondre_erreur(s, "Pas encore disponible");
        return;
    }
    fseek(f, 0, SEEK_END);
    long taille = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *contenu = malloc(taille + 1);
    fread(contenu, 1, taille, f);
    fclose(f);
    repondre(s, type, contenu, taille);
    free(contenu);
}

static void analyser_fichier(SOCKET s)
{
    static Analyse a;
    Signal brut, lisse;
    Modele m;
    double seuil, x[NB_CARAC];
    int prediction = -1;

    if (!charger_signal(dernier_fichier, &brut, dernier_fs)) {
        repondre_erreur(s, "Fichier introuvable ou vide");
        return;
    }

    analyser(&brut, &lisse, &seuil, &a);
    extraire_caracteristiques(&a, x);
    if (a.nb_rr > 0 && charger_modele(&m, FICHIER_MODELE)) {
        prediction = predire(&m, x);
        liberer_modele(&m);
    }
    produire_rapport(FICHIER_RAPPORT, &brut, seuil, &a, prediction);

    FILE *f = fopen(FICHIER_ANALYSE, "w");
    ecrire_json_analyse(f, &brut, &lisse, seuil, &a, derniere_source, derniere_anomalie, x, prediction);
    fclose(f);

    liberer_signal(&brut);
    liberer_signal(&lisse);
    repondre_fichier(s, FICHIER_ANALYSE, "application/json");
}

static void action_generer(SOCKET s, const char *q)
{
    Signal brut;
    int anomalie = (int) param(q, "anomalie", 0);
    if (anomalie < 0 || anomalie >= NB_CLASSES) anomalie = NORMAL;
    dernier_fs = param(q, "fs", 250);

    generer_signal(&brut, dernier_fs, param(q, "duree", 10), param(q, "fc", 75),
                   param(q, "bruit", 0.08), anomalie, -1);
    sauvegarder_signal(FICHIER_GENERE, &brut);
    liberer_signal(&brut);

    strcpy(dernier_fichier, FICHIER_GENERE);
    strcpy(derniere_source, "signal genere");
    strcpy(derniere_anomalie, nom_classe(anomalie));
    analyser_fichier(s);
}

static void action_fichier(SOCKET s, const char *q)
{
    char nom[100];
    param_texte(q, "nom", nom, sizeof nom);
    dernier_fs = param(q, "fs", 250);
    sprintf(dernier_fichier, "donnees/%s", nom);
    sprintf(derniere_source, "fichier donnees/%s", nom);
    strcpy(derniere_anomalie, "inconnue");
    analyser_fichier(s);
}

static void action_entrainer(SOCKET s, const char *q)
{
    Exemple *exemples;
    Modele m;
    int confusion[NB_CLASSES][NB_CLASSES];

    int n = generer_exemples(&exemples, (int) param(q, "par_classe", 100));
    int n_apprentissage = (int)(0.8 * n);
    entrainer(&m, exemples, n_apprentissage, (int) param(q, "k", 5));
    double precision = evaluer(&m, exemples + n_apprentissage, n - n_apprentissage, confusion);
    printf("\n[k-NN] %d exemples, k = %d, precision = %.1f %%\n", n, m.k, 100 * precision);

    sauvegarder_modele(&m, FICHIER_MODELE);
    FILE *f = fopen(FICHIER_EVAL, "w");
    ecrire_json_evaluation(f, &m, precision, confusion);
    fclose(f);

    liberer_modele(&m);
    free(exemples);
    repondre_fichier(s, FICHIER_EVAL, "application/json");
}

static void traiter_requete(SOCKET s, char *requete)
{
    char url[1000] = "";
    sscanf(requete, "%*s %999s", url);
    char *q = strchr(url, '?');
    if (q != NULL) *q++ = '\0';
    else q = "";

    if (strcmp(url, "/") == 0)                    repondre_fichier(s, "visualisation/index.html", "text/html; charset=utf-8");
    else if (strcmp(url, "/api/generer") == 0)    action_generer(s, q);
    else if (strcmp(url, "/api/fichier") == 0)    action_fichier(s, q);
    else if (strcmp(url, "/api/entrainer") == 0)  action_entrainer(s, q);
    else if (strcmp(url, "/api/reanalyser") == 0) analyser_fichier(s);
    else if (strcmp(url, "/api/analyse") == 0)    repondre_fichier(s, FICHIER_ANALYSE, "application/json");
    else if (strcmp(url, "/api/evaluation") == 0) repondre_fichier(s, FICHIER_EVAL, "application/json");
    else if (strcmp(url, "/api/rapport") == 0)    repondre_fichier(s, FICHIER_RAPPORT, "text/plain");
    else                                          repondre_erreur(s, "Adresse inconnue");
}

int lancer_serveur(int port)
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET ecoute = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in adresse = {0};
    adresse.sin_family = AF_INET;
    adresse.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    adresse.sin_port = htons(port);
    while (bind(ecoute, (struct sockaddr *) &adresse, sizeof adresse) != 0) {
        port++;
        adresse.sin_port = htons(port);
    }
    listen(ecoute, 10);

    char commande[100];
    sprintf(commande, "start http://127.0.0.1:%d", port);
    printf("Application lancee : http://127.0.0.1:%d\n", port);
    printf("Gardez cette fenetre ouverte (Ctrl+C pour arreter).\n");
    system(commande);

    while (1) {
        SOCKET client = accept(ecoute, NULL, NULL);
        DWORD delai = 1000;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (char *) &delai, sizeof delai);

        char requete[4096];
        int n = recv(client, requete, sizeof requete - 1, 0);
        if (n > 0) {
            requete[n] = '\0';
            traiter_requete(client, requete);
        }
        shutdown(client, SD_SEND);
        closesocket(client);
    }
    return 0;
}
