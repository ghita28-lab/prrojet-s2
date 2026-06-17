#include "sqlite3.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CANCELLED_STATUS "cancelled"

typedef struct {
    long id;
    char customer_name[128];
    char resource_name[128];
    char start_time[32];
    char status[32];
    char cancelled_at[32];
} ReservationRow;

struct sqlite3 {
    char *path;
    ReservationRow *rows;
    size_t row_count;
    size_t row_capacity;
    int changes;
    char last_error[128];
};

typedef enum {
    STMT_UNKNOWN = 0,
    STMT_SELECT_FULL,
    STMT_SELECT_STATUS,
    STMT_UPDATE_CANCEL
} StatementKind;

struct sqlite3_stmt {
    struct sqlite3 *db;
    StatementKind kind;
    long bound_id;
    int step_state;
    ReservationRow *current_row;
};

static void set_error(struct sqlite3 *db, const char *message) {
    if (!db) {
        return;
    }
    snprintf(db->last_error, sizeof(db->last_error), "%s", message ? message : "error");
}

static ReservationRow *find_row(struct sqlite3 *db, long id) {
    if (!db) {
        return NULL;
    }

    for (size_t index = 0; index < db->row_count; index++) {
        if (db->rows[index].id == id) {
            return &db->rows[index];
        }
    }

    return NULL;
}

static int ensure_capacity(struct sqlite3 *db) {
    if (db->row_count < db->row_capacity) {
        return SQLITE_OK;
    }

    size_t new_capacity = db->row_capacity == 0 ? 8 : db->row_capacity * 2;
    ReservationRow *resized = realloc(db->rows, new_capacity * sizeof(ReservationRow));
    if (!resized) {
        set_error(db, "out of memory");
        return SQLITE_NOMEM;
    }

    db->rows = resized;
    db->row_capacity = new_capacity;
    return SQLITE_OK;
}

static void trim_newline(char *text) {
    if (!text) {
        return;
    }

    size_t length = strlen(text);
    while (length > 0 && (text[length - 1] == '\n' || text[length - 1] == '\r')) {
        text[--length] = '\0';
    }
}

static int split_fields(char *text, char **fields, int expected) {
    int count = 0;
    char *cursor = text;
    while (cursor && *cursor && count < expected) {
        fields[count++] = cursor;
        char *separator = strchr(cursor, '|');
        if (!separator) {
            cursor = NULL;
            break;
        }
        *separator = '\0';
        cursor = separator + 1;
    }

    return count;
}

static int load_database(struct sqlite3 *db) {
    if (!db || !db->path) {
        return SQLITE_MISUSE;
    }

    FILE *file = fopen(db->path, "r");
    if (!file) {
        return SQLITE_OK;
    }

    char line[512];
    while (fgets(line, sizeof(line), file)) {
        trim_newline(line);
        if (line[0] == '\0') {
            continue;
        }

        char *fields[6] = {0};
        int count = split_fields(line, fields, 6);
        if (count < 5) {
            continue;
        }

        if (ensure_capacity(db) != SQLITE_OK) {
            fclose(file);
            return SQLITE_NOMEM;
        }

        ReservationRow *row = &db->rows[db->row_count++];
        row->id = strtol(fields[0], NULL, 10);
        snprintf(row->customer_name, sizeof(row->customer_name), "%s", fields[1]);
        snprintf(row->resource_name, sizeof(row->resource_name), "%s", fields[2]);
        snprintf(row->start_time, sizeof(row->start_time), "%s", fields[3]);
        snprintf(row->status, sizeof(row->status), "%s", fields[4]);
        if (count >= 6) {
            snprintf(row->cancelled_at, sizeof(row->cancelled_at), "%s", fields[5]);
        } else {
            row->cancelled_at[0] = '\0';
        }
    }

    fclose(file);
    return SQLITE_OK;
}

static int save_database(struct sqlite3 *db) {
    if (!db || !db->path) {
        return SQLITE_MISUSE;
    }

    FILE *file = fopen(db->path, "w");
    if (!file) {
        set_error(db, "cannot open database file");
        return SQLITE_CANTOPEN;
    }

    for (size_t index = 0; index < db->row_count; index++) {
        ReservationRow *row = &db->rows[index];
        fprintf(file,
                "%ld|%s|%s|%s|%s|%s\n",
                row->id,
                row->customer_name,
                row->resource_name,
                row->start_time,
                row->status,
                row->cancelled_at);
    }

    fclose(file);
    return SQLITE_OK;
}

static int parse_insert_values(const char *sql,
                               char *customer,
                               size_t customer_size,
                               char *resource,
                               size_t resource_size,
                               char *start_time,
                               size_t start_time_size,
                               char *status,
                               size_t status_size) {
    const char *values = strstr(sql, "VALUES");
    if (!values) {
        return 0;
    }

    const char *open_paren = strchr(values, '(');
    const char *close_paren = strrchr(values, ')');
    if (!open_paren || !close_paren || close_paren <= open_paren) {
        return 0;
    }

    char buffer[256];
    size_t length = (size_t)(close_paren - open_paren - 1);
    if (length >= sizeof(buffer)) {
        return 0;
    }

    memcpy(buffer, open_paren + 1, length);
    buffer[length] = '\0';

    char *fields[4] = {0};
    int field_count = 0;
    char *cursor = buffer;
    while (cursor && *cursor && field_count < 4) {
        while (*cursor == ' ' || *cursor == '\t') {
            cursor++;
        }
        if (*cursor != '\'') {
            return 0;
        }
        cursor++;
        fields[field_count++] = cursor;
        char *end_quote = strchr(cursor, '\'');
        if (!end_quote) {
            return 0;
        }
        *end_quote = '\0';
        cursor = end_quote + 1;
        while (*cursor && *cursor != ',') {
            cursor++;
        }
        if (*cursor == ',') {
            cursor++;
        }
    }

    if (field_count < 4) {
        return 0;
    }

    snprintf(customer, customer_size, "%s", fields[0]);
    snprintf(resource, resource_size, "%s", fields[1]);
    snprintf(start_time, start_time_size, "%s", fields[2]);
    snprintf(status, status_size, "%s", fields[3]);
    return 1;
}

int sqlite3_open(const char *filename, sqlite3 **ppDb) {
    if (!filename || !ppDb) {
        return SQLITE_MISUSE;
    }

    struct sqlite3 *db = calloc(1, sizeof(*db));
    if (!db) {
        return SQLITE_NOMEM;
    }

    db->path = malloc(strlen(filename) + 1);
    if (!db->path) {
        free(db);
        return SQLITE_NOMEM;
    }

    strcpy(db->path, filename);
    db->last_error[0] = '\0';

    int result = load_database(db);
    if (result != SQLITE_OK) {
        free(db->path);
        free(db->rows);
        free(db);
        return result;
    }

    *ppDb = db;
    return SQLITE_OK;
}

int sqlite3_close(sqlite3 *db) {
    if (!db) {
        return SQLITE_OK;
    }

    save_database(db);
    free(db->path);
    free(db->rows);
    free(db);
    return SQLITE_OK;
}

int sqlite3_prepare_v2(sqlite3 *db, const char *zSql, int nByte, sqlite3_stmt **ppStmt, const char **pzTail) {
    (void)nByte;
    (void)pzTail;

    if (!db || !zSql || !ppStmt) {
        return SQLITE_MISUSE;
    }

    struct sqlite3_stmt *statement = calloc(1, sizeof(*statement));
    if (!statement) {
        return SQLITE_NOMEM;
    }

    statement->db = db;
    statement->bound_id = 0;

    if (strstr(zSql, "SELECT id, customer_name, resource_name, start_time, status") != NULL) {
        statement->kind = STMT_SELECT_FULL;
    } else if (strstr(zSql, "SELECT status FROM reservations") != NULL) {
        statement->kind = STMT_SELECT_STATUS;
    } else if (strstr(zSql, "UPDATE reservations") != NULL) {
        statement->kind = STMT_UPDATE_CANCEL;
    } else {
        free(statement);
        set_error(db, "unsupported SQL statement");
        return SQLITE_ERROR;
    }

    *ppStmt = statement;
    return SQLITE_OK;
}

int sqlite3_step(sqlite3_stmt *pStmt) {
    if (!pStmt) {
        return SQLITE_MISUSE;
    }

    if (pStmt->kind == STMT_SELECT_FULL || pStmt->kind == STMT_SELECT_STATUS) {
        if (pStmt->step_state > 0) {
            return SQLITE_DONE;
        }

        pStmt->current_row = find_row(pStmt->db, pStmt->bound_id);
        pStmt->step_state = 1;
        return pStmt->current_row ? SQLITE_ROW : SQLITE_DONE;
    }

    if (pStmt->kind == STMT_UPDATE_CANCEL) {
        ReservationRow *row = find_row(pStmt->db, pStmt->bound_id);
        if (!row) {
            return SQLITE_DONE;
        }

        if (strcmp(row->status, CANCELLED_STATUS) == 0) {
            return SQLITE_DONE;
        }

        snprintf(row->status, sizeof(row->status), "%s", CANCELLED_STATUS);
        snprintf(row->cancelled_at, sizeof(row->cancelled_at), "now");
        pStmt->db->changes = 1;
        return SQLITE_DONE;
    }

    return SQLITE_ERROR;
}

int sqlite3_finalize(sqlite3_stmt *pStmt) {
    free(pStmt);
    return SQLITE_OK;
}

int sqlite3_bind_int64(sqlite3_stmt *pStmt, int idx, sqlite3_int64 value) {
    if (!pStmt || idx != 1) {
        return SQLITE_MISUSE;
    }

    pStmt->bound_id = (long)value;
    return SQLITE_OK;
}

sqlite3_int64 sqlite3_column_int64(sqlite3_stmt *pStmt, int iCol) {
    if (!pStmt || !pStmt->current_row || iCol != 0) {
        return 0;
    }

    return (sqlite3_int64)pStmt->current_row->id;
}

const unsigned char *sqlite3_column_text(sqlite3_stmt *pStmt, int iCol) {
    if (!pStmt || !pStmt->current_row) {
        return (const unsigned char *)"";
    }

    switch (iCol) {
        case 1: return (const unsigned char *)pStmt->current_row->customer_name;
        case 2: return (const unsigned char *)pStmt->current_row->resource_name;
        case 3: return (const unsigned char *)pStmt->current_row->start_time;
        case 4: return (const unsigned char *)pStmt->current_row->status;
        default: return (const unsigned char *)"";
    }
}

int sqlite3_exec(sqlite3 *db, const char *sql, sqlite3_callback callback, void *arg, char **errmsg) {
    (void)callback;
    (void)arg;

    if (!db || !sql) {
        return SQLITE_MISUSE;
    }

    if (strstr(sql, "CREATE TABLE IF NOT EXISTS reservations") != NULL) {
        return SQLITE_OK;
    }

    if (strstr(sql, "INSERT INTO reservations") != NULL) {
        char customer[128] = {0};
        char resource[128] = {0};
        char start_time[32] = {0};
        char status[32] = {0};

        if (!parse_insert_values(sql,
                                 customer,
                                 sizeof(customer),
                                 resource,
                                 sizeof(resource),
                                 start_time,
                                 sizeof(start_time),
                                 status,
                                 sizeof(status))) {
            if (errmsg) {
                *errmsg = NULL;
            }
            set_error(db, "unsupported INSERT statement");
            return SQLITE_ERROR;
        }

        if (ensure_capacity(db) != SQLITE_OK) {
            if (errmsg) {
                *errmsg = NULL;
            }
            return SQLITE_NOMEM;
        }

        ReservationRow *row = &db->rows[db->row_count++];
        row->id = (long)(db->row_count);
        snprintf(row->customer_name, sizeof(row->customer_name), "%s", customer);
        snprintf(row->resource_name, sizeof(row->resource_name), "%s", resource);
        snprintf(row->start_time, sizeof(row->start_time), "%s", start_time);
        snprintf(row->status, sizeof(row->status), "%s", status);
        row->cancelled_at[0] = '\0';

        db->changes = 1;
        return SQLITE_OK;
    }

    if (errmsg) {
        *errmsg = NULL;
    }
    set_error(db, "unsupported SQL statement");
    return SQLITE_ERROR;
}

int sqlite3_changes(sqlite3 *db) {
    return db ? db->changes : 0;
}

const char *sqlite3_errmsg(sqlite3 *db) {
    if (!db || db->last_error[0] == '\0') {
        return "OK";
    }

    return db->last_error;
}

const char *sqlite3_errstr(int rc) {
    switch (rc) {
        case SQLITE_OK: return "OK";
        case SQLITE_NOMEM: return "out of memory";
        case SQLITE_CANTOPEN: return "cannot open database";
        case SQLITE_MISUSE: return "misuse";
        case SQLITE_ERROR: return "SQL error";
        default: return "sqlite error";
    }
}

void sqlite3_free(void *ptr) {
    free(ptr);
}
