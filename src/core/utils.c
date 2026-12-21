#include "utils.h"
#include <assert.h>
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

void byte_to_hex(uint8_t data, char out[3]) {
    snprintf(out, 3, "%02X", data);
}

bool my_strnicmp(const char* str1, const char* str, int n) {
    uint8_t a, b;
    for (int i = 0; i < n; ++i) {
        a = tolower((uint8_t)str1[i]);
        b = tolower((uint8_t)str[i]);
        if (a != b) return false;
        if (a == 0 || b == 0) break;
    }
    return true;
}

static int bit_buffer_max_size(void) {
    return (INT_MAX / 8) * 8;
}

BitBuffer bit_buffer_create(void) {
    return (BitBuffer){0};
}

void bit_buffer_destroy(BitBuffer* self) {
    assert(self != NULL);
    free(self->data);
    *self = (BitBuffer){0};
}

void bit_buffer_reserve(BitBuffer* self, int capacity) {
    assert(self != NULL && capacity >= 0 && capacity <= bit_buffer_max_size());
    if (capacity <= self->capacity) return;

    int required_bytes = capacity / 8 + (capacity % 8 != 0);
    int new_bytes = self->capacity / 8;
    if (new_bytes == 0) new_bytes = 8;
    while (new_bytes < required_bytes) {
        if (new_bytes > (INT_MAX / 8) / 2) {
            new_bytes = required_bytes;
            break;
        }
        new_bytes *= 2;
    }

    uint8_t* n_data = (uint8_t*)realloc(self->data, (size_t)new_bytes);
    assert(n_data != NULL);
    self->data = n_data;
    self->capacity = new_bytes * 8;
}

void bit_buffer_push_bit(BitBuffer* self, bool bit) {
    assert(self != NULL && self->size >= 0 && self->size < bit_buffer_max_size());
    bit_buffer_reserve(self, self->size + 1);

    int byte = self->size / 8;
    int offset = self->size % 8;
    if (offset == 0) self->data[byte] = 0;
    if (bit) self->data[byte] |= (uint8_t)(1u << offset);
    self->size += 1;
}

void bit_buffer_push_bits(BitBuffer* self, const uint8_t* bits, int size) {
    assert(self != NULL && size >= 0 && (size == 0 || bits != NULL));
    if (size == 0) return;
    assert(self->size >= 0 && size <= bit_buffer_max_size() - self->size);

    if (self->capacity != 0) {
        uintptr_t begin = (uintptr_t)self->data;
        uintptr_t end = begin + (uintptr_t)(self->capacity / 8);
        uintptr_t src = (uintptr_t)bits;
        assert(src < begin || src >= end);
    }

    bit_buffer_reserve(self, self->size + size);
    for (int i = 0; i < size; ++i) {
        bool bit = (bits[i / 8] & (uint8_t)(1u << (i % 8))) != 0;
        bit_buffer_push_bit(self, bit);
    }
}

int bit_buffer_byte_size(const BitBuffer* self) {
    assert(self != NULL && self->size >= 0);
    return self->size / 8 + (self->size % 8 != 0);
}

BitReader bit_reader_create(const uint8_t* data, int size) {
    assert(size >= 0 && (size == 0 || data != NULL));
    return (BitReader){data, size, 0};
}

bool bit_reader_empty(const BitReader* self) {
    assert(self != NULL && self->size >= 0 && self->pos >= 0 && self->pos <= self->size);
    return self->pos == self->size;
}

bool bit_reader_read_bit(BitReader* self) {
    assert(self != NULL && self->data != NULL && self->size >= 0);
    assert(self->pos >= 0 && self->pos < self->size);

    int byte = self->pos / 8;
    int offset = self->pos % 8;
    bool bit = (self->data[byte] & (uint8_t)(1u << offset)) != 0;
    self->pos += 1;
    return bit;
}
