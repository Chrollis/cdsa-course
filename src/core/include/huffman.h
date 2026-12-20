#pragma once
#include <stdbool.h>
#include "utils.h"

typedef struct HuffmanNode {
    uint8_t data;
    int freq;
    struct HuffmanNode *lc, *rc;
} HuffmanNode;

typedef struct HuffmanTree {
    HuffmanNode root;
} HuffmanTree;

HuffmanNode* huffman_node_create_leaf(uint8_t data, int freq);
HuffmanNode* huffman_node_create(const HuffmanNode* lc, const HuffmanNode* rc);
bool huffman_node_is_leaf(const HuffmanNode* self);
int huffman_node_height(const HuffmanNode* self);
void huffman_node_destroy(HuffmanNode* self);
