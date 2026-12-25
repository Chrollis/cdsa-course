#pragma once
#include <stdint.h>

typedef enum HuffmanFileStatus {
    HUFFMAN_FILE_OK = 0,
    HUFFMAN_FILE_ERR_OPEN_INPUT,
    HUFFMAN_FILE_ERR_READ_INPUT,
    HUFFMAN_FILE_ERR_OPEN_OUTPUT,
    HUFFMAN_FILE_ERR_WRITE_OUTPUT,
    HUFFMAN_FILE_ERR_TOO_LARGE,
    HUFFMAN_FILE_ERR_ENCODE,
    HUFFMAN_FILE_ERR_BAD_FORMAT,
    HUFFMAN_FILE_ERR_TRUNCATED,
    HUFFMAN_FILE_ERR_INVALID_CODE,
    HUFFMAN_FILE_ERR_MEMORY,
} HuffmanFileStatus;

typedef struct HuffmanFileReport {
    uint64_t input_bytes;
    uint64_t output_bytes;
    uint64_t tree_bits;
    uint64_t data_bits;
} HuffmanFileReport;

/*
 * CDH1 file layout, little-endian:
 *   0..3   magic "CDH1"
 *   4..11  tree_bits
 *   12..19 data_bits
 *   20..   ceil((tree_bits + data_bits) / 8) packed LSB-first bits
 *
 * The serialized tree immediately precedes the encoded payload in the bit
 * stream. Lengths are stored in bits so the final byte's padding is ignored.
 */
HuffmanFileStatus huffman_file_compress(
    const char* input_path, const char* output_path, HuffmanFileReport* report);
HuffmanFileStatus huffman_file_decompress(
    const char* input_path, const char* output_path, HuffmanFileReport* report);
const char* huffman_file_status_text(HuffmanFileStatus status);
