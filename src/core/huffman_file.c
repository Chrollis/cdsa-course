#include "huffman_file.h"
#include "huffman_tree.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HUFFMAN_FILE_HEADER_SIZE 20
#define HUFFMAN_FILE_MAX_TREE_BITS 2559
#define HUFFMAN_FILE_MAX_BITS ((INT_MAX / 8) * 8)

typedef struct HuffmanFileBytes {
    uint8_t* data;
    int size;
} HuffmanFileBytes;

static void huffman_file_put_u64(uint8_t out[8], uint64_t value) {
    for (int i = 0; i < 8; ++i) {
        out[i] = (uint8_t)(value >> (i * 8));
    }
}

static uint64_t huffman_file_get_u64(const uint8_t in[8]) {
    uint64_t value = 0;
    for (int i = 0; i < 8; ++i) {
        value |= (uint64_t)in[i] << (i * 8);
    }
    return value;
}

static HuffmanFileStatus huffman_file_read_all(const char* path, HuffmanFileBytes* out) {
    *out = (HuffmanFileBytes){0};
    FILE* file = fopen(path, "rb");
    if (file == NULL) return HUFFMAN_FILE_ERR_OPEN_INPUT;

    size_t capacity = 4096;
    size_t length = 0;
    uint8_t* data = malloc(capacity);
    if (data == NULL) {
        fclose(file);
        return HUFFMAN_FILE_ERR_MEMORY;
    }

    for (;;) {
        if (length == capacity) {
            size_t next_capacity;
            if (capacity >= (size_t)INT_MAX) {
                free(data);
                fclose(file);
                return HUFFMAN_FILE_ERR_TOO_LARGE;
            }
            next_capacity = capacity > (size_t)INT_MAX / 2 ? (size_t)INT_MAX : capacity * 2;
            uint8_t* grown = realloc(data, next_capacity);
            if (grown == NULL) {
                free(data);
                fclose(file);
                return HUFFMAN_FILE_ERR_MEMORY;
            }
            data = grown;
            capacity = next_capacity;
        }

        size_t count = fread(data + length, 1, capacity - length, file);
        length += count;
        if (count == 0) {
            if (ferror(file)) {
                free(data);
                fclose(file);
                return HUFFMAN_FILE_ERR_READ_INPUT;
            }
            break;
        }
    }

    if (fclose(file) != 0) {
        free(data);
        return HUFFMAN_FILE_ERR_READ_INPUT;
    }

    out->data = data;
    out->size = (int)length;
    return HUFFMAN_FILE_OK;
}

static HuffmanFileStatus huffman_file_write_all(const char* path, const uint8_t* data, size_t size) {
    FILE* file = fopen(path, "wb");
    if (file == NULL) return HUFFMAN_FILE_ERR_OPEN_OUTPUT;

    if (size > 0 && fwrite(data, 1, size, file) != size) {
        fclose(file);
        return HUFFMAN_FILE_ERR_WRITE_OUTPUT;
    }
    if (fclose(file) != 0) return HUFFMAN_FILE_ERR_WRITE_OUTPUT;
    return HUFFMAN_FILE_OK;
}

HuffmanFileStatus huffman_file_compress(
    const char* input_path, const char* output_path, HuffmanFileReport* report) {
    if (report == NULL) return HUFFMAN_FILE_ERR_ENCODE;
    *report = (HuffmanFileReport){0};

    HuffmanFileBytes input = {0};
    HuffmanFileStatus file_status = huffman_file_read_all(input_path, &input);
    if (file_status != HUFFMAN_FILE_OK) return file_status;

    HuffmanTree tree = huffman_tree_create(input.data, input.size);
    uint64_t encoded_bits = 0;
    for (int i = 0; i < input.size; ++i) {
        encoded_bits += (uint64_t)tree.codes[input.data[i]].size;
        if (encoded_bits > HUFFMAN_FILE_MAX_BITS) break;
    }
    if (encoded_bits > HUFFMAN_FILE_MAX_BITS) {
        free(input.data);
        huffman_tree_destroy(&tree);
        return HUFFMAN_FILE_ERR_TOO_LARGE;
    }

    BitBuffer tree_bits = bit_buffer_create();
    BitBuffer encoded = bit_buffer_create();
    huffman_tree_serialize(&tree, &tree_bits);
    HuffmanStatus huff_status = huffman_tree_encode(&tree, input.data, input.size, &encoded);
    if (huff_status != HUFFMAN_OK ||
        (uint64_t)tree_bits.size + (uint64_t)encoded.size > (uint64_t)HUFFMAN_FILE_MAX_BITS) {
        bit_buffer_destroy(&tree_bits);
        bit_buffer_destroy(&encoded);
        huffman_tree_destroy(&tree);
        free(input.data);
        return huff_status == HUFFMAN_OK ? HUFFMAN_FILE_ERR_TOO_LARGE : HUFFMAN_FILE_ERR_ENCODE;
    }

    BitBuffer packed = bit_buffer_create();
    bit_buffer_push_bits(&packed, tree_bits.data, tree_bits.size);
    bit_buffer_push_bits(&packed, encoded.data, encoded.size);
    int packed_size = bit_buffer_byte_size(&packed);
    size_t output_size = (size_t)HUFFMAN_FILE_HEADER_SIZE + (size_t)packed_size;
    uint8_t* output = malloc(output_size);
    if (output == NULL) {
        bit_buffer_destroy(&packed);
        bit_buffer_destroy(&tree_bits);
        bit_buffer_destroy(&encoded);
        huffman_tree_destroy(&tree);
        free(input.data);
        return HUFFMAN_FILE_ERR_MEMORY;
    }

    memcpy(output, "CDH1", 4);
    huffman_file_put_u64(output + 4, (uint64_t)tree_bits.size);
    huffman_file_put_u64(output + 12, (uint64_t)encoded.size);
    if (packed_size > 0) memcpy(output + HUFFMAN_FILE_HEADER_SIZE, packed.data, (size_t)packed_size);

    file_status = huffman_file_write_all(output_path, output, output_size);
    if (file_status == HUFFMAN_FILE_OK) {
        report->input_bytes = (uint64_t)input.size;
        report->output_bytes = (uint64_t)output_size;
        report->tree_bits = (uint64_t)tree_bits.size;
        report->data_bits = (uint64_t)encoded.size;
    }

    free(output);
    bit_buffer_destroy(&packed);
    bit_buffer_destroy(&tree_bits);
    bit_buffer_destroy(&encoded);
    huffman_tree_destroy(&tree);
    free(input.data);
    return file_status;
}

HuffmanFileStatus huffman_file_decompress(
    const char* input_path, const char* output_path, HuffmanFileReport* report) {
    if (report == NULL) return HUFFMAN_FILE_ERR_BAD_FORMAT;
    *report = (HuffmanFileReport){0};

    HuffmanFileBytes input = {0};
    HuffmanFileStatus file_status = huffman_file_read_all(input_path, &input);
    if (file_status != HUFFMAN_FILE_OK) return file_status;

    if (input.size < HUFFMAN_FILE_HEADER_SIZE || memcmp(input.data, "CDH1", 4) != 0) {
        free(input.data);
        return HUFFMAN_FILE_ERR_BAD_FORMAT;
    }

    uint64_t tree_bits_count = huffman_file_get_u64(input.data + 4);
    uint64_t data_bits_count = huffman_file_get_u64(input.data + 12);
    uint64_t payload_bits = (uint64_t)(input.size - HUFFMAN_FILE_HEADER_SIZE) * 8u;

    if (data_bits_count > UINT64_MAX - tree_bits_count) {
        free(input.data);
        return HUFFMAN_FILE_ERR_BAD_FORMAT;
    }
    uint64_t total_bits = tree_bits_count + data_bits_count;
    if (tree_bits_count > HUFFMAN_FILE_MAX_TREE_BITS || total_bits > (uint64_t)HUFFMAN_FILE_MAX_BITS ||
        total_bits > payload_bits || payload_bits - total_bits >= 8u) {
        free(input.data);
        return HUFFMAN_FILE_ERR_BAD_FORMAT;
    }
    for (uint64_t bit = total_bits; bit < payload_bits; ++bit) {
        if ((input.data[HUFFMAN_FILE_HEADER_SIZE + bit / 8] & (uint8_t)(1u << (bit % 8))) != 0) {
            free(input.data);
            return HUFFMAN_FILE_ERR_BAD_FORMAT;
        }
    }

    BitReader reader = bit_reader_create(
        input.data + HUFFMAN_FILE_HEADER_SIZE, (int)total_bits);
    HuffmanTree tree = {0};
    HuffmanStatus huff_status = huffman_tree_deserialize(&reader, &tree);
    if (huff_status != HUFFMAN_OK || (uint64_t)reader.pos != tree_bits_count) {
        huffman_tree_destroy(&tree);
        free(input.data);
        return huff_status == HUFFMAN_OK ? HUFFMAN_FILE_ERR_BAD_FORMAT : HUFFMAN_FILE_ERR_TRUNCATED;
    }

    BitBuffer decoded = bit_buffer_create();
    huff_status = huffman_tree_decode(&tree, &reader, &decoded);
    if (huff_status != HUFFMAN_OK || (uint64_t)reader.pos != total_bits || decoded.size % 8 != 0) {
        if (huff_status == HUFFMAN_ERR_INVALID_CODE) file_status = HUFFMAN_FILE_ERR_INVALID_CODE;
        else if (huff_status == HUFFMAN_ERR_TRUNCATED) file_status = HUFFMAN_FILE_ERR_TRUNCATED;
        else file_status = HUFFMAN_FILE_ERR_BAD_FORMAT;
        bit_buffer_destroy(&decoded);
        huffman_tree_destroy(&tree);
        free(input.data);
        return file_status;
    }

    int decoded_size = decoded.size / 8;
    file_status = huffman_file_write_all(output_path, decoded.data, (size_t)decoded_size);
    if (file_status == HUFFMAN_FILE_OK) {
        report->input_bytes = (uint64_t)input.size;
        report->output_bytes = (uint64_t)decoded_size;
        report->tree_bits = tree_bits_count;
        report->data_bits = data_bits_count;
    }

    bit_buffer_destroy(&decoded);
    huffman_tree_destroy(&tree);
    free(input.data);
    return file_status;
}

const char* huffman_file_status_text(HuffmanFileStatus status) {
    switch (status) {
        case HUFFMAN_FILE_OK:
            return "ok";
        case HUFFMAN_FILE_ERR_OPEN_INPUT:
            return "cannot open input file";
        case HUFFMAN_FILE_ERR_READ_INPUT:
            return "cannot read input file";
        case HUFFMAN_FILE_ERR_OPEN_OUTPUT:
            return "cannot open output file";
        case HUFFMAN_FILE_ERR_WRITE_OUTPUT:
            return "cannot write output file";
        case HUFFMAN_FILE_ERR_TOO_LARGE:
            return "input is too large for the bit buffer";
        case HUFFMAN_FILE_ERR_ENCODE:
            return "Huffman encoding failed";
        case HUFFMAN_FILE_ERR_BAD_FORMAT:
            return "not a valid CDH1 Huffman file";
        case HUFFMAN_FILE_ERR_TRUNCATED:
            return "Huffman stream is truncated";
        case HUFFMAN_FILE_ERR_INVALID_CODE:
            return "Huffman stream contains an invalid code";
        case HUFFMAN_FILE_ERR_MEMORY:
            return "out of memory";
        default:
            return "unknown Huffman file error";
    }
}
