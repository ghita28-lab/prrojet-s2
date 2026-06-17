#include "app.h"

#include "ai_client.h"
#include "json_utils.h"
#include "repository.h"

#include <sqlite3.h>
#include <stdio.h>
#include <string.h>

static AppStatus map_sqlite_result(int result) {
    switch (result) {
        case SQLITE_OK: return APP_OK;
        case SQLITE_NOTFOUND: return APP_NOT_FOUND;
        case 2: return APP_ALREADY_CANCELLED;
        default: return APP_DB_ERROR;
    }
}

AppStatus handle_request(const char *db_path,
                         const char *input_json,
                         char *output_json,
                         size_t output_size) {
    if (!input_json || !output_json || output_size == 0) {
        return APP_BAD_REQUEST;
    }

    char action[64];
    long reservation_id = 0;

    if (!json_get_string(input_json, "action", action, sizeof(action))) {
        json_write_error(output_json, output_size, "BAD_REQUEST", "Missing action field");
        return APP_BAD_REQUEST;
    }

    if (!json_get_long(input_json, "reservation_id", &reservation_id)) {
        json_write_error(output_json, output_size, "BAD_REQUEST", "Missing reservation_id field");
        return APP_BAD_REQUEST;
    }

    if (strcmp(action, "cancel_reservation") != 0) {
        json_write_error(output_json, output_size, "BAD_REQUEST", "Unsupported action");
        return APP_BAD_REQUEST;
    }

    sqlite3 *db = NULL;
    int result = repository_open(db_path ? db_path : "reservations.db", &db);
    if (result != SQLITE_OK) {
        json_write_error(output_json, output_size, "DB_ERROR", sqlite3_errstr(result));
        return APP_DB_ERROR;
    }

    result = repository_init(db);
    if (result != SQLITE_OK) {
        json_write_error(output_json, output_size, "DB_ERROR", sqlite3_errmsg(db));
        repository_close(db);
        return APP_DB_ERROR;
    }

    ReservationInfo reservation = {0};
    result = repository_get_reservation(db, reservation_id, &reservation);
    if (result != SQLITE_OK) {
        json_write_error(output_json, output_size, "NOT_FOUND", "Reservation not found");
        repository_close(db);
        return APP_NOT_FOUND;
    }

    if (strcmp(reservation.status, RESERVATION_STATUS_CANCELLED) == 0) {
        json_write_error(output_json, output_size, "ALREADY_CANCELLED", "Reservation already cancelled");
        repository_close(db);
        return APP_ALREADY_CANCELLED;
    }

    result = repository_cancel_reservation(db, reservation_id);
    if (result != SQLITE_OK) {
        AppStatus mapped = map_sqlite_result(result);
        json_write_error(output_json, output_size, "DB_ERROR", sqlite3_errmsg(db));
        repository_close(db);
        return mapped;
    }

    char ai_message[256];
    ai_generate_cancellation_note(reservation.customer_name, ai_message, sizeof(ai_message));

    if (!json_write_cancel_success(output_json,
                                   output_size,
                                   reservation.id,
                                   reservation.customer_name,
                                   reservation.resource_name,
                                   reservation.start_time,
                                   ai_message)) {
        repository_close(db);
        return APP_OUTPUT_TOO_SMALL;
    }

    repository_close(db);
    return APP_OK;
}
