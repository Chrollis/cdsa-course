#include "app_util.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "utils.h"

bool app_copy_string(char* out, size_t capacity, const char* text) {
    if (out == NULL || capacity == 0 || text == NULL) return false;
    int written = snprintf(out, capacity, "%s", text);
    return written >= 0 && (size_t)written < capacity;
}

bool app_command_is(const char* text, const char* command) {
    while (isspace((unsigned char)*text)) ++text;
    size_t len = strlen(command);
    if (my_strnicmp(text, command, (int)len) != 0) return false;
    text += len;
    while (isspace((unsigned char)*text)) ++text;
    return *text == '\0';
}

bool app_parse_u64(const char* text, uint64_t* out) {
    while (isspace((unsigned char)*text)) ++text;
    if (*text == '\0' || *text == '-') return false;

    errno = 0;
    char* end = NULL;
    unsigned long long value = strtoull(text, &end, 10);
    if (end == text || errno == ERANGE) return false;
    while (isspace((unsigned char)*end)) ++end;
    if (*end != '\0') return false;

    *out = (uint64_t)value;
    return true;
}

bool app_file_exists(const char* path) {
    FILE* file = fopen(path, "rb");
    if (file == NULL) return false;
    fclose(file);
    return true;
}
