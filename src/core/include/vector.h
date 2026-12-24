#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct Vector {
    uint8_t* data;
    int size;
    int capacity;
    int elem_size;
} Vector;

Vector vector_create(int elem_size);
void vector_destroy(Vector* self);
void vector_reserve(Vector* self, int capacity);
void vector_push_back(Vector* self, const void* val);
void vector_pop_back(Vector* self);
const void* vector_back(const Vector* self);
void* vector_get(Vector* self, int index);
const void* vector_get_const(const Vector* self, int index);
bool vector_empty(const Vector* self);
void vector_clear(Vector* self);
int vector_size(const Vector* self);
