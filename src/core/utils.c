#include "utils.h"
#include <assert.h>
#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

void byte_to_hex(uint8_t data, char out[3]) {
    snprintf(out, 3, "%02X", data);
}

int my_strnicmp(const char* str1, const char* str, int n) {
    assert(str1 != NULL && str != NULL && n >= 0);
    for (int i = 0; i < n; ++i) {
        int a = tolower((uint8_t)str1[i]);
        int b = tolower((uint8_t)str[i]);
        if (a != b) return a - b;
        if (a == 0 || b == 0) break;
    }
    return 0;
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

Point wgs84_to_utm(double lon, double lat) {
    const double UTM_K0 = 0.9996;
    const double M_PI = 3.1415926535898;

    const double WGS84_A = 6378137.0;

    const double WGS84_E2 = 0.00669437999013;
    const double WGS84_E4 = WGS84_E2 * WGS84_E2;
    const double WGS84_E6 = WGS84_E4 * WGS84_E2;
    const double WGS84_E0 = WGS84_E2 / (1 - WGS84_E2);

    const double WGS84_A0 = 1 - WGS84_E2 / 4 - 3 * WGS84_E4 / 64 - 5 * WGS84_E6 / 256;
    const double WGS84_A2 = 3.0 / 8.0 * (WGS84_E2 + WGS84_E4 / 4 + 15 * WGS84_E6 / 128);
    const double WGS84_A4 = 15.0 / 256.0 * (WGS84_E4 + 3 * WGS84_E6 / 4);
    const double WGS84_A6 = 35 * WGS84_E6 / 3072;

    double lat_rad = lat * M_PI / 180.0;
    double lon_rad = lon * M_PI / 180.0;
    int zone = (int)((lon + 180.0) / 6.0) + 1;

    double lon_origin = (zone - 1) * 6.0 - 180.0 + 3.0;
    double lon_origin_rad = lon_origin * M_PI / 180.0;

    double M = WGS84_A * (WGS84_A0 * lat_rad - WGS84_A2 * sin(2 * lat_rad) + WGS84_A4 * sin(4 * lat_rad) -
                          WGS84_A6 * sin(6 * lat_rad));
    double N = WGS84_A / sqrt(1 - WGS84_E2 * sin(lat_rad) * sin(lat_rad));
    double T = tan(lat_rad) * tan(lat_rad);
    double C = WGS84_E0 * cos(lat_rad) * cos(lat_rad);
    double A = (lon_rad - lon_origin_rad) * cos(lat_rad);

    double x = UTM_K0 * N *
               (A + (1 - T + C) * pow(A, 3) / 6 + (5 - 18 * T + T * T + 72 * C - 58 * WGS84_E2) * pow(A, 5) / 120);
    double y = UTM_K0 * (M + N * tan(lat_rad) *
                                 (A * A / 2 + (5 - T + 9 * C + 4 * C * C) * pow(A, 4) / 24 +
                                  (61 - 58 * T + T * T + 600 * C - 330 * WGS84_E2) * pow(A, 6) / 720));

    return (Point){x + 5e5, y + (lat < 0.0 ? 1e7 : 0.0)};
}
