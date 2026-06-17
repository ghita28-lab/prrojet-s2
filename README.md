# AnnuleReservation

Projet simple de gestion d'annulation de reservation, pense pour une etudiante de 1re annee.

## Idee du projet

L'application permet de supprimer proprement une reservation existante, puis de renvoyer un message de confirmation. Le backend est ecrit en C, avec SQLite en local pour les tests. La partie cloud est prevue avec Supabase en production.

## Membres du groupe

- Nom 1: a completer
- Nom 2: a completer
- Nom 3: a completer

## Architecture

- `src/main.c`: lit le JSON sur `stdin` et lance le traitement.
- `src/app.c`: logique metier d'annulation.
- `src/repository.c`: acces SQLite.
- `src/json_utils.c`: lecture et ecriture JSON.
- `src/ai_client.c`: generation d'un petit message IA, avec mode HTTP optionnel.

## Fonctionnement

### Entree JSON

```json
{ "action": "cancel_reservation", "reservation_id": 1 }
```

### Sortie JSON

```json
{
  "ok": true,
  "reservation": {
    "id": 1,
    "status": "cancelled",
    "customer_name": "Amina",
    "resource_name": "Salle Informatique 2",
    "start_time": "2026-06-20 10:00"
  },
  "ai_message": "..."
}
```

## Compilation

Prerequis: `gcc` ou `clang`. `make` est optionnel.

Si `make` est disponible:

```bash
make
```

Pour lancer les tests:

```bash
make test
```

Si vous travaillez seulement avec PowerShell et `gcc`, utilisez:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude -o annule_reservation src/main.c src/app.c src/json_utils.c src/repository.c src/sqlite3.c src/ai_client.c
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude -o tests/test_app tests/test_app.c src/app.c src/json_utils.c src/repository.c src/sqlite3.c src/ai_client.c
```

Puis lancez le test:

```powershell
.\tests\test_app
```

Exemple d'execution:

```powershell
@'
{"action":"cancel_reservation","reservation_id":1}
'@ | .\annule_reservation
```

## Base de donnees

- Local: SQLite obligatoire pour les tests.
- Production: Supabase recommandee. Le schema est decrit dans `docs/database.md`.

## IA

Le fichier `src/ai_client.c` prepare deja la logique de message externe. Le mode REST reeel peut etre active plus tard avec `ENABLE_AI_HTTP` et `libcurl`.

## CI

Un workflow GitHub Actions lance la compilation et les tests automatiquement.

## Deploiement

- Web: dossier `web/` pour Vercel.
- Mobile: dossier `mobile/` pour Expo.
- Desktop: garde la partie C comme base technique, puis ajoutez un emballage si vous voulez publier sur Itch.io.

## Cibles livrables

- Frontend web: formulaire d'annulation dans `web/`.
- Mobile Expo: interface simple dans `mobile/`.
- Base de production: schema Supabase dans `supabase/schema.sql`.

## Liens a renseigner

- Demo: a ajouter apres deploiement
- LinkedIn: a ajouter

## Invitation GitHub

Depot a creer sous `chafik-boulealam-lab` avec le format `project-groupeX-sujet`.
Inviter: `ch.boulealam@esisa.ac.ma`.
