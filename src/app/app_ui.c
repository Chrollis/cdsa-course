#include "app_ui.h"
#include <stdarg.h>
#include <stdio.h>

TermStyle app_style(uint32_t attrs, uint8_t r, uint8_t g, uint8_t b) {
    TermStyle style = {0};
    style.attrs = attrs;
    style.fg.r = r;
    style.fg.g = g;
    style.fg.b = b;
    style.has_fg = true;
    return style;
}

static TermStyle app_tone_style(AppTone tone) {
    switch (tone) {
        case APP_TONE_MUTED:
            return app_style(TERM_ATTR_DIM, 150, 160, 170);
        case APP_TONE_INFO:
            return app_style(0, 122, 190, 230);
        case APP_TONE_SUCCESS:
            return app_style(TERM_ATTR_BOLD, 122, 209, 140);
        case APP_TONE_WARNING:
            return app_style(TERM_ATTR_BOLD, 255, 196, 87);
        case APP_TONE_ERROR:
            return app_style(TERM_ATTR_BOLD, 255, 110, 100);
        case APP_TONE_TEXT:
        default:
            return app_style(0, 232, 232, 232);
    }
}

void app_log_clear(AppLog* log) {
    log->count = 0;
}

void app_log_add(AppLog* log, AppTone tone, const char* fmt, ...) {
    if (log->count >= APP_LOG_CAPACITY) return;

    AppLogLine* line = &log->lines[log->count++];
    line->tone = tone;

    va_list args;
    va_start(args, fmt);
    vsnprintf(line->text, sizeof line->text, fmt, args);
    va_end(args);
}

static int app_prompt_row(TermSize size) {
    return size.rows >= 3 ? size.rows - 1 : 1;
}

static int app_status_row(TermSize size) {
    return size.rows >= 4 ? size.rows - 2 : 1;
}

static int app_input_col(TermSize size) {
    return size.cols >= 8 ? 5 : 2;
}

static int app_input_width(TermSize size) {
    int width = size.cols - app_input_col(size);
    return width > 0 ? width : 1;
}

void app_draw_frame_begin(const char* title) {
    TermStyle border = app_style(0, 98, 122, 146);
    term_draw_begin();
    term_draw_ui_frame(title, border);
}

void app_draw_text(
    TermSize size, int row, int col, const char* text, TermStyle style) {
    if (row < 1 || row > size.rows || col < 1 || col >= size.cols) return;
    term_draw_text_width(row, col, size.cols - col, text, style);
}

void app_draw_log(TermSize size, const AppLog* log, int first_row) {
    int last_row = size.rows >= 4 ? size.rows - 3 : size.rows;
    for (int i = 0; i < log->count && first_row + i <= last_row; ++i) {
        app_draw_text(
            size, first_row + i, 4, log->lines[i].text, app_tone_style(log->lines[i].tone));
    }
}

void app_draw_prompt(
    TermSize size, const char* question, AppTone question_tone, TermInput* input) {
    TermStyle accent = app_style(TERM_ATTR_BOLD, 255, 196, 87);
    TermStyle text = app_style(0, 232, 232, 232);
    TermStyle cursor = app_style(TERM_ATTR_BOLD | TERM_ATTR_REVERSE, 255, 196, 87);

    if (question != NULL && question[0] != '\0') {
        app_draw_text(size, app_status_row(size), 4, question, app_tone_style(question_tone));
    }
    app_draw_text(size, app_prompt_row(size), 3, ">", accent);
    term_draw_input(
        app_prompt_row(size), app_input_col(size), app_input_width(size), input, text, cursor);
}
