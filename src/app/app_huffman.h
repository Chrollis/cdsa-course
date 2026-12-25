#pragma once
#include <stdbool.h>
#include "app_ui.h"

typedef enum HuffmanStage {
    HUFFMAN_STAGE_MENU,
    HUFFMAN_STAGE_INPUT,
    HUFFMAN_STAGE_OUTPUT,
    HUFFMAN_STAGE_CONFIRM,
} HuffmanStage;

typedef struct AppHuffman {
    HuffmanStage stage;
    bool decompress;
    char input_path[APP_PATH_CAPACITY];
    char output_path[APP_PATH_CAPACITY];
    AppLog log;
} AppHuffman;

void app_huffman_draw(
    const AppHuffman* huffman, TermSize size, TermInput* input);
void app_huffman_submit(AppHuffman* huffman, TermInput* input);
bool app_huffman_cancel(AppHuffman* huffman);
