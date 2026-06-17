#include "repository.h"

#include <stdio.h>
#include <string.h>

static int bind_long(sqlite3_stmt *statement, int index, long value) {
    return sqlite3_bind_int64(statement, index, (sqlite3_int64)value);
}

int repository_open(const char *db_path, sqlite3 **db) {
    if (!db_path || !db) {
        return SQLITE_MISUSE;
    }

    return sqlite3_open(db_path, db);
}

int repository_init(sqlite3 *db) {
    const char *schema =
        "CREATE TABLE IF NOT EXISTS reservations ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "customer_name TEXT NOT NULL,"
        "resource_name TEXT NOT NULL,"
        "start_time TEXT NOT NULL,"
        "status TEXT NOT NULL DEFAULT 'confirmed',"
        "cancelled_at TEXT"
        ");";

    char *error_message = NULL;
    int result = sqlite3_exec(db, schema, NULL, NULL, &error_message);
    if (result != SQLITE_OK) {
        sqlite3_free(error_message);
    }
    return result;
}

void repository_close(sqlite3 *db) {
    if (db) {
        sqlite3_close(db);
    }
}

int repository_get_reservation(sqlite3 *db, long reservation_id, ReservationInfo *info) {
    if (!db || !info) {
        return SQLITE_MISUSE;
    }

    const char *query =
        "SELECT id, customer_name, resource_name, start_time, status "
        "FROM reservations WHERE id = ?1";

    sqlite3_stmt *statement = NULL;
    int result = sqlite3_prepare_v2(db, query, -1, &statement, NULL);
    if (result != SQLITE_OK) {
        return result;
    }

    bind_long(statement, 1, reservation_id);
    result = sqlite3_step(statement);

    if (result == SQLITE_ROW) {
        const unsigned char *customer = sqlite3_column_text(statement, 1);
        const unsigned char *resource = sqlite3_column_text(statement, 2);
        const unsigned char *start_time = sqlite3_column_text(statement, 3);
        const unsigned char *status = sqlite3_column_text(statement, 4);

        info->id = (long)sqlite3_column_int64(statement, 0);
        snprintf(info->customer_name, sizeof(info->customer_name), "%s", customer ? (const char *)customer : "");
        snprintf(info->resource_name, sizeof(info->resource_name), "%s", resource ? (const char *)resource : "");
        snprintf(info->start_time, sizeof(info->start_time), "%s", start_time ? (const char *)start_time : "");
        snprintf(info->status, sizeof(info->status), "%s", status ? (const char *)status : "");
        sqlite3_finalize(statement);
        return SQLITE_OK;
    }

    sqlite3_finalize(statement);
    return SQLITE_NOTFOUND;
}

int repository_cancel_reservation(sqlite3 *db, long reservation_id) {
    if (!db) {
        return SQLITE_MISUSE;
    }

    const char *check_query = "SELECT status FROM reservations WHERE id = ?1";
    sqlite3_stmt *statement = NULL;
    int result = sqlite3_prepare_v2(db, check_query, -1, &statement, NULL);
    if (result != SQLITE_OK) {
        return result;
    }

    bind_long(statement, 1, reservation_id);
    result = sqlite3_step(statement);

    if (result != SQLITE_ROW) {
        sqlite3_finalize(statement);
        return SQLITE_NOTFOUND;
    }

    const unsigned char *status = sqlite3_column_text(statement, 0);
    if (status && strcmp((const char *)status, RESERVATION_STATUS_CANCELLED) == 0) {
        sqlite3_finalize(statement);
        return 2;
    }

    sqlite3_finalize(statement);

    const char *update_query =
        "UPDATE reservations "
        "SET status = 'cancelled', cancelled_at = datetime('now') "
        "WHERE id = ?1";

    result = sqlite3_prepare_v2(db, update_query, -1, &statement, NULL);
    if (result != SQLITE_OK) {
        return result;
    }

    bind_long(statement, 1, reservation_id);
    result = sqlite3_step(statement);
    sqlite3_finalize(statement);

    if (result != SQLITE_DONE) {
        return result;
    }

    return sqlite3_changes(db) > 0 ? SQLITE_OK : SQLITE_NOTFOUND;
}
