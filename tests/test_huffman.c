#include "huffman_tree.h"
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

static int check_roundtrip(const uint8_t* input, int size) {
    HuffmanTree tree = huffman_tree_create(input, size);
    CHECK(tree.root != NULL);

    BitBuffer stream = bit_buffer_create();
    huffman_tree_serialize(&tree, &stream);

    BitBuffer encoded = bit_buffer_create();
    CHECK(huffman_tree_encode(&tree, input, size, &encoded) == HUFFMAN_OK);
    CHECK(encoded.size > 0);
    bit_buffer_push_bits(&stream, encoded.data, encoded.size);

    BitReader reader = bit_reader_create(stream.data, stream.size);
    HuffmanTree loaded = {0};
    CHECK(huffman_tree_deserialize(&reader, &loaded) == HUFFMAN_OK);
    CHECK(reader.pos == stream.size - encoded.size);

    BitBuffer decoded = bit_buffer_create();
    CHECK(huffman_tree_decode(&loaded, &reader, &decoded) == HUFFMAN_OK);
    CHECK(reader.pos == stream.size);
    CHECK(decoded.size == size * 8);
    if (size > 0) CHECK(memcmp(decoded.data, input, (size_t)size) == 0);

    bit_buffer_destroy(&decoded);
    huffman_tree_destroy(&loaded);
    bit_buffer_destroy(&encoded);
    bit_buffer_destroy(&stream);
    huffman_tree_destroy(&tree);
    return 0;
}

int main(void) {
    {
        HuffmanCode code = {0};
        const bool bits[] = {true, false, true, true, false, false, false, true, true};
        const int count = (int)(sizeof(bits) / sizeof(bits[0]));
        for (int i = 0; i < count; ++i) huffman_code_push(&code, bits[i]);
        CHECK(code.size == count);
        for (int i = 0; i < count; ++i) {
            CHECK(huffman_code_test(&code, i) == bits[i]);
        }
        huffman_code_pop(&code);
        CHECK(code.size == count - 1);
        for (int i = 0; i < code.size; ++i) {
            CHECK(huffman_code_test(&code, i) == bits[i]);
        }
    }

    {
        const uint8_t input[] = {0x01, 0x80, 0x00, 0xFF};
        CHECK(check_roundtrip(input, (int)sizeof(input)) == 0);
    }

    {
        uint8_t input[256];
        for (int i = 0; i < 256; ++i) input[i] = (uint8_t)i;
        CHECK(check_roundtrip(input, 256) == 0);
    }

    {
        HuffmanTree empty = huffman_tree_create(NULL, 0);
        CHECK(empty.root == NULL);
        BitBuffer encoded = bit_buffer_create();
        CHECK(huffman_tree_encode(&empty, NULL, 0, &encoded) == HUFFMAN_OK);
        CHECK(encoded.size == 0);

        BitReader reader = bit_reader_create(NULL, 0);
        HuffmanTree loaded = {0};
        CHECK(huffman_tree_deserialize(&reader, &loaded) == HUFFMAN_OK);
        CHECK(loaded.root == NULL);

        BitBuffer decoded = bit_buffer_create();
        CHECK(huffman_tree_decode(&loaded, &reader, &decoded) == HUFFMAN_OK);
        CHECK(decoded.size == 0);

        bit_buffer_destroy(&decoded);
        huffman_tree_destroy(&loaded);
        bit_buffer_destroy(&encoded);
        huffman_tree_destroy(&empty);
    }

    {
        const uint8_t input[] = {0x41, 0x41, 0x41, 0x41, 0x41};
        const int size = (int)(sizeof(input) / sizeof(input[0]));
        HuffmanTree tree = huffman_tree_create(input, size);
        CHECK(tree.root != NULL && tree.root->lc == NULL && tree.root->rc == NULL);
        CHECK(tree.codes[0x41].size == 1 && tree.codes[0x41].bits[0] == 0);

        BitBuffer encoded = bit_buffer_create();
        CHECK(huffman_tree_encode(&tree, input, size, &encoded) == HUFFMAN_OK);
        CHECK(encoded.size == size);

        BitBuffer stream = bit_buffer_create();
        huffman_tree_serialize(&tree, &stream);
        bit_buffer_push_bits(&stream, encoded.data, encoded.size);

        BitReader reader = bit_reader_create(stream.data, stream.size);
        HuffmanTree loaded = {0};
        CHECK(huffman_tree_deserialize(&reader, &loaded) == HUFFMAN_OK);
        CHECK(loaded.codes[0x41].size == 1 && loaded.codes[0x41].bits[0] == 0);

        BitBuffer decoded = bit_buffer_create();
        CHECK(huffman_tree_decode(&loaded, &reader, &decoded) == HUFFMAN_OK);
        CHECK(decoded.size == size * 8);
        for (int i = 0; i < size; ++i) CHECK(decoded.data[i] == 0x41);

        uint8_t invalid_bits = 0x01;
        BitReader invalid_reader = bit_reader_create(&invalid_bits, 1);
        BitBuffer invalid_decoded = bit_buffer_create();
        CHECK(huffman_tree_decode(&loaded, &invalid_reader, &invalid_decoded) == HUFFMAN_ERR_INVALID_CODE);
        CHECK(invalid_decoded.data == NULL && invalid_decoded.size == 0 && invalid_decoded.capacity == 0);
        bit_buffer_destroy(&invalid_decoded);

        bit_buffer_destroy(&decoded);
        huffman_tree_destroy(&loaded);
        bit_buffer_destroy(&stream);
        bit_buffer_destroy(&encoded);
        huffman_tree_destroy(&tree);
    }

    {
        const uint8_t input[] = "aaaaaaaabbbbccdd";
        const int size = (int)(sizeof(input) - 1);
        HuffmanTree tree = huffman_tree_create(input, size);
        CHECK(tree.codes['a'].size == 1);
        CHECK(tree.codes['b'].size == 2);
        CHECK(tree.codes['c'].size == 3);
        CHECK(tree.codes['d'].size == 3);

        BitBuffer encoded = bit_buffer_create();
        CHECK(huffman_tree_encode(&tree, input, size, &encoded) == HUFFMAN_OK);
        CHECK(encoded.size == 28);
        bit_buffer_destroy(&encoded);
        huffman_tree_destroy(&tree);
    }

    {
        const uint8_t input[] = {0x00, 0x01, 0x02, 0x03};
        const int size = (int)(sizeof(input) / sizeof(input[0]));
        HuffmanTree tree = huffman_tree_create(input, size);

        BitBuffer stream = bit_buffer_create();
        huffman_tree_serialize(&tree, &stream);
        BitReader truncated_tree = bit_reader_create(stream.data, stream.size - 1);
        HuffmanTree failed_tree = {0};
        CHECK(huffman_tree_deserialize(&truncated_tree, &failed_tree) == HUFFMAN_ERR_TRUNCATED);
        CHECK(failed_tree.root == NULL && failed_tree.codes[0].size == 0);
        huffman_tree_destroy(&failed_tree);

        BitBuffer encoded = bit_buffer_create();
        CHECK(huffman_tree_encode(&tree, input, size, &encoded) == HUFFMAN_OK);
        BitReader truncated_data = bit_reader_create(encoded.data, encoded.size - 1);
        BitBuffer failed_data = bit_buffer_create();
        CHECK(huffman_tree_decode(&tree, &truncated_data, &failed_data) == HUFFMAN_ERR_TRUNCATED);
        CHECK(failed_data.data == NULL && failed_data.size == 0 && failed_data.capacity == 0);

        bit_buffer_destroy(&failed_data);
        bit_buffer_destroy(&encoded);
        bit_buffer_destroy(&stream);
        huffman_tree_destroy(&tree);
    }

    {
        const uint8_t input[] = {'a', 'a', 'a', 'a'};
        HuffmanTree tree = huffman_tree_create(input, (int)sizeof(input));
        const uint8_t unknown[] = {'a', 'b'};
        BitBuffer failed = bit_buffer_create();
        CHECK(huffman_tree_encode(&tree, unknown, 2, &failed) == HUFFMAN_ERR_UNKNOWN_SYMBOL);
        CHECK(failed.data == NULL && failed.size == 0 && failed.capacity == 0);
        bit_buffer_destroy(&failed);
        huffman_tree_destroy(&tree);
    }

    return 0;
}
