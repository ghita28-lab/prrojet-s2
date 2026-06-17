#include "app.h"

#include <stdio.h>
#include <stdlib.h>

static char *read_stdin_payload(void) {
    size_t capacity = 1024;
    size_t length = 0;
    char *buffer = malloc(capacity);
    if (!buffer) {
        return NULL;
    }

    int character = 0;
    while ((character = fgetc(stdin)) != EOF) {
        if (length + 1 >= capacity) {
            capacity *= 2;
            char *resized = realloc(buffer, capacity);
            if (!resized) {
                free(buffer);
                return NULL;
            }
            buffer = resized;
        }
        buffer[length++] = (char)character;
    }

    if (length == 0) {
        free(buffer);
        return NULL;
    }

    buffer[length] = '\0';
    return buffer;
}

int main(void) {
    const char *db_path = getenv("RESERVATION_DB_PATH");
    char *input_json = read_stdin_payload();
    if (!input_json) {
        fprintf(stderr, "Expected JSON input on stdin.\n");
        return 1;
    }

    char output_json[1024];
    AppStatus status = handle_request(db_path, input_json, output_json, sizeof(output_json));
    printf("%s\n", output_json);

    free(input_json);
    return status == APP_OK ? 0 : 1;
}
