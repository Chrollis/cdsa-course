#include "map_obj.h"
#include <assert.h>
#include <math.h>
#include <string.h>

static bool map_copy_name(char out[64], const char* name) {
    assert(out != NULL && name != NULL);
    const size_t len = strlen(name);
    if (len >= 64) return false;
    memcpy(out, name, len + 1);
    return true;
}

Map map_create(void) {
    Map map = {0};
    map.cities = vector_create(sizeof(City));
    map.places = vector_create(sizeof(Place));
    return map;
}

void map_destroy(Map* self) {
    assert(self != NULL);

    for (int i = 0; i < self->places.size; ++i) {
        Place* place = (Place*)vector_get(&self->places, i);
        vector_destroy(&place->roads);
    }
    vector_destroy(&self->places);

    for (int i = 0; i < self->cities.size; ++i) {
        City* city = (City*)vector_get(&self->cities, i);
        vector_destroy(&city->place_indices);
    }
    vector_destroy(&self->cities);

    *self = (Map){0};
}

int map_find_city_index(const Map* self, uint64_t id) {
    assert(self != NULL);
    for (int i = 0; i < self->cities.size; ++i) {
        const City* city = (const City*)vector_get_const(&self->cities, i);
        if (city->id == id) return i;
    }
    return -1;
}

int map_find_place_index(const Map* self, uint64_t id) {
    assert(self != NULL);
    for (int i = 0; i < self->places.size; ++i) {
        const Place* place = (const Place*)vector_get_const(&self->places, i);
        if (place->id == id) return i;
    }
    return -1;
}

int map_add_city(Map* self, uint64_t id, const char* name) {
    assert(self != NULL && name != NULL);
    if (map_find_city_index(self, id) >= 0) return -1;

    City city = {0};
    if (!map_copy_name(city.name, name)) return -1;
    city.id = id;
    city.place_indices = vector_create(sizeof(int));

    const int index = self->cities.size;
    vector_push_back(&self->cities, &city);
    return index;
}

int map_add_place(Map* self, int city_index, uint64_t id, const char* name, double lat, double lon) {
    assert(self != NULL && name != NULL);
    assert(city_index >= 0 && city_index < self->cities.size);
    if (map_find_place_index(self, id) >= 0) return -1;

    Place place = {0};
    if (!map_copy_name(place.name, name)) return -1;
    place.id = id;
    place.lat = lat;
    place.lon = lon;
    place.utm = wgs84_to_utm(lon, lat);
    place.roads = vector_create(sizeof(Road));

    const int place_index = self->places.size;
    vector_push_back(&self->places, &place);

    City* city = (City*)vector_get(&self->cities, city_index);
    vector_push_back(&city->place_indices, &place_index);
    return place_index;
}

double map_add_road(Map* self, int from_index, int to_index) {
    assert(self != NULL);
    assert(from_index >= 0 && from_index < self->places.size);
    assert(to_index >= 0 && to_index < self->places.size);

    Place* from = (Place*)vector_get(&self->places, from_index);
    const Place* to = (const Place*)vector_get_const(&self->places, to_index);
    const double dx = from->utm.x - to->utm.x;
    const double dy = from->utm.y - to->utm.y;
    const double distance = sqrt(dx * dx + dy * dy);

    for (int i = 0; i < from->roads.size; ++i) {
        Road* road = (Road*)vector_get(&from->roads, i);
        if (road->to_index == to_index) {
            road->distance = distance;
            return distance;
        }
    }

    Road road = {
        .to_index = to_index,
        .distance = distance,
    };
    vector_push_back(&from->roads, &road);
    return distance;
}

double map_add_biroad(Map* self, int a_index, int b_index) {
    map_add_road(self, a_index, b_index);
    return map_add_road(self, b_index, a_index);
}

const City* map_get_city_const(const Map* self, int index) {
    assert(self != NULL && index >= 0 && index < self->cities.size);
    return (const City*)vector_get_const(&self->cities, index);
}

const Place* map_get_place_const(const Map* self, int index) {
    assert(self != NULL && index >= 0 && index < self->places.size);
    return (const Place*)vector_get_const(&self->places, index);
}