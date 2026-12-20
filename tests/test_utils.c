#include "utils.h"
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
    {
        char hex[3] = {0};
        byte_to_hex(0x2A, hex);
        CHECK(strcmp(hex, "2A") == 0);
    }

    {
        BitBuffer buffer = bit_buffer_create();
        CHECK(buffer.data == NULL && buffer.size == 0 && buffer.capacity == 0);
        bit_buffer_reserve(&buffer, 65);
        CHECK(buffer.capacity >= 65 && buffer.capacity % 8 == 0);
        CHECK(buffer.size == 0);
        bit_buffer_destroy(&buffer);
        CHECK(buffer.data == NULL && buffer.size == 0 && buffer.capacity == 0);
    }

    {
        const bool bits[] = {true, true, false, true, false, false, false, true, true, false};
        const int count = (int)(sizeof(bits) / sizeof(bits[0]));
        BitBuffer buffer = bit_buffer_create();
        for (int i = 0; i < count; ++i) {
            bit_buffer_push_bit(&buffer, bits[i]);
        }

        CHECK(buffer.size == count);
        CHECK(bit_buffer_byte_size(&buffer) == 2);
        CHECK(buffer.data[0] == 0x8B);
        CHECK(buffer.data[1] == 0x01);
        CHECK((buffer.data[1] & 0xFC) == 0);

        BitReader reader = bit_reader_create(buffer.data, buffer.size);
        for (int i = 0; i < count; ++i) {
            CHECK(!bit_reader_empty(&reader));
            CHECK(bit_reader_read_bit(&reader) == bits[i]);
        }
        CHECK(bit_reader_empty(&reader));
        CHECK(reader.pos == count);
        bit_buffer_destroy(&buffer);
    }

    {
        uint8_t source[] = {0x05};
        BitBuffer buffer = bit_buffer_create();
        bit_buffer_push_bit(&buffer, true);
        bit_buffer_push_bits(&buffer, source, 3);
        CHECK(buffer.size == 4);
        CHECK(bit_buffer_byte_size(&buffer) == 1);
        CHECK(buffer.data[0] == 0x0B);
        CHECK(buffer.data[0] >> 4 == 0);

        bit_buffer_push_bits(&buffer, NULL, 0);
        CHECK(buffer.size == 4 && buffer.data[0] == 0x0B);

        BitReader reader = bit_reader_create(buffer.data, buffer.size);
        const bool expected[] = {true, true, false, true};
        for (int i = 0; i < 4; ++i) {
            CHECK(bit_reader_read_bit(&reader) == expected[i]);
        }
        CHECK(bit_reader_empty(&reader));
        bit_buffer_destroy(&buffer);
    }

    {
        BitBuffer buffer = bit_buffer_create();
        bit_buffer_reserve(&buffer, 65);
        bool expected[100];
        for (int i = 0; i < 100; ++i) {
            expected[i] = ((i * 7 + 3) % 5) < 2;
            bit_buffer_push_bit(&buffer, expected[i]);
        }

        CHECK(buffer.size == 100);
        CHECK(buffer.capacity >= 100 && buffer.capacity % 8 == 0);
        CHECK(bit_buffer_byte_size(&buffer) == 13);
        CHECK((buffer.data[12] & 0xF0) == 0);

        BitReader reader = bit_reader_create(buffer.data, buffer.size);
        for (int i = 0; i < 100; ++i) {
            CHECK(bit_reader_read_bit(&reader) == expected[i]);
        }
        CHECK(bit_reader_empty(&reader));
        bit_buffer_destroy(&buffer);
    }

    {
        BitReader reader = bit_reader_create(NULL, 0);
        CHECK(bit_reader_empty(&reader));
        CHECK(reader.pos == 0);
    }

    return 0;
}
