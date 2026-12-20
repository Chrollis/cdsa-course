#include "huffman.h"
#include <assert.h>
#include <stdlib.h>

HuffmanNode* huffman_node_create_leaf(uint8_t data, int freq) {
    assert(freq >= 0);
    HuffmanNode* node = calloc(1, sizeof(HuffmanNode));
    assert(node != NULL);
    node->data = data;
    node->freq = freq;
    return node;
}

HuffmanNode* huffman_node_create(const HuffmanNode* lc, const HuffmanNode* rc) {
    assert(lc != NULL && rc != NULL);
    HuffmanNode* node = calloc(1, sizeof(HuffmanNode));
    assert(node != NULL);
    node->lc = lc;
    node->rc = rc;
    node->freq = lc->freq + rc->freq;
    return node;
}

bool huffman_node_is_leaf(const HuffmanNode* self) {
    assert(self != NULL);
    return self->lc == NULL && self->rc == NULL;
}

int huffman_node_height(const HuffmanNode* self) {
    assert(self != NULL);
    if (huffman_node_is_leaf(self)) return 0;
    int lh = huffman_node_height(self->lc);
    int rh = huffman_node_height(self->rc);
    return (lh > rh ? lh : rh) + 1;
}

void huffman_node_destroy(HuffmanNode* self) {
    assert(self != NULL);
    if (!huffman_node_is_leaf(self)) {
        huffman_node_destroy(self->lc);
        huffman_node_destroy(self->rc);
        free(self->lc);
        free(self->rc);
    }
    *self = (HuffmanNode){0};
}
