#include "json_utils.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *find_value_start(const char *json, const char *key) {
    char needle[128];
    if (snprintf(needle, sizeof(needle), "\"%s\"", key) < 0) {
        return NULL;
    }

    const char *position = strstr(json, needle);
    if (!position) {
        return NULL;
    }

    position += strlen(needle);
    while (*position && *position != ':') {
        position++;
    }
    if (*position != ':') {
        return NULL;
    }

    position++;
    while (*position && isspace((unsigned char)*position)) {
        position++;
    }
    return position;
}

static void escape_json_string(char *output, size_t output_size, const char *input) {
    size_t written = 0;
    if (!output || output_size == 0) {
        return;
    }

    for (const char *cursor = input ? input : ""; *cursor; cursor++) {
        const char *replacement = NULL;
        char single[2] = {0};

        switch (*cursor) {
            case '"': replacement = "\\\""; break;
            case '\\': replacement = "\\\\"; break;
            case '\n': replacement = "\\n"; break;
            case '\r': replacement = "\\r"; break;
            case '\t': replacement = "\\t"; break;
            default:
                single[0] = *cursor;
                replacement = single;
                break;
        }

        size_t piece_length = strlen(replacement);
        if (written + piece_length >= output_size) {
            break;
        }

        memcpy(output + written, replacement, piece_length);
        written += piece_length;
    }

    output[written < output_size ? written : output_size - 1] = '\0';
}

int json_get_string(const char *json, const char *key, char *output, size_t output_size) {
    if (!json || !key || !output || output_size == 0) {
        return 0;
    }

    const char *value = find_value_start(json, key);
    if (!value || *value != '"') {
        return 0;
    }

    value++;
    size_t written = 0;
    while (*value && *value != '"') {
        char current = *value;
        if (current == '\\' && value[1] != '\0') {
            value++;
            switch (*value) {
                case '"': current = '"'; break;
                case '\\': current = '\\'; break;
                case 'n': current = '\n'; break;
                case 'r': current = '\r'; break;
                case 't': current = '\t'; break;
                default: current = *value; break;
            }
        }

        if (written + 1 >= output_size) {
            return 0;
        }
        output[written++] = current;
        value++;
    }

    if (*value != '"') {
        return 0;
    }

    output[written] = '\0';
    return 1;
}

int json_get_long(const char *json, const char *key, long *value) {
    if (!json || !key || !value) {
        return 0;
    }

    const char *number = find_value_start(json, key);
    if (!number) {
        return 0;
    }

    char *end = NULL;
    long parsed = strtol(number, &end, 10);
    if (end == number) {
        return 0;
    }

    *value = parsed;
    return 1;
}

int json_write_error(char *output, size_t output_size, const char *code, const char *message) {
    if (!output || output_size == 0) {
        return 0;
    }

    char escaped_code[64];
    char escaped_message[256];
    escape_json_string(escaped_code, sizeof(escaped_code), code);
    escape_json_string(escaped_message, sizeof(escaped_message), message);

    int written = snprintf(output,
                           output_size,
                           "{\"ok\":false,\"error\":{\"code\":\"%s\",\"message\":\"%s\"}}",
                           escaped_code,
                           escaped_message);
    return written >= 0 && (size_t)written < output_size;
}

int json_write_cancel_success(char *output,
                              size_t output_size,
                              long reservation_id,
                              const char *customer_name,
                              const char *resource_name,
                              const char *start_time,
                              const char *ai_message) {
    if (!output || output_size == 0) {
        return 0;
    }

    char escaped_customer[128];
    char escaped_resource[128];
    char escaped_start[64];
    char escaped_ai[256];

    escape_json_string(escaped_customer, sizeof(escaped_customer), customer_name);
    escape_json_string(escaped_resource, sizeof(escaped_resource), resource_name);
    escape_json_string(escaped_start, sizeof(escaped_start), start_time);
    escape_json_string(escaped_ai, sizeof(escaped_ai), ai_message);

    int written = snprintf(output,
                           output_size,
                           "{\"ok\":true,\"reservation\":{\"id\":%ld,\"status\":\"cancelled\",\"customer_name\":\"%s\",\"resource_name\":\"%s\",\"start_time\":\"%s\"},\"ai_message\":\"%s\"}",
                           reservation_id,
                           escaped_customer,
                           escaped_resource,
                           escaped_start,
                           escaped_ai);
    return written >= 0 && (size_t)written < output_size;
}
