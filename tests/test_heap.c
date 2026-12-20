#include "heap.h"
#include <stdio.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static bool int_higher(const void* lhs, const void* rhs) {
    return *(const int*)lhs < *(const int*)rhs;
}

typedef struct Item {
    int key;
    int tag;
} Item;

static bool item_higher(const void* lhs, const void* rhs) {
    const Item* a = (const Item*)lhs;
    const Item* b = (const Item*)rhs;
    return a->key < b->key;
}

static void insertion_sort(int* values, int count) {
    for (int i = 1; i < count; ++i) {
        int value = values[i];
        int j = i - 1;
        while (j >= 0 && values[j] > value) {
            values[j + 1] = values[j];
            --j;
        }
        values[j + 1] = value;
    }
}

int main(void) {
    {
        Heap heap = heap_create((int)sizeof(int), int_higher);
        CHECK(heap_empty(&heap));

        int value = 42;
        heap_push(&heap, &value);
        CHECK(!heap_empty(&heap) && heap.size == 1);
        CHECK(*(const int*)heap_peek(&heap) == 42);

        int out = 0;
        heap_pop(&heap, &out);
        CHECK(out == 42);
        CHECK(heap_empty(&heap) && heap.size == 0);
        heap_destroy(&heap);
    }

    {
        Heap heap = heap_create((int)sizeof(int), int_higher);
        heap_reserve(&heap, 10);
        CHECK(heap.capacity >= 10 && heap.size == 0);

        int values[] = {5, 1, 4, 1, 3, 8, 2};
        int expected[] = {5, 1, 4, 1, 3, 8, 2};
        const int count = (int)(sizeof(values) / sizeof(values[0]));
        insertion_sort(expected, count);

        for (int i = 0; i < count; ++i) {
            heap_push(&heap, &values[i]);
        }
        for (int i = 0; i < count; ++i) {
            CHECK(heap.size == count - i);
            CHECK(*(const int*)heap_peek(&heap) == expected[i]);
            int out = 0;
            heap_pop(&heap, &out);
            CHECK(out == expected[i]);
        }
        CHECK(heap_empty(&heap));

        int value = 7;
        heap_push(&heap, &value);
        heap_clear(&heap);
        CHECK(heap_empty(&heap) && heap.capacity >= 10);
        heap_push(&heap, &value);
        CHECK(*(const int*)heap_peek(&heap) == 7);
        heap_destroy(&heap);
    }

    {
        Heap heap = heap_create((int)sizeof(int), int_higher);
        int values[128];
        int expected[128];
        const int count = (int)(sizeof(values) / sizeof(values[0]));

        for (int i = 0; i < count; ++i) {
            values[i] = (i * 37) % 101;
            expected[i] = values[i];
            heap_push(&heap, &values[i]);
        }
        insertion_sort(expected, count);

        for (int i = 0; i < count; ++i) {
            int out = 0;
            heap_pop(&heap, &out);
            CHECK(out == expected[i]);
        }
        CHECK(heap_empty(&heap));
        heap_destroy(&heap);
    }

    {
        Heap heap = heap_create((int)sizeof(Item), item_higher);
        const Item items[] = {
            {3, 0},
            {1, 1},
            {2, 2},
            {1, 3},
        };
        const int count = (int)(sizeof(items) / sizeof(items[0]));
        for (int i = 0; i < count; ++i) {
            heap_push(&heap, &items[i]);
        }

        bool seen[4] = {false, false, false, false};
        int previous_key = 0;
        for (int i = 0; i < count; ++i) {
            Item out = {0, 0};
            heap_pop(&heap, &out);
            CHECK((i == 0 || out.key >= previous_key) && out.key >= 1 && out.key <= 3);
            CHECK(out.tag >= 0 && out.tag < count && !seen[out.tag]);
            seen[out.tag] = true;
            previous_key = out.key;
        }
        for (int i = 0; i < count; ++i) CHECK(seen[i]);
        heap_destroy(&heap);
    }

    return 0;
}
