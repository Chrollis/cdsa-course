#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "app_ui.h"
#include "map_obj.h"
#include "vector.h"

typedef enum MapStage {
    MAP_STAGE_PATH,
    MAP_STAGE_MENU,
    MAP_STAGE_FROM,
    MAP_STAGE_TO,
} MapStage;

typedef struct AppMap {
    MapStage stage;
    bool loaded;
    Map map;
    char map_path[APP_PATH_CAPACITY];
    int from_index;
    uint64_t from_id;
    Vector last_path;
    AppLog log;
} AppMap;

void app_map_init(AppMap* map);
void app_map_destroy(AppMap* map);
void app_map_enter(AppMap* map);
void app_map_draw(const AppMap* map, TermSize size, TermInput* input);
void app_map_submit(AppMap* map, TermSize size, TermInput* input);
bool app_map_cancel(AppMap* map);
