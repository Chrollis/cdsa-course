#include "heap.h"
#include <assert.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

Heap heap_create(int elem_size, HeapCompare compare) {
    assert(elem_size > 0 && compare != NULL);
    Heap heap = {0};
    heap.elem_size = elem_size;
    heap.compare = compare;
    return heap;
}

void heap_destroy(Heap* self) {
    assert(self != NULL);
    free(self->data);
    *self = (Heap){0};
}

static int heap_max_size(const Heap* self) {
    assert(self != NULL && self->elem_size > 0);
    return INT_MAX / self->elem_size;
}

static int heap_new_size(const Heap* self, int required) {
    assert(self != NULL && required >= 0 && required <= heap_max_size(self));
    if (required <= self->capacity) return self->capacity;
    if (self->size / 2 <= heap_max_size(self) - required) return self->size / 2 + required;
    return required;
}

void heap_reserve(Heap* self, int n) {
    assert(self != NULL && n >= 0);
    if (n <= self->capacity) return;
    assert(n <= heap_max_size(self));

    uint8_t* n_data = (uint8_t*)realloc(self->data, n * self->elem_size);
    assert(n_data != NULL);
    self->data = n_data;
    self->capacity = n;
}

static void* heap_at(Heap* self, int index) {
    assert(self != NULL && index >= 0 && index < self->size);
    return self->data + index * self->elem_size;
}

static void heap_swap(Heap* self, uint8_t* a, uint8_t* b) {
    assert(self != NULL);
    assert(a != NULL && b != NULL);
    if (a == b) return;
    // Swap byte-by-byte so the heap does not depend on the element type.
    uint8_t tmp;
    for (int i = 0; i < self->elem_size; ++i) {
        tmp = a[i];
        a[i] = b[i];
        b[i] = tmp;
    }
}

static void heap_sift_up(Heap* self, int index) {
    assert(self != NULL && index >= 0 && index < self->size);
    while (index > 0) {
        int parent = (index - 1) / 2;
        uint8_t *pi = heap_at(self, index), *pp = heap_at(self, parent);
        if (self->compare(pi, pp)) {
            heap_swap(self, pi, pp);
            index = parent;
        } else
            break;
    }
}

static void heap_sift_down(Heap* self, int index) {
    assert(self != NULL && index >= 0 && index < self->size);
    while (true) {
        int child = 2 * index + 1;
        if (child >= self->size) return;
        uint8_t *pi = heap_at(self, index), *pc = heap_at(self, child);
        if (child + 1 < self->size) {
            uint8_t* pa = heap_at(self, child + 1);
            // Pick the higher-priority child before comparing with the parent.
            if (self->compare(pa, pc)) {
                pc = pa;
                child += 1;
            }
        }
        if (self->compare(pc, pi)) {
            heap_swap(self, pc, pi);
            index = child;
        } else
            break;
    }
}

void heap_push(Heap* self, const void* val) {
    assert(self != NULL && val != NULL);
    assert(self->size < heap_max_size(self));
    if (self->size != 0) {
        // val may not alias heap storage: reserve below may reallocate it.
        uint8_t* end = self->data + self->elem_size * self->size;
        assert((uintptr_t)self->data > (uintptr_t)val || (uintptr_t)val >= (uintptr_t)end);
    }

    if (self->size == self->capacity) {
        int n_capacity = heap_new_size(self, self->size + 1);
        heap_reserve(self, n_capacity);
    }
    memcpy(self->data + self->elem_size * self->size, val, self->elem_size);

    self->size += 1;
    heap_sift_up(self, self->size - 1);
}

void heap_pop(Heap* self, void* out) {
    assert(self != NULL && out != NULL && self->size >= 1);
    uint8_t* end = self->data + self->elem_size * self->size;
    assert((uintptr_t)self->data > (uintptr_t)out || (uintptr_t)out >= (uintptr_t)end);
    memcpy(out, self->data, self->elem_size);

    heap_swap(self, self->data, self->data + self->elem_size * (self->size - 1));
    self->size -= 1;
    if (self->size > 1) {
        heap_sift_down(self, 0);
    }
}

const void* heap_peek(const Heap* self) {
    assert(self != NULL && self->size >= 1);
    return self->data;
}

bool heap_empty(const Heap* self) {
    assert(self != NULL);
    return self->size == 0;
}

void heap_clear(Heap* self) {
    assert(self != NULL);
    self->size = 0;
}
