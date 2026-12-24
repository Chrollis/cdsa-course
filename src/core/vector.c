#include "vector.h"
#include <assert.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

Vector vector_create(int elem_size) {
    assert(elem_size > 0);
    Vector vector = {0};
    vector.elem_size = elem_size;
    return vector;
}

void vector_destroy(Vector* self) {
    assert(self != NULL);
    free(self->data);
    *self = (Vector){0};
}

static int vector_max_size(const Vector* self) {
    assert(self != NULL && self->elem_size > 0);
    return INT_MAX / self->elem_size;
}

static int vector_new_size(const Vector* self, int required) {
    assert(self != NULL && required >= 0 && required <= vector_max_size(self));
    if (required <= self->capacity) return self->capacity;
    if (self->size / 2 <= vector_max_size(self) - required) return self->size / 2 + required;
    return required;
}

void vector_reserve(Vector* self, int capacity) {
    assert(self != NULL && capacity >= 0);
    if (capacity <= self->capacity) return;
    assert(capacity <= vector_max_size(self));

    uint8_t* n_data = (uint8_t*)realloc(self->data, capacity * self->elem_size);
    assert(n_data != NULL);
    self->data = n_data;
    self->capacity = capacity;
}

void vector_push_back(Vector* self, const void* val) {
    assert(self != NULL && val != NULL);
    assert(self->size < vector_max_size(self));
    if (self->size != 0) {
        uint8_t* end = self->data + self->elem_size * self->size;
        assert((uintptr_t)self->data > (uintptr_t)val || (uintptr_t)val >= (uintptr_t)end);
    }

    if (self->size == self->capacity) {
        int n_capacity = vector_new_size(self, self->size + 1);
        vector_reserve(self, n_capacity);
    }
    memcpy(self->data + self->elem_size * self->size, val, self->elem_size);
    self->size += 1;
}

void vector_pop_back(Vector* self) {
    assert(self != NULL && self->size >= 1);
    self->size -= 1;
}

const void* vector_back(const Vector* self) {
    assert(self != NULL && self->size >= 1);
    return self->data + self->elem_size * (self->size - 1);
}

void* vector_get(Vector* self, int index) {
    assert(self != NULL && index >= 0 && index < self->size);
    return self->data + self->elem_size * index;
}

const void* vector_get_const(const Vector* self, int index) {
    assert(self != NULL && index >= 0 && index < self->size);
    return self->data + self->elem_size * index;
}

bool vector_empty(const Vector* self) {
    assert(self != NULL);
    return self->size == 0;
}

void vector_clear(Vector* self) {
    assert(self != NULL);
    self->size = 0;
}

int vector_size(const Vector* self) {
    assert(self != NULL);
    return self->size;
}
