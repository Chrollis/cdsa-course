#include "app_map.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include "app_util.h"
#include "map_file.h"
#include "map_path.h"

static const char* app_map_file_status_text(MapFileStatus status) {
    switch (status) {
        case MAP_FILE_OK:
            return "ok";
        case MAP_FILE_ERR_OPEN:
            return "cannot open file";
        case MAP_FILE_ERR_READ:
            return "cannot read file";
        case MAP_FILE_ERR_HEADER:
            return "invalid CDSA-MAP header";
        case MAP_FILE_ERR_SYNTAX:
            return "syntax error";
        case MAP_FILE_ERR_BAD_NUMBER:
            return "invalid number";
        case MAP_FILE_ERR_BAD_STRING:
            return "invalid quoted string";
        case MAP_FILE_ERR_BAD_KEYWORD:
            return "unknown record keyword";
        case MAP_FILE_ERR_DUPLICATE_ID:
            return "duplicate id";
        case MAP_FILE_ERR_NAME_TOO_LONG:
            return "name is too long";
        case MAP_FILE_ERR_UNKNOWN_PLACE:
            return "road refers to an unknown place";
        default:
            return "map file error";
    }
}

static void app_map_clear_result(AppMap* map) {
    vector_clear(&map->last_path);
    app_log_clear(&map->log);
}

static bool app_map_total_distance(const Map* world, const Vector* path, double* out) {
    double total = 0.0;
    for (int i = 0; i + 1 < vector_size(path); ++i) {
        const int from = *(const int*)vector_get_const(path, i);
        const int to = *(const int*)vector_get_const(path, i + 1);
        const Place* place = map_get_place_const(world, from);
        bool found = false;
        for (int r = 0; r < place->roads.size; ++r) {
            const Road* road = vector_get_const(&place->roads, r);
            if (road->to_index == to) {
                total += road->distance;
                found = true;
                break;
            }
        }
        if (!found) return false;
    }
    *out = total;
    return true;
}

static void app_format_distance(double meters, char* out, size_t capacity) {
    if (meters >= 1000.0) {
        snprintf(out, capacity, "%.3f km", meters / 1000.0);
    } else {
        snprintf(out, capacity, "%.3f m", meters);
    }
}

static void app_map_add_id_sequence(
    AppMap* page, const Map* world, int line_width) {
    app_log_add(&page->log, APP_TONE_INFO, "ID sequence:");

    char line[APP_LINE_CAPACITY] = {0};
    size_t length = 0;
    int count = vector_size(&page->last_path);
    for (int i = 0; i < count; ++i) {
        const int index = *(const int*)vector_get_const(&page->last_path, i);
        const Place* place = map_get_place_const(world, index);
        char item[32];
        snprintf(item, sizeof item, "%" PRIu64, place->id);

        size_t item_len = strlen(item);
        size_t sep_len = length > 0 ? 4 : 0;
        if (length > 0 && length + sep_len + item_len >= (size_t)line_width) {
            app_log_add(&page->log, APP_TONE_TEXT, "%s", line);
            line[0] = '\0';
            length = 0;
            sep_len = 0;
        }
        if (sep_len > 0 && length + sep_len + item_len < sizeof line) {
            memcpy(line + length, " -> ", 4);
            length += 4;
        }
        if (length + item_len < sizeof line) {
            memcpy(line + length, item, item_len);
            length += item_len;
            line[length] = '\0';
        }
    }
    if (length > 0) app_log_add(&page->log, APP_TONE_TEXT, "%s", line);
}

static void app_map_finish_path(AppMap* map, TermSize size) {
    app_log_clear(&map->log);

    const int count = vector_size(&map->last_path);
    app_log_add(
        &map->log, APP_TONE_SUCCESS, "Path length: %d place%s", count, count == 1 ? "" : "s");

    double total = 0.0;
    if (!app_map_total_distance(&map->map, &map->last_path, &total)) {
        app_log_add(&map->log, APP_TONE_ERROR, "path contains a missing directed road");
        return;
    }
    char distance[64];
    app_format_distance(total, distance, sizeof distance);
    app_log_add(&map->log, APP_TONE_INFO, "Total distance: %s", distance);

    int line_width = size.cols - 8;
    if (line_width < 24) line_width = 24;
    if (line_width > APP_LINE_CAPACITY - 1) line_width = APP_LINE_CAPACITY - 1;
    app_map_add_id_sequence(map, &map->map, line_width);
}

static void app_map_run_query(AppMap* map, int to_index, TermSize size) {
    Vector found = vector_create(sizeof(int));
    if (!map_path_find(&map->map, map->from_index, to_index, &found)) {
        vector_destroy(&found);
        app_log_clear(&map->log);
        app_log_add(&map->log, APP_TONE_WARNING, "No path found.");
        map->stage = MAP_STAGE_MENU;
        return;
    }

    vector_destroy(&map->last_path);
    map->last_path = found;
    map->stage = MAP_STAGE_MENU;
    app_map_finish_path(map, size);
}

static void app_draw_map_summary(const AppMap* map, TermSize size) {
    TermStyle accent = app_style(TERM_ATTR_BOLD, 255, 196, 87);
    TermStyle muted = app_style(TERM_ATTR_DIM, 150, 160, 170);

    char summary[96];
    snprintf(
        summary, sizeof summary, "Map: %d cities, %d places",
        vector_size(&map->map.cities), vector_size(&map->map.places));
    app_draw_text(size, 3, 4, summary, accent);
    app_draw_text(size, 4, 4, map->map_path, muted);
}

void app_map_init(AppMap* map) {
    map->map = map_create();
    map->last_path = vector_create(sizeof(int));
}

void app_map_destroy(AppMap* map) {
    vector_destroy(&map->last_path);
    map_destroy(&map->map);
}

void app_map_enter(AppMap* map) {
    map->stage = map->loaded ? MAP_STAGE_MENU : MAP_STAGE_PATH;
}

void app_map_draw(const AppMap* map, TermSize size, TermInput* input) {
    TermStyle accent = app_style(TERM_ATTR_BOLD, 255, 196, 87);
    TermStyle text = app_style(0, 232, 232, 232);

    app_draw_frame_begin("Map");

    if (map->stage == MAP_STAGE_PATH) {
        app_draw_text(size, 3, 4, "Load map", accent);
        app_draw_log(size, &map->log, 5);
        app_draw_prompt(size, "Map file path (CDSA-MAP 1)", APP_TONE_INFO, input);
    } else {
        app_draw_map_summary(map, size);
        if (map->stage == MAP_STAGE_MENU) {
            app_draw_text(size, 6, 4, "1  Find path", text);
            app_draw_text(size, 7, 4, "2  Load another map", text);
            app_draw_log(size, &map->log, 10);
            app_draw_prompt(size, NULL, APP_TONE_TEXT, input);
        } else if (map->stage == MAP_STAGE_FROM) {
            app_draw_log(size, &map->log, 6);
            app_draw_prompt(size, "From place ID", APP_TONE_INFO, input);
        } else {
            const Place* from = map_get_place_const(&map->map, map->from_index);
            char label[APP_LINE_CAPACITY];
            snprintf(
                label, sizeof label, "From: %" PRIu64 "  %s", map->from_id, from->name);
            app_draw_text(size, 6, 4, label, text);
            app_draw_log(size, &map->log, 8);
            app_draw_prompt(size, "To place ID", APP_TONE_INFO, input);
        }
    }
    term_draw_end();
}

void app_map_submit(AppMap* page, TermSize size, TermInput* input) {
    const char* text = input->text;

    switch (page->stage) {
        case MAP_STAGE_PATH:
            if (text[0] == '\0') {
                term_input_clear(input);
                break;
            }

            {
                Map loaded = {0};
                MapFileError error = {0};
                MapFileStatus status = map_read_from_file(text, &loaded, &error);
                app_log_clear(&page->log);
                if (status != MAP_FILE_OK) {
                    if (error.line > 0) {
                        app_log_add(
                            &page->log, APP_TONE_ERROR, "line %d: %s", error.line,
                            app_map_file_status_text(status));
                    } else {
                        app_log_add(
                            &page->log, APP_TONE_ERROR, "%s",
                            app_map_file_status_text(status));
                    }
                } else {
                    map_destroy(&page->map);
                    page->map = loaded;
                    page->loaded = true;
                    app_copy_string(page->map_path, sizeof page->map_path, text);
                    vector_clear(&page->last_path);
                    app_log_add(
                        &page->log, APP_TONE_SUCCESS, "Loaded %d cities, %d places",
                        vector_size(&page->map.cities), vector_size(&page->map.places));
                    page->stage = MAP_STAGE_MENU;
                }
                term_input_clear(input);
            }
            break;
        case MAP_STAGE_MENU:
            if (app_command_is(text, "1")) {
                page->stage = MAP_STAGE_FROM;
                term_input_clear(input);
            } else if (app_command_is(text, "2")) {
                page->stage = MAP_STAGE_PATH;
                app_map_clear_result(page);
                term_input_clear(input);
            } else {
                if (text[0] != '\0') {
                    app_log_clear(&page->log);
                    app_log_add(&page->log, APP_TONE_ERROR, "Unknown option: %s", text);
                }
                term_input_clear(input);
            }
            break;
        case MAP_STAGE_FROM:
            if (text[0] == '\0') {
                page->stage = MAP_STAGE_MENU;
                term_input_clear(input);
                break;
            }
            {
                uint64_t id = 0;
                app_log_clear(&page->log);
                if (!app_parse_u64(text, &id)) {
                    app_log_add(&page->log, APP_TONE_ERROR, "Invalid place id.");
                } else {
                    int index = map_find_place_index(&page->map, id);
                    if (index < 0) {
                        app_log_add(
                            &page->log, APP_TONE_ERROR, "Place %" PRIu64 " does not exist.", id);
                    } else {
                        page->from_index = index;
                        page->from_id = id;
                        page->stage = MAP_STAGE_TO;
                    }
                }
                term_input_clear(input);
            }
            break;
        case MAP_STAGE_TO:
            if (text[0] == '\0') {
                page->stage = MAP_STAGE_FROM;
                app_log_clear(&page->log);
                term_input_clear(input);
                break;
            }
            {
                uint64_t id = 0;
                app_log_clear(&page->log);
                if (!app_parse_u64(text, &id)) {
                    app_log_add(&page->log, APP_TONE_ERROR, "Invalid place id.");
                    term_input_clear(input);
                } else {
                    int index = map_find_place_index(&page->map, id);
                    term_input_clear(input);
                    if (index < 0) {
                        app_log_add(
                            &page->log, APP_TONE_ERROR, "Place %" PRIu64 " does not exist.", id);
                    } else {
                        app_map_run_query(page, index, size);
                    }
                }
            }
            break;
        default:
            term_input_clear(input);
            break;
    }
}

bool app_map_cancel(AppMap* map) {
    bool leave = false;
    if (map->stage == MAP_STAGE_MENU) {
        leave = true;
    } else if (map->stage == MAP_STAGE_PATH) {
        if (map->loaded) {
            map->stage = MAP_STAGE_MENU;
        } else {
            leave = true;
        }
    } else {
        map->stage = MAP_STAGE_MENU;
    }
    app_log_clear(&map->log);
    return leave;
}
