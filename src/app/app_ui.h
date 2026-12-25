#pragma once
#include <stdint.h>
#include "term.h"

#define APP_LOG_CAPACITY 20
#define APP_LINE_CAPACITY 256
#define APP_PATH_CAPACITY TERM_INPUT_CAPACITY

typedef enum AppTone {
    APP_TONE_TEXT,
    APP_TONE_MUTED,
    APP_TONE_INFO,
    APP_TONE_SUCCESS,
    APP_TONE_WARNING,
    APP_TONE_ERROR,
} AppTone;

typedef struct AppLogLine {
    AppTone tone;
    char text[APP_LINE_CAPACITY];
} AppLogLine;

typedef struct AppLog {
    AppLogLine lines[APP_LOG_CAPACITY];
    int count;
} AppLog;

TermStyle app_style(uint32_t attrs, uint8_t r, uint8_t g, uint8_t b);
void app_log_clear(AppLog* log);
void app_log_add(AppLog* log, AppTone tone, const char* fmt, ...);

void app_draw_frame_begin(const char* title);
void app_draw_text(
    TermSize size, int row, int col, const char* text, TermStyle style);
void app_draw_log(TermSize size, const AppLog* log, int first_row);
void app_draw_prompt(
    TermSize size, const char* question, AppTone question_tone, TermInput* input);
