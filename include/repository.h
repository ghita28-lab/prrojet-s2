#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <stddef.h>
#include <sqlite3.h>

#define RESERVATION_STATUS_ACTIVE "confirmed"
#define RESERVATION_STATUS_CANCELLED "cancelled"

typedef struct {
    long id;
    char customer_name[128];
    char resource_name[128];
    char start_time[32];
    char status[32];
} ReservationInfo;

int repository_open(const char *db_path, sqlite3 **db);
int repository_init(sqlite3 *db);
void repository_close(sqlite3 *db);

int repository_get_reservation(sqlite3 *db, long reservation_id, ReservationInfo *info);
int repository_cancel_reservation(sqlite3 *db, long reservation_id);

#endif
