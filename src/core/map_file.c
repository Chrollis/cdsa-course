#include "map_file.h"
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct PendingRoad {
    uint64_t from_id;
    uint64_t to_id;
    int line;
} PendingRoad;

static MapFileStatus map_file_fail(MapFileError* error, MapFileStatus status, int line) {
    assert(error != NULL);
    *error = (MapFileError){
        .status = status,
        .line = line,
    };
    return status;
}

static void map_skip_space(const char** p, int* line) {
    for (;;) {
        while (isspace((uint8_t)**p)) {
            if (**p == '\n') *line += 1;
            *p += 1;
        }
        if (**p != '#') break;
        while (**p != '\0' && **p != '\n') *p += 1;
    }
}

static void map_skip_hspace(const char** p) {
    while (**p == ' ' || **p == '\t') *p += 1;
}

static bool map_parse_u64(const char** p, uint64_t* out) {
    if (**p == '-') return false;

    char* endptr = NULL;
    errno = 0;
    *out = strtoull(*p, &endptr, 10);
    if (endptr == *p || errno == ERANGE) return false;
    if (*endptr != '\0' && !isspace((uint8_t)*endptr)) return false;

    *p = endptr;
    return true;
}

static bool map_parse_double(const char** p, double* out) {
    char* endptr = NULL;
    errno = 0;
    *out = strtod(*p, &endptr);
    if (endptr == *p || errno == ERANGE) return false;
    if (*endptr != '\0' && !isspace((uint8_t)*endptr)) return false;
    if (!isfinite(*out)) return false;

    *p = endptr;
    return true;
}

static int map_parse_quoted(const char** p, char out[64]) {
    if (**p != '"') return -1;

    const char* pos = *p + 1;
    int i = 0;
    bool escaped = false;

    while (*pos != '\0') {
        char c = *pos;

        if (escaped) {
            if (i >= 63) return 1;
            switch (c) {
                case '\\':
                    out[i++] = '\\';
                    break;
                case '"':
                    out[i++] = '"';
                    break;
                case 'n':
                    out[i++] = '\n';
                    break;
                case 't':
                    out[i++] = '\t';
                    break;
                default:
                    out[i++] = c;
                    break;
            }
            escaped = false;
        } else if (c == '\\') {
            escaped = true;
        } else if (c == '"') {
            out[i] = '\0';
            *p = pos + 1;
            return 0;
        } else {
            if (c == '\n' || c == '\r') return -1;
            if (i >= 63) return 1;
            out[i++] = c;
        }

        ++pos;
    }

    return -1;
}

static bool map_parse_keyword(const char** p, char out[16]) {
    const char* pos = *p;
    int i = 0;

    while (*pos != '\0') {
        char c = *pos;
        if (i >= 15) return false;
        if (c >= 'A' && c <= 'Z') {
            out[i++] = c - 'A' + 'a';
        } else if (c >= 'a' && c <= 'z') {
            out[i++] = c;
        } else if (c == '-' || c == '_') {
            out[i++] = c;
        } else if (isspace((uint8_t)c)) {
            if (i == 0) return false;
            out[i] = '\0';
            *p = pos;
            return true;
        } else {
            return false;
        }
        ++pos;
    }

    if (i == 0) return false;
    out[i] = '\0';
    *p = pos;
    return true;
}

static MapFileStatus map_read_keyword(
    const char** p, int* line, char out[16], MapFileError* error) {
    map_skip_space(p, line);
    if (!map_parse_keyword(p, out)) {
        return map_file_fail(error, MAP_FILE_ERR_BAD_KEYWORD, *line);
    }
    return MAP_FILE_OK;
}

static MapFileStatus map_read_u64(
    const char** p, int* line, uint64_t* out, MapFileError* error) {
    map_skip_hspace(p);
    if (**p == '\0' || **p == '\n' || **p == '\r' || !map_parse_u64(p, out)) {
        return map_file_fail(error, MAP_FILE_ERR_BAD_NUMBER, *line);
    }
    return MAP_FILE_OK;
}

static MapFileStatus map_read_double(
    const char** p, int* line, double* out, MapFileError* error) {
    map_skip_hspace(p);
    if (**p == '\0' || **p == '\n' || **p == '\r' || !map_parse_double(p, out)) {
        return map_file_fail(error, MAP_FILE_ERR_BAD_NUMBER, *line);
    }
    return MAP_FILE_OK;
}

static MapFileStatus map_read_quoted(
    const char** p, int* line, char out[64], MapFileError* error) {
    map_skip_hspace(p);
    const int result = map_parse_quoted(p, out);
    if (result < 0) return map_file_fail(error, MAP_FILE_ERR_BAD_STRING, *line);
    if (result > 0) return map_file_fail(error, MAP_FILE_ERR_NAME_TOO_LONG, *line);
    return MAP_FILE_OK;
}

static MapFileStatus map_finish_line(
    const char** p, int* line, MapFileError* error) {
    map_skip_hspace(p);
    if (**p == '#') {
        while (**p != '\0' && **p != '\n') *p += 1;
    }
    if (**p == '\0') return MAP_FILE_OK;
    if (**p == '\r') *p += 1;
    if (**p != '\n') return map_file_fail(error, MAP_FILE_ERR_SYNTAX, *line);
    *p += 1;
    *line += 1;
    return MAP_FILE_OK;
}

static MapFileStatus map_parse_body(
    const char* text, Map* map, Vector* pending_roads, MapFileError* error) {
    const char* p = text;
    int line = 1;
    char keyword[16];
    char name[64];
    uint64_t value;

    MapFileStatus status = map_read_keyword(&p, &line, keyword, error);
    if (status != MAP_FILE_OK) return status;
    if (my_strnicmp(keyword, "cdsa-map", 8) != 0) {
        return map_file_fail(error, MAP_FILE_ERR_HEADER, line);
    }

    status = map_read_u64(&p, &line, &value, error);
    if (status != MAP_FILE_OK) return status;
    if (value != 1) return map_file_fail(error, MAP_FILE_ERR_HEADER, line);
    status = map_finish_line(&p, &line, error);
    if (status != MAP_FILE_OK) return status;

    int current_city = -1;
    for (;;) {
        map_skip_space(&p, &line);
        if (*p == '\0') break;
        const int record_line = line;

        status = map_read_keyword(&p, &line, keyword, error);
        if (status != MAP_FILE_OK) return status;

        if (my_strnicmp(keyword, "city", 4) == 0) {
            status = map_read_u64(&p, &line, &value, error);
            if (status != MAP_FILE_OK) return status;
            status = map_read_quoted(&p, &line, name, error);
            if (status != MAP_FILE_OK) return status;

            current_city = map_add_city(map, value, name);
            if (current_city < 0) {
                return map_file_fail(error, MAP_FILE_ERR_DUPLICATE_ID, record_line);
            }
            status = map_finish_line(&p, &line, error);
            if (status != MAP_FILE_OK) return status;
        } else if (my_strnicmp(keyword, "place", 5) == 0) {
            if (current_city < 0) return map_file_fail(error, MAP_FILE_ERR_SYNTAX, record_line);

            uint64_t id;
            double lat;
            double lon;
            status = map_read_u64(&p, &line, &id, error);
            if (status != MAP_FILE_OK) return status;
            status = map_read_double(&p, &line, &lat, error);
            if (status != MAP_FILE_OK) return status;
            status = map_read_double(&p, &line, &lon, error);
            if (status != MAP_FILE_OK) return status;
            status = map_read_quoted(&p, &line, name, error);
            if (status != MAP_FILE_OK) return status;

            if (map_add_place(map, current_city, id, name, lat, lon) < 0) {
                return map_file_fail(error, MAP_FILE_ERR_DUPLICATE_ID, record_line);
            }
            status = map_finish_line(&p, &line, error);
            if (status != MAP_FILE_OK) return status;
        } else if (my_strnicmp(keyword, "road", 4) == 0) {
            PendingRoad road = {
                .line = record_line,
            };
            status = map_read_u64(&p, &line, &road.from_id, error);
            if (status != MAP_FILE_OK) return status;
            status = map_read_u64(&p, &line, &road.to_id, error);
            if (status != MAP_FILE_OK) return status;

            vector_push_back(pending_roads, &road);
            status = map_finish_line(&p, &line, error);
            if (status != MAP_FILE_OK) return status;
        } else {
            return map_file_fail(error, MAP_FILE_ERR_BAD_KEYWORD, record_line);
        }
    }

    for (int i = 0; i < pending_roads->size; ++i) {
        const PendingRoad* road = (const PendingRoad*)vector_get_const(pending_roads, i);
        const int from_index = map_find_place_index(map, road->from_id);
        const int to_index = map_find_place_index(map, road->to_id);
        if (from_index < 0 || to_index < 0) {
            return map_file_fail(error, MAP_FILE_ERR_UNKNOWN_PLACE, road->line);
        }
        map_add_road(map, from_index, to_index);
    }

    return MAP_FILE_OK;
}

MapFileStatus map_parse_text(const char* text, int size, Map* out, MapFileError* error) {
    assert(text != NULL && size >= 0 && out != NULL && error != NULL);
    *error = (MapFileError){.status = MAP_FILE_OK, .line = 1};

    char* buffer = malloc((size_t)size + 1);
    assert(buffer != NULL);
    memcpy(buffer, text, (size_t)size);
    buffer[size] = '\0';

    Map map = map_create();
    Vector pending_roads = vector_create(sizeof(PendingRoad));
    MapFileStatus status = map_parse_body(buffer, &map, &pending_roads, error);

    vector_destroy(&pending_roads);
    free(buffer);
    if (status != MAP_FILE_OK) {
        map_destroy(&map);
        *out = (Map){0};
        return status;
    }

    *out = map;
    return MAP_FILE_OK;
}

MapFileStatus map_read_from_file(const char* path, Map* out, MapFileError* error) {
    assert(path != NULL && out != NULL && error != NULL);

    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        return map_file_fail(error, MAP_FILE_ERR_OPEN, 0);
    }

    size_t capacity = 4096;
    size_t length = 0;
    char* buffer = malloc(capacity);
    assert(buffer != NULL);

    for (;;) {
        if (length == capacity) {
            if (capacity > (size_t)INT_MAX / 2) {
                free(buffer);
                fclose(file);
                return map_file_fail(error, MAP_FILE_ERR_READ, 0);
            }
            capacity *= 2;
            char* grown = realloc(buffer, capacity);
            assert(grown != NULL);
            buffer = grown;
        }

        const size_t read = fread(buffer + length, 1, capacity - length, file);
        length += read;
        if (read == 0) {
            if (ferror(file)) {
                free(buffer);
                fclose(file);
                return map_file_fail(error, MAP_FILE_ERR_READ, 0);
            }
            break;
        }
    }

    if (fclose(file) != 0) {
        free(buffer);
        return map_file_fail(error, MAP_FILE_ERR_READ, 0);
    }

    MapFileStatus status = map_parse_text(buffer, (int)length, out, error);
    free(buffer);
    return status;
}
