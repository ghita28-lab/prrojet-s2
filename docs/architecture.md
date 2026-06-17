# Architecture technique

## Objectif

Permettre l'annulation d'une reservation avec un backend en C, une base locale SQLite pour les tests, et une base cloud Supabase en production.

## Flux principal

```mermaid
flowchart TD
    A[Client / script JSON] --> B[src/main.c]
    B --> C[src/app.c]
    C --> D[src/repository.c]
    D --> E[(SQLite local)]
    C --> F[src/ai_client.c]
    F --> G[API externe REST]
```

## Modules

- `main.c`: point d'entree.
- `app.c`: regles metier.
- `repository.c`: lecture et mise a jour de la base.
- `json_utils.c`: extraction et generation JSON.
- `ai_client.c`: message automatique via API externe.

## Evolution vers Supabase

Le projet peut garder le meme schema logique, puis remplacer l'adaptateur SQLite par un adaptateur REST vers Supabase Postgres. La structure des donnees reste simple: id, client, ressource, horaire, statut.
