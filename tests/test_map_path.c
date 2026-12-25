#include "map_path.h"
#include <stdio.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static int check_path(
    const Map* map, int from_index, int to_index, const int* expected, int count) {
    Vector path = vector_create(sizeof(int));
    CHECK(map_path_find(map, from_index, to_index, &path));
    CHECK(vector_size(&path) == count);
    for (int i = 0; i < count; ++i) {
        CHECK(*(const int*)vector_get_const(&path, i) == expected[i]);
    }
    vector_destroy(&path);
    return 0;
}

static int check_no_path(const Map* map, int from_index, int to_index) {
    Vector path = vector_create(sizeof(int));
    CHECK(!map_path_find(map, from_index, to_index, &path));
    CHECK(vector_size(&path) == 0);
    vector_destroy(&path);
    return 0;
}

int main(void) {
    Map map = map_create();
    const int city0 = map_add_city(&map, 1, "C0");
    const int city1 = map_add_city(&map, 2, "C1");

    const int p0 = map_add_place(&map, city0, 100, "P0", 0.0, 0.0);
    const int p1 = map_add_place(&map, city0, 101, "P1", 3.0, 1.0);
    const int p2 = map_add_place(&map, city1, 200, "P2", 0.0, 2.0);
    const int p3 = map_add_place(&map, city1, 201, "P3", 0.0, 4.0);
    const int p4 = map_add_place(&map, city1, 202, "P4", 10.0, 10.0);

    map_add_road(&map, p0, p2);
    map_add_road(&map, p2, p3);
    map_add_road(&map, p0, p1);
    map_add_road(&map, p1, p3);

    {
        const int expected[] = {p0, p2, p3};
        CHECK(check_path(&map, p0, p3, expected, 3) == 0);
    }

    {
        const int expected[] = {p0};
        CHECK(check_path(&map, p0, p0, expected, 1) == 0);
    }

    {
        CHECK(check_no_path(&map, p3, p0) == 0);
        CHECK(check_no_path(&map, p0, p4) == 0);
        CHECK(check_no_path(&map, p0, 99) == 0);
    }

    map_destroy(&map);
    return 0;
}
