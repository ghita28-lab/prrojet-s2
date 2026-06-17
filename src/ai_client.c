#include "ai_client.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef ENABLE_AI_HTTP
#include <curl/curl.h>

typedef struct {
    char *data;
    size_t size;
} Buffer;

static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t total_size = size * nmemb;
    Buffer *buffer = (Buffer *)userp;

    char *new_data = realloc(buffer->data, buffer->size + total_size + 1);
    if (!new_data) {
        return 0;
    }

    buffer->data = new_data;
    memcpy(buffer->data + buffer->size, contents, total_size);
    buffer->size += total_size;
    buffer->data[buffer->size] = '\0';
    return total_size;
}

static int extract_response_text(const char *json, char *output, size_t output_size) {
    const char *content = strstr(json, "\"content\"");
    if (!content) {
        return 0;
    }

    content = strchr(content, ':');
    if (!content) {
        return 0;
    }
    content++;

    while (*content == ' ' || *content == '\t' || *content == '\n' || *content == '\r') {
        content++;
    }

    if (*content != '"') {
        return 0;
    }

    content++;
    size_t index = 0;
    while (*content && *content != '"' && index + 1 < output_size) {
        if (*content == '\\' && content[1] != '\0') {
            content++;
        }
        output[index++] = *content++;
    }
    output[index] = '\0';
    return index > 0;
}

#endif

int ai_generate_cancellation_note(const char *customer_name, char *output, size_t output_size) {
    if (!output || output_size == 0) {
        return 0;
    }

    const char *name = customer_name ? customer_name : "client";

#ifdef ENABLE_AI_HTTP
    const char *endpoint = getenv("AI_API_URL");
    const char *api_key = getenv("AI_API_KEY");
    if (endpoint && api_key) {
        CURL *curl = curl_easy_init();
        if (curl) {
            char request_body[512];
            snprintf(request_body,
                     sizeof(request_body),
                     "{\"model\":\"gpt-4.1-mini\",\"messages\":[{\"role\":\"system\",\"content\":\"Write a short polite cancellation note.\"},{\"role\":\"user\",\"content\":\"Create a cancellation note for %s.\"}]}",
                     name);

            Buffer response = {0};
            struct curl_slist *headers = NULL;
            headers = curl_slist_append(headers, "Content-Type: application/json");

            char authorization_header[256];
            snprintf(authorization_header, sizeof(authorization_header), "Authorization: Bearer %s", api_key);
            headers = curl_slist_append(headers, authorization_header);

            curl_easy_setopt(curl, CURLOPT_URL, endpoint);
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, request_body);
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

            if (curl_easy_perform(curl) == CURLE_OK && response.data) {
                int parsed = extract_response_text(response.data, output, output_size);
                curl_slist_free_all(headers);
                curl_easy_cleanup(curl);
                free(response.data);
                if (parsed) {
                    return 1;
                }
            } else {
                curl_slist_free_all(headers);
                curl_easy_cleanup(curl);
                free(response.data);
            }
        }
    }
#endif

    snprintf(output,
             output_size,
             "Reservation cancelled for %s. Confirmation message generated locally.",
             name);
    return 1;
}
