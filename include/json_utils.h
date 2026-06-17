#ifndef JSON_UTILS_H
#define JSON_UTILS_H

#include <stddef.h>

int json_get_string(const char *json, const char *key, char *output, size_t output_size);
int json_get_long(const char *json, const char *key, long *value);

int json_write_error(char *output, size_t output_size, const char *code, const char *message);
int json_write_cancel_success(char *output,
                              size_t output_size,
                              long reservation_id,
                              const char *customer_name,
                              const char *resource_name,
                              const char *start_time,
                              const char *ai_message);

#endif
