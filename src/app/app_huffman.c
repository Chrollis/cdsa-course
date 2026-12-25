#include "app_huffman.h"
#include <inttypes.h>
#include <stdio.h>
#include "app_util.h"
#include "huffman_file.h"

static bool app_make_default_output(
    const char* input_path, bool decompress, char* out, size_t capacity) {
    int written = snprintf(out, capacity, "%s%s", input_path, decompress ? ".out" : ".huff");
    return written >= 0 && (size_t)written < capacity;
}

static void app_huffman_execute(AppHuffman* huffman) {
    HuffmanFileReport report = {0};

    HuffmanFileStatus status;
    if (huffman->decompress) {
        status = huffman_file_decompress(huffman->input_path, huffman->output_path, &report);
    } else {
        status = huffman_file_compress(huffman->input_path, huffman->output_path, &report);
    }

    app_log_clear(&huffman->log);
    if (status != HUFFMAN_FILE_OK) {
        app_log_add(
            &huffman->log, APP_TONE_ERROR, "%s failed: %s",
            huffman->decompress ? "Decompression" : "Compression",
            huffman_file_status_text(status));
        huffman->stage = HUFFMAN_STAGE_MENU;
        return;
    }

    if (huffman->decompress) {
        app_log_add(
            &huffman->log, APP_TONE_SUCCESS, "Decoded %" PRIu64 " -> %" PRIu64 " bytes",
            report.input_bytes, report.output_bytes);
    } else {
        app_log_add(
            &huffman->log, APP_TONE_SUCCESS, "Compressed %" PRIu64 " -> %" PRIu64 " bytes",
            report.input_bytes, report.output_bytes);
        if (report.input_bytes > 0) {
            double ratio = 100.0 * (double)report.output_bytes / (double)report.input_bytes;
            double saved = 100.0 - ratio;
            app_log_add(
                &huffman->log, APP_TONE_INFO, "output/input: %.2f%%  saved: %.2f%%", ratio, saved);
        } else {
            app_log_add(&huffman->log, APP_TONE_INFO, "output/input ratio: n/a for empty input");
        }
    }

    app_log_add(&huffman->log, APP_TONE_MUTED, "Wrote %s", huffman->output_path);
    huffman->stage = HUFFMAN_STAGE_MENU;
}

static const char* app_huffman_mode_title(const AppHuffman* huffman) {
    return huffman->decompress ? "Decompress file" : "Compress file";
}

static void app_huffman_start_operation(
    AppHuffman* huffman, bool decompress, TermInput* input) {
    huffman->decompress = decompress;
    huffman->stage = HUFFMAN_STAGE_INPUT;
    huffman->input_path[0] = '\0';
    huffman->output_path[0] = '\0';
    app_log_clear(&huffman->log);
    term_input_clear(input);
}

void app_huffman_draw(
    const AppHuffman* huffman, TermSize size, TermInput* input) {
    TermStyle accent = app_style(TERM_ATTR_BOLD, 255, 196, 87);
    TermStyle text = app_style(0, 232, 232, 232);
    TermStyle muted = app_style(TERM_ATTR_DIM, 150, 160, 170);

    app_draw_frame_begin("Huffman");

    if (huffman->stage == HUFFMAN_STAGE_MENU) {
        app_draw_text(size, 3, 4, "Huffman file codec", accent);
        app_draw_text(size, 5, 4, "1  Compress file", text);
        app_draw_text(size, 6, 4, "2  Decompress file", text);
        app_draw_log(size, &huffman->log, 8);
        app_draw_prompt(size, NULL, APP_TONE_TEXT, input);
    } else if (huffman->stage == HUFFMAN_STAGE_INPUT) {
        app_draw_text(size, 3, 4, app_huffman_mode_title(huffman), accent);
        app_draw_log(size, &huffman->log, 7);
        app_draw_prompt(size, "Input file path", APP_TONE_INFO, input);
    } else {
        app_draw_text(size, 3, 4, app_huffman_mode_title(huffman), accent);
        app_draw_text(size, 4, 4, "Input:", muted);
        app_draw_text(size, 4, 12, huffman->input_path, text);
        app_draw_text(size, 5, 4, "Output:", muted);
        app_draw_text(size, 5, 12, huffman->output_path, text);
        app_draw_log(size, &huffman->log, 7);
        const char* question = huffman->stage == HUFFMAN_STAGE_CONFIRM
            ? "Output exists; type y to overwrite"
            : "Output file path";
        app_draw_prompt(
            size, question,
            huffman->stage == HUFFMAN_STAGE_CONFIRM ? APP_TONE_WARNING : APP_TONE_INFO,
            input);
    }
    term_draw_end();
}

void app_huffman_submit(AppHuffman* huffman, TermInput* input) {
    const char* text = input->text;

    switch (huffman->stage) {
        case HUFFMAN_STAGE_MENU:
            if (app_command_is(text, "1")) {
                app_huffman_start_operation(huffman, false, input);
            } else if (app_command_is(text, "2")) {
                app_huffman_start_operation(huffman, true, input);
            } else {
                app_log_clear(&huffman->log);
                if (text[0] != '\0') {
                    app_log_add(&huffman->log, APP_TONE_ERROR, "Unknown option: %s", text);
                }
                term_input_clear(input);
            }
            break;
        case HUFFMAN_STAGE_INPUT:
            if (text[0] == '\0') {
                huffman->stage = HUFFMAN_STAGE_MENU;
                term_input_clear(input);
            } else if (!app_copy_string(
                           huffman->input_path, sizeof huffman->input_path, text)) {
                app_log_clear(&huffman->log);
                app_log_add(&huffman->log, APP_TONE_ERROR, "Input path is too long.");
                term_input_clear(input);
            } else if (!app_make_default_output(
                           huffman->input_path, huffman->decompress, huffman->output_path,
                           sizeof huffman->output_path)) {
                app_log_clear(&huffman->log);
                app_log_add(&huffman->log, APP_TONE_ERROR, "Default output path is too long.");
                term_input_clear(input);
            } else {
                huffman->stage = HUFFMAN_STAGE_OUTPUT;
                term_input_set(input, huffman->output_path);
            }
            break;
        case HUFFMAN_STAGE_OUTPUT:
            if (text[0] == '\0') {
                huffman->stage = HUFFMAN_STAGE_INPUT;
                term_input_set(input, huffman->input_path);
            } else if (!app_copy_string(
                           huffman->output_path, sizeof huffman->output_path, text)) {
                app_log_clear(&huffman->log);
                app_log_add(&huffman->log, APP_TONE_ERROR, "Output path is too long.");
                term_input_clear(input);
            } else if (app_file_exists(huffman->output_path)) {
                huffman->stage = HUFFMAN_STAGE_CONFIRM;
                term_input_clear(input);
            } else {
                app_huffman_execute(huffman);
                term_input_clear(input);
            }
            break;
        case HUFFMAN_STAGE_CONFIRM:
            if (app_command_is(text, "y") || app_command_is(text, "yes")) {
                app_huffman_execute(huffman);
            } else {
                huffman->stage = HUFFMAN_STAGE_MENU;
                app_log_clear(&huffman->log);
                app_log_add(&huffman->log, APP_TONE_MUTED, "Cancelled.");
            }
            term_input_clear(input);
            break;
        default:
            term_input_clear(input);
            break;
    }
}

bool app_huffman_cancel(AppHuffman* huffman) {
    if (huffman->stage == HUFFMAN_STAGE_MENU) return true;
    huffman->stage = HUFFMAN_STAGE_MENU;
    app_log_clear(&huffman->log);
    return false;
}
