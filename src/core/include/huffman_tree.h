#pragma once
#include <stdbool.h>
#include "utils.h"

typedef enum HuffmanStatus {
    HUFFMAN_OK = 0,
    HUFFMAN_ERR_TRUNCATED,
    HUFFMAN_ERR_UNKNOWN_SYMBOL,
    HUFFMAN_ERR_INVALID_CODE,
} HuffmanStatus;

// Owned prefix-tree nodes; codes[] stores the bit path for each byte value.
typedef struct HuffmanNode {
    uint8_t data;
    int freq;
    struct HuffmanNode *lc, *rc;
} HuffmanNode;

typedef struct HuffmanCode {
    uint8_t bits[32];
    int size;
} HuffmanCode;

typedef struct HuffmanTree {
    HuffmanNode* root;
    HuffmanCode codes[256];
} HuffmanTree;

HuffmanTree huffman_tree_create(const uint8_t* bytes, int size);
void huffman_tree_destroy(HuffmanTree* self);

void huffman_code_push(HuffmanCode* self, bool bit);
void huffman_code_pop(HuffmanCode* self);
bool huffman_code_test(HuffmanCode* self, int index);

// Status-returning functions use out as an output-only parameter. On failure
// they release partial results and leave *out zeroed; on success the caller
// owns *out. A reader that fails is left at an unspecified position and must
// not be reused as a valid stream.
void huffman_tree_serialize(const HuffmanTree* self, BitBuffer* buf);
HuffmanStatus huffman_tree_deserialize(BitReader* reader, HuffmanTree* out);
HuffmanStatus huffman_tree_encode(
    const HuffmanTree* self, const uint8_t* bytes, int size, BitBuffer* out);
HuffmanStatus huffman_tree_decode(const HuffmanTree* self, BitReader* reader, BitBuffer* out);
