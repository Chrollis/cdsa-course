#pragma once

#include <stdint.h>
#include "utils.h"
#include "vector.h"

typedef struct Road {
    int to_index;
    double distance;
} Road;

typedef struct Place {
    uint64_t id;
    char name[64];
    double lat, lon;
    Point utm;
    Vector roads;
} Place;

typedef struct City {
    uint64_t id;
    char name[64];
    Vector place_indices;
} City;

typedef struct Map {
    Vector cities;
    Vector places;
} Map;

Map map_create(void);
void map_destroy(Map* self);

int map_add_city(Map* self, uint64_t id, const char* name);
int map_add_place(Map* self, int city_index, uint64_t id, const char* name, double lat, double lon);
double map_add_road(Map* self, int from_index, int to_index);
double map_add_biroad(Map* self, int a_index, int b_index);

int map_find_city_index(const Map* self, uint64_t id);
int map_find_place_index(const Map* self, uint64_t id);
const City* map_get_city_const(const Map* self, int index);
const Place* map_get_place_const(const Map* self, int index);