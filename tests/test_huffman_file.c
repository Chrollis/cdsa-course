#include "huffman_file.h"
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

static int write_bytes(const char* path, const uint8_t* data, int size) {
    FILE* file = fopen(path, "wb");
    if (file == NULL) return -1;
    size_t written = size > 0 ? fwrite(data, 1, (size_t)size, file) : 0;
    int closed = fclose(file);
    return written == (size_t)size && closed == 0 ? 0 : -1;
}

static int read_bytes(const char* path, uint8_t* out, int capacity) {
    FILE* file = fopen(path, "rb");
    if (file == NULL) return -1;
    size_t count = fread(out, 1, (size_t)capacity, file);
    int closed = fclose(file);
    return count <= (size_t)capacity && closed == 0 ? (int)count : -1;
}

static int check_roundtrip(const uint8_t* data, int size) {
    const char* input_path = "test_huffman_file_input.bin";
    const char* packed_path = "test_huffman_file_packed.huff";
    const char* output_path = "test_huffman_file_output.bin";
    uint8_t decoded[4096];

    CHECK(write_bytes(input_path, data, size) == 0);

    HuffmanFileReport compressed = {0};
    CHECK(huffman_file_compress(input_path, packed_path, &compressed) == HUFFMAN_FILE_OK);
    CHECK(compressed.input_bytes == (uint64_t)size);
    CHECK(compressed.output_bytes >= 20);
    CHECK(compressed.output_bytes == 20 + (compressed.tree_bits + compressed.data_bits + 7) / 8);

    uint8_t header[4];
    CHECK(read_bytes(packed_path, header, 4) == 4);
    CHECK(memcmp(header, "CDH1", 4) == 0);

    HuffmanFileReport decompressed = {0};
    CHECK(huffman_file_decompress(packed_path, output_path, &decompressed) == HUFFMAN_FILE_OK);
    CHECK(decompressed.output_bytes == (uint64_t)size);
    CHECK(decompressed.tree_bits == compressed.tree_bits);
    CHECK(decompressed.data_bits == compressed.data_bits);

    int decoded_size = read_bytes(output_path, decoded, (int)sizeof(decoded));
    CHECK(decoded_size == size);
    if (size > 0) CHECK(memcmp(decoded, data, (size_t)size) == 0);

    remove(input_path);
    remove(packed_path);
    remove(output_path);
    return 0;
}

int main(void) {
    {
        const uint8_t data[] = {0x00, 0x41, 0xFF, 0x41, 0x41, 0x10, 0x00};
        CHECK(check_roundtrip(data, (int)sizeof data) == 0);
    }
    {
        uint8_t data[1024];
        for (int i = 0; i < (int)sizeof data; ++i) {
            data[i] = (uint8_t)((i * 37 + (i / 7)) & 0xFF);
        }
        CHECK(check_roundtrip(data, (int)sizeof data) == 0);
    }
    {
        CHECK(check_roundtrip(NULL, 0) == 0);
    }

    {
        const uint8_t invalid[20] = {0};
        CHECK(write_bytes("bad.huff", invalid, (int)sizeof invalid) == 0);
        HuffmanFileReport report = {0};
        CHECK(
            huffman_file_decompress("bad.huff", "unused.bin", &report) ==
            HUFFMAN_FILE_ERR_BAD_FORMAT);
        remove("bad.huff");
    }

    {
        const uint8_t data[] = {'a', 'b', 'r', 'a', 'c', 'a', 'd', 'a', 'b', 'r', 'a'};
        CHECK(write_bytes("truncate.in", data, (int)sizeof data) == 0);
        HuffmanFileReport report = {0};
        CHECK(huffman_file_compress("truncate.in", "truncate.huff", &report) == HUFFMAN_FILE_OK);

        uint8_t packed[128];
        int packed_size = read_bytes("truncate.huff", packed, (int)sizeof packed);
        CHECK(packed_size > 20);
        CHECK(write_bytes("truncate.huff", packed, packed_size - 1) == 0);

        CHECK(
            huffman_file_decompress("truncate.huff", "unused.bin", &report) ==
            HUFFMAN_FILE_ERR_BAD_FORMAT);
        remove("truncate.in");
        remove("truncate.huff");
    }

    return 0;
}
