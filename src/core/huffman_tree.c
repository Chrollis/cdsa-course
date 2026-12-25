#include "huffman_tree.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "heap.h"

static HuffmanNode* huffman_node_create_leaf(uint8_t data, int freq) {
    assert(freq >= 0);
    HuffmanNode* node = calloc(1, sizeof(HuffmanNode));
    assert(node != NULL);
    node->data = data;
    node->freq = freq;
    return node;
}

static HuffmanNode* huffman_node_create(HuffmanNode* lc, HuffmanNode* rc) {
    HuffmanNode* node = calloc(1, sizeof(HuffmanNode));
    assert(node != NULL);
    node->lc = lc;
    node->rc = rc;
    node->freq = (lc == NULL ? 0 : lc->freq) + (rc == NULL ? 0 : rc->freq);
    return node;
}

static bool huffman_node_is_leaf(const HuffmanNode* self) {
    assert(self != NULL);
    return self->lc == NULL && self->rc == NULL;
}

static int huffman_node_height(const HuffmanNode* self) {
    if (self == NULL) return -1;
    int lh = huffman_node_height(self->lc);
    int rh = huffman_node_height(self->rc);
    return (lh > rh ? lh : rh) + 1;
}

static void huffman_node_destroy(HuffmanNode* self) {
    if (self == NULL) return;
    huffman_node_destroy(self->lc);
    huffman_node_destroy(self->rc);
    free(self);
}

static bool huffman_node_compare(const void* a, const void* b) {
    const HuffmanNode *p = *(const HuffmanNode**)a, *q = *(const HuffmanNode**)b;
    if (p->freq != q->freq) return p->freq < q->freq;
    int ha = huffman_node_height(p);
    int hb = huffman_node_height(q);
    if (ha != hb) return ha < hb;
    return p->data < q->data;
}

void huffman_code_push(HuffmanCode* self, bool bit) {
    assert(self != NULL && self->size < 256);
    int i = self->size / 8, j = self->size % 8;
    if (bit) {
        self->bits[i] |= ((uint8_t)1u << j);
    }
    self->size += 1;
}

void huffman_code_pop(HuffmanCode* self) {
    assert(self != NULL && self->size > 0);
    self->size -= 1;
    int i = self->size / 8, j = self->size % 8;
    self->bits[i] &= ~((uint8_t)1u << j);
}

bool huffman_code_test(HuffmanCode* self, int index) {
    assert(self != NULL && index >= 0 && index < self->size);
    int i = index / 8, j = index % 8;
    return (self->bits[i] & ((uint8_t)1u << j)) != 0;
}

static void huffman_node_gen_codes(const HuffmanNode* root, HuffmanCode* curr, HuffmanCode codes[256]) {
    assert(curr != NULL);
    if (root == NULL) return;
    if (huffman_node_is_leaf(root)) {
        codes[root->data] = *curr;
        return;
    }
    if (root->lc != NULL) {
        huffman_code_push(curr, false);
        huffman_node_gen_codes(root->lc, curr, codes);
        huffman_code_pop(curr);
    }
    if (root->rc != NULL) {
        huffman_code_push(curr, true);
        huffman_node_gen_codes(root->rc, curr, codes);
        huffman_code_pop(curr);
    }
}

static void huffman_tree_gen_codes(HuffmanTree* self) {
    assert(self != NULL);
    if (self->root == NULL) return;
    if (huffman_node_is_leaf(self->root)) {
        self->codes[self->root->data] = (HuffmanCode){.size = 1};
        return;
    }
    HuffmanCode code = {0};
    huffman_node_gen_codes(self->root, &code, self->codes);
}

HuffmanTree huffman_tree_create(const uint8_t* bytes, int size) {
    assert(size >= 0 && (size == 0 || bytes != NULL));
    Heap pq = heap_create(sizeof(HuffmanNode*), huffman_node_compare);
    int freq_table[256] = {0};
    for (int i = 0; i < size; ++i) {
        freq_table[bytes[i]]++;
    }
    HuffmanTree res = {0};
    for (int i = 0; i < 256; ++i) {
        if (freq_table[i] == 0) continue;
        HuffmanNode* node = huffman_node_create_leaf((uint8_t)i, freq_table[i]);
        heap_push(&pq, &node);
    }
    if (heap_empty(&pq)) {
        res.root = NULL;
    } else {
        while (pq.size > 1) {
            HuffmanNode *l, *r;
            heap_pop(&pq, &l);
            heap_pop(&pq, &r);
            HuffmanNode* node = huffman_node_create(l, r);
            heap_push(&pq, &node);
        }
        heap_pop(&pq, &res.root);
    }
    heap_destroy(&pq);
    huffman_tree_gen_codes(&res);
    return res;
}

void huffman_tree_destroy(HuffmanTree* self) {
    assert(self != NULL);
    huffman_node_destroy(self->root);
    *self = (HuffmanTree){0};
}

static void huffman_node_serialize(const HuffmanNode* root, BitBuffer* buf) {
    if (root == NULL) return;
    if (huffman_node_is_leaf(root)) {
        bit_buffer_push_bit(buf, true);
        bit_buffer_push_bits(buf, &root->data, 8);
    } else {
        bit_buffer_push_bit(buf, false);
        huffman_node_serialize(root->lc, buf);
        huffman_node_serialize(root->rc, buf);
    }
}

void huffman_tree_serialize(const HuffmanTree* self, BitBuffer* buf) {
    assert(self != NULL && buf != NULL);
    huffman_node_serialize(self->root, buf);
}

static HuffmanNode* huffman_node_deserialize(BitReader* reader) {
    assert(reader != NULL);
    if (reader->pos >= reader->size) return NULL;
    if (bit_reader_read_bit(reader)) {
        uint8_t data = 0;
        for (int i = 0; i < 8; ++i) {
            if (reader->pos >= reader->size) return NULL;
            data |= ((uint8_t)bit_reader_read_bit(reader) << i);
        }
        return huffman_node_create_leaf(data, 0);
    } else {
        HuffmanNode* lc = huffman_node_deserialize(reader);
        if (lc == NULL) return NULL;
        HuffmanNode* rc = huffman_node_deserialize(reader);
        if (rc == NULL) {
            huffman_node_destroy(lc);
            return NULL;
        }
        return huffman_node_create(lc, rc);
    }
}

HuffmanStatus huffman_tree_deserialize(BitReader* reader, HuffmanTree* out) {
    assert(reader != NULL && out != NULL);
    *out = (HuffmanTree){0};
    if (reader->pos >= reader->size) return HUFFMAN_OK;

    HuffmanNode* root = huffman_node_deserialize(reader);
    if (root == NULL) return HUFFMAN_ERR_TRUNCATED;
    out->root = root;
    huffman_tree_gen_codes(out);
    return HUFFMAN_OK;
}

HuffmanStatus huffman_tree_encode(
    const HuffmanTree* self, const uint8_t* bytes, int size, BitBuffer* out) {
    assert(self != NULL && out != NULL && size >= 0);
    assert(size == 0 || bytes != NULL);
    *out = (BitBuffer){0};
    BitBuffer ans = bit_buffer_create();
    for (int i = 0; i < size; ++i) {
        const HuffmanCode* seg = self->codes + bytes[i];
        if (seg->size == 0) {
            bit_buffer_destroy(&ans);
            return HUFFMAN_ERR_UNKNOWN_SYMBOL;
        }
        bit_buffer_push_bits(&ans, seg->bits, seg->size);
    }
    *out = ans;
    return HUFFMAN_OK;
}

HuffmanStatus huffman_tree_decode(const HuffmanTree* self, BitReader* reader, BitBuffer* out) {
    assert(self != NULL && reader != NULL && out != NULL);
    *out = (BitBuffer){0};
    if (reader->pos >= reader->size) return HUFFMAN_OK;
    if (self->root == NULL) return HUFFMAN_ERR_TRUNCATED;

    BitBuffer ans = bit_buffer_create();
    if (huffman_node_is_leaf(self->root)) {
        while (reader->pos < reader->size) {
            if (bit_reader_read_bit(reader)) {
                bit_buffer_destroy(&ans);
                return HUFFMAN_ERR_INVALID_CODE;
            }
            bit_buffer_push_bits(&ans, &self->root->data, 8);
        }
        *out = ans;
        return HUFFMAN_OK;
    }
    while (reader->pos < reader->size) {
        const HuffmanNode* node = self->root;
        while (!huffman_node_is_leaf(node)) {
            if (reader->pos >= reader->size) {
                bit_buffer_destroy(&ans);
                return HUFFMAN_ERR_TRUNCATED;
            }
            node = bit_reader_read_bit(reader) ? node->rc : node->lc;
            if (node == NULL) {
                bit_buffer_destroy(&ans);
                return HUFFMAN_ERR_TRUNCATED;
            }
        }
        bit_buffer_push_bits(&ans, &node->data, 8);
    }
    *out = ans;
    return HUFFMAN_OK;
}
