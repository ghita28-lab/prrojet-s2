#ifndef AI_CLIENT_H
#define AI_CLIENT_H

#include <stddef.h>

int ai_generate_cancellation_note(const char *customer_name,
                                  char *output,
                                  size_t output_size);

#endif
