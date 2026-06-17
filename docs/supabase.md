# Integration Supabase

## But

Supabase sert de base de production pour garder la meme logique que SQLite, mais avec une base accessible en ligne.

## Fichiers fournis

- `supabase/schema.sql`: schema SQL a executer dans Supabase.
- `supabase/.env.example`: variables d'environnement a copier en local.

## Etapes de branchement

1. Creer un projet Supabase.
2. Executer le fichier `supabase/schema.sql`.
3. Recuperer `SUPABASE_URL` et `SUPABASE_ANON_KEY`.
4. Remplacer l'acces direct SQLite par un appel REST vers l'API Supabase depuis un adaptateur C dedie, ou par un petit proxy serveur.

## Choix simple pour le projet

Pour une etudiante de 1re annee, le plus raisonnable est de garder SQLite pour les tests, puis de presenter Supabase comme base de production dans la documentation et dans le schema fourni.
