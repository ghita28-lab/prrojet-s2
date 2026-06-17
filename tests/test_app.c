#include "app.h"
#include "repository.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void seed_demo_reservation(sqlite3 *db) {
    const char *sql =
        "INSERT INTO reservations (customer_name, resource_name, start_time, status) "
        "VALUES ('Amina', 'Salle Informatique 2', '2026-06-20 10:00', 'confirmed');";
    char *error_message = NULL;
    int result = sqlite3_exec(db, sql, NULL, NULL, &error_message);
    assert(result == SQLITE_OK);
    sqlite3_free(error_message);
}

static void test_cancel_success(void) {
    const char *db_path = "test_reservations.db";
    remove(db_path);

    sqlite3 *db = NULL;
    assert(repository_open(db_path, &db) == SQLITE_OK);
    assert(repository_init(db) == SQLITE_OK);
    seed_demo_reservation(db);
    repository_close(db);

    char output[1024];
    AppStatus status = handle_request(db_path,
                                      "{\"action\":\"cancel_reservation\",\"reservation_id\":1}",
                                      output,
                                      sizeof(output));

    assert(status == APP_OK);
    assert(strstr(output, "\"ok\":true") != NULL);
    assert(strstr(output, "\"status\":\"cancelled\"") != NULL);
    assert(strstr(output, "Amina") != NULL);

    remove(db_path);
}

static void test_cancel_twice(void) {
    const char *db_path = "test_reservations.db";
    remove(db_path);

    sqlite3 *db = NULL;
    assert(repository_open(db_path, &db) == SQLITE_OK);
    assert(repository_init(db) == SQLITE_OK);
    seed_demo_reservation(db);
    repository_close(db);

    char output[1024];
    assert(handle_request(db_path,
                         "{\"action\":\"cancel_reservation\",\"reservation_id\":1}",
                         output,
                         sizeof(output)) == APP_OK);

    AppStatus second_status = handle_request(db_path,
                                             "{\"action\":\"cancel_reservation\",\"reservation_id\":1}",
                                             output,
                                             sizeof(output));

    assert(second_status == APP_ALREADY_CANCELLED);
    assert(strstr(output, "ALREADY_CANCELLED") != NULL);

    remove(db_path);
}

static void test_invalid_action(void) {
    char output[1024];
    AppStatus status = handle_request("test_reservations.db",
                                      "{\"action\":\"unknown\",\"reservation_id\":1}",
                                      output,
                                      sizeof(output));

    assert(status == APP_BAD_REQUEST);
    assert(strstr(output, "BAD_REQUEST") != NULL);
}

int main(void) {
    test_cancel_success();
    test_cancel_twice();
    test_invalid_action();
    puts("All tests passed.");
    return 0;
}
