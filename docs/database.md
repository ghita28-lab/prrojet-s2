# Base de donnees

## SQLite local

Table principale:

```sql
CREATE TABLE reservations (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    customer_name TEXT NOT NULL,
    resource_name TEXT NOT NULL,
    start_time TEXT NOT NULL,
    status TEXT NOT NULL DEFAULT 'confirmed',
    cancelled_at TEXT
);
```

## Supabase production

En production, la meme table peut etre creee dans Supabase Postgres. L'application gardera la meme logique fonctionnelle: lire une reservation, verifier son statut, puis la passer en `cancelled`.

Variables conseillees:

- `SUPABASE_URL`
- `SUPABASE_ANON_KEY`
- `RESERVATION_DB_PATH` pour le mode local
