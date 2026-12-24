#pragma once
#include "map_obj.h"

typedef enum MapFileStatus {
    MAP_FILE_OK = 0,
    MAP_FILE_ERR_OPEN,
    MAP_FILE_ERR_READ,
    MAP_FILE_ERR_HEADER,
    MAP_FILE_ERR_SYNTAX,
    MAP_FILE_ERR_BAD_NUMBER,
    MAP_FILE_ERR_BAD_STRING,
    MAP_FILE_ERR_BAD_KEYWORD,
    MAP_FILE_ERR_DUPLICATE_ID,
    MAP_FILE_ERR_NAME_TOO_LONG,
    MAP_FILE_ERR_UNKNOWN_PLACE,
} MapFileStatus;

typedef struct MapFileError {
    MapFileStatus status;
    int line;
} MapFileError;

MapFileStatus map_parse_text(const char* text, int size, Map* out, MapFileError* error);

MapFileStatus map_read_from_file(const char* path, Map* out, MapFileError* error);