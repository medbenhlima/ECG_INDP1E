# Projet ECG – Analyse du rythme cardiaque en C

## Lancer

```
.\ecg.exe
```

Le navigateur s'ouvre sur l'application (`http://127.0.0.1:8765`). Gardez le terminal ouvert.

## Organisation : un fichier par partie

| Partie | Fonctionnalités | Fichier |
|--------|-----------------|---------|
| 1 · Le signal | F1 `charger_signal()` / `generer_signal()` · F2 `lisser()` · F3 `calculer_seuil()` | `src/signal.c` |
| 2 · Le rythme | F4 `detecter_pics()` · F5 `calculer_rr()` | `src/rythme.c` |
| 3 · Le diagnostic | F6 `detecter_anomalies()` · F7 `produire_rapport()` | `src/anomalies.c` |
| 3 · Le diagnostic | F8 `extraire_caracteristiques()` · `entrainer()` · `predire()` | `src/knn.c` |
| Interface | serveur web local + écriture des résultats en JSON | `src/serveur.c`, `src/json.c`, `src/main.c` |

Toutes les structures et les fonctions sont déclarées dans `include/ecg.h`.

## Dossiers

- `donnees/` : les signaux (une mesure par ligne), par exemple `ecg_exemple.txt`
- `resultats/` : `rapport.txt`, `modele_knn.txt` et les résultats lus par l'interface
- `visualisation/index.html` : l'interface (Accueil, Partie 1, Partie 2, Partie 3)

## Installation sur un autre PC

Double-cliquer sur `installer.bat` (voir `requirements.txt`).
