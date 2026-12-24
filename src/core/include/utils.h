#pragma once
#include <stdbool.h>
#include <stdint.h>

void byte_to_hex(uint8_t data, char out[3]);
int my_strnicmp(const char* str1, const char* str, int n);

// Packed bit buffer. The buffer owns data and uses LSB-first bit order:
// bit i lives at data[i / 8] bit (i % 8). size and capacity are in bits, and
// capacity is always a multiple of 8.
typedef struct BitBuffer {
    uint8_t* data;
    int size;
    int capacity;
} BitBuffer;

// Non-owning bit cursor over packed data using the same LSB-first bit order.
// size is the number of valid bits and pos is the next bit to read.
typedef struct BitReader {
    const uint8_t* data;
    int size;
    int pos;
} BitReader;

BitBuffer bit_buffer_create(void);
void bit_buffer_destroy(BitBuffer* self);
void bit_buffer_reserve(BitBuffer* self, int capacity);
void bit_buffer_push_bit(BitBuffer* self, bool bit);
void bit_buffer_push_bits(BitBuffer* self, const uint8_t* bits, int size);
int bit_buffer_byte_size(const BitBuffer* self);

BitReader bit_reader_create(const uint8_t* data, int size);
bool bit_reader_empty(const BitReader* self);
bool bit_reader_read_bit(BitReader* self);

typedef struct Point {
    double x, y;
} Point;

Point wgs84_to_utm(double lon, double lat);
