#ifndef APP_H
#define APP_H

#include <stddef.h>

typedef enum {
    APP_OK = 0,
    APP_BAD_REQUEST = 1,
    APP_NOT_FOUND = 2,
    APP_ALREADY_CANCELLED = 3,
    APP_DB_ERROR = 4,
    APP_OUTPUT_TOO_SMALL = 5
} AppStatus;

AppStatus handle_request(const char *db_path,
                         const char *input_json,
                         char *output_json,
                         size_t output_size);

#endif
