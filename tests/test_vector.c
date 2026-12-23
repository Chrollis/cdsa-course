#include "vector.h"
#include <stdio.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

int main(void) {
    Vector vector = vector_create(sizeof(int));
    CHECK(vector_empty(&vector));
    CHECK(vector_size(&vector) == 0);
    CHECK(vector.data == NULL);

    vector_reserve(&vector, 3);
    CHECK(vector.capacity >= 3);
    CHECK(vector_size(&vector) == 0);

    const int values[] = {10, 20, 30, 40};
    for (int i = 0; i < 4; ++i) {
        vector_push_back(&vector, &values[i]);
    }
    CHECK(vector_size(&vector) == 4);
    CHECK(vector.capacity >= 4);
    CHECK(*(const int*)vector_back(&vector) == 40);

    vector_pop_back(&vector);
    CHECK(vector_size(&vector) == 3);
    CHECK(*(const int*)vector_back(&vector) == 30);

    vector_clear(&vector);
    CHECK(vector_empty(&vector));
    CHECK(vector.capacity >= 4);

    int value = 7;
    vector_push_back(&vector, &value);
    CHECK(vector_size(&vector) == 1);
    CHECK(*(const int*)vector_back(&vector) == 7);

    vector_destroy(&vector);
    CHECK(vector.data == NULL && vector.size == 0 && vector.capacity == 0);
    return 0;
}
