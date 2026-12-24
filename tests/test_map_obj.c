#include "map_obj.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

int main(void) {
    Map map = map_create();
    CHECK(vector_size(&map.cities) == 0);
    CHECK(vector_size(&map.places) == 0);

    const int shanghai = map_add_city(&map, 1, "Shanghai");
    CHECK(shanghai == 0);
    CHECK(map_find_city_index(&map, 1) == shanghai);
    CHECK(map_find_city_index(&map, 999) == -1);
    CHECK(map_add_city(&map, 1, "Duplicate") == -1);

    const int suzhou = map_add_city(&map, 2, "Suzhou");
    CHECK(suzhou == 1);
    CHECK(map_add_city(&map, 3, "0123456789012345678901234567890123456789012345678901234567890123") == -1);

    const int p0 = map_add_place(&map, shanghai, 4294967297ULL, "People Square", 31.2304, 121.4737);
    const int p1 = map_add_place(&map, shanghai, 4294967298ULL, "Bund", 31.2400, 121.4900);
    const int p2 = map_add_place(&map, suzhou, 8589934593ULL, "Guanqian Street", 31.2990, 120.5853);
    CHECK(p0 == 0 && p1 == 1 && p2 == 2);
    CHECK(map_find_place_index(&map, 4294967297ULL) == p0);
    CHECK(map_find_place_index(&map, 8589934593ULL) == p2);
    CHECK(map_find_place_index(&map, 123) == -1);
    CHECK(map_add_place(&map, shanghai, 4294967297ULL, "Duplicate", 0.0, 0.0) == -1);

    const City* shanghai_city = (const City*)vector_get_const(&map.cities, shanghai);
    CHECK(vector_size(&shanghai_city->place_indices) == 2);
    CHECK(*(const int*)vector_get_const(&shanghai_city->place_indices, 0) == p0);
    CHECK(*(const int*)vector_get_const(&shanghai_city->place_indices, 1) == p1);

    const Place* from = (const Place*)vector_get_const(&map.places, p0);
    const Place* to = (const Place*)vector_get_const(&map.places, p1);
    const Point fp = wgs84_to_utm(from->lon, from->lat);
    const Point tp = wgs84_to_utm(to->lon, to->lat);
    const double expected = sqrt((fp.x - tp.x) * (fp.x - tp.x) + (fp.y - tp.y) * (fp.y - tp.y));
    CHECK(fabs(map_add_road(&map, p0, p1) - expected) <= 1e-9);
    CHECK(vector_size(&from->roads) == 1);
    const Road* road = (const Road*)vector_get_const(&from->roads, 0);
    CHECK(road->to_index == p1);
    CHECK(fabs(road->distance - expected) <= 1e-9);

    CHECK(fabs(map_add_road(&map, p0, p1) - expected) <= 1e-9);
    CHECK(vector_size(&from->roads) == 1);

    CHECK(fabs(map_add_biroad(&map, p0, p1) - expected) <= 1e-9);
    CHECK(vector_size(&from->roads) == 1);
    CHECK(vector_size(&to->roads) == 1);
    const Road* reverse = (const Road*)vector_get_const(&to->roads, 0);
    CHECK(reverse->to_index == p0);

    CHECK(map_add_road(&map, p0, p2) > 0.0);
    CHECK(vector_size(&from->roads) == 2);

    map_destroy(&map);
    CHECK(map.cities.data == NULL && map.cities.size == 0);
    CHECK(map.places.data == NULL && map.places.size == 0);

    return 0;
}
