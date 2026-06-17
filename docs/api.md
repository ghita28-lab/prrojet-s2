# API interne

## Requete

```json
{ "action": "cancel_reservation", "reservation_id": 1 }
```

## Reponses possibles

### Succes

```json
{ "ok": true, "reservation": { "id": 1, "status": "cancelled" }, "ai_message": "..." }
```

### Reservation introuvable

```json
{ "ok": false, "error": { "code": "NOT_FOUND", "message": "Reservation not found" } }
```

### Reservation deja annulee

```json
{ "ok": false, "error": { "code": "ALREADY_CANCELLED", "message": "Reservation already cancelled" } }
```
