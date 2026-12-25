#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct TermColor {
    uint8_t r, g, b;
} TermColor;

typedef struct TermStyle {
    TermColor fg, bg;
    uint32_t attrs;
    bool has_fg, has_bg;
} TermStyle;

typedef enum TermAttr {
    TERM_ATTR_BOLD = 1u << 0,
    TERM_ATTR_DIM = 1u << 1,
    TERM_ATTR_ITALIC = 1u << 2,
    TERM_ATTR_UNDERLINE = 1u << 3,
    TERM_ATTR_BLINK = 1u << 4,
    TERM_ATTR_REVERSE = 1u << 5,
    TERM_ATTR_HIDDEN = 1u << 6,
    TERM_ATTR_STRIKETHROUGH = 1u << 7,
} TermAttr;

typedef struct TermSize {
    int rows, cols;
} TermSize;

typedef struct TermFpsController {
    double fps;
    double frame_time;
    double start_time;
    uint64_t frame_index;
} TermFpsController;

typedef enum TermKeyType {
    TERM_KEY_CHAR,
    TERM_KEY_ENTER,
    TERM_KEY_BACKSPACE,
    TERM_KEY_DELETE,
    TERM_KEY_LEFT,
    TERM_KEY_RIGHT,
    TERM_KEY_HOME,
    TERM_KEY_END,
    TERM_KEY_UP,
    TERM_KEY_DOWN,
    TERM_KEY_ESCAPE,
} TermKeyType;

typedef struct TermKey {
    TermKeyType type;
    char ch;
} TermKey;

#define TERM_INPUT_CAPACITY 512

typedef struct TermInput {
    char text[TERM_INPUT_CAPACITY];
    int length;
    int cursor;
    int view;
} TermInput;

typedef enum TermInputResult {
    TERM_INPUT_EDITING,
    TERM_INPUT_SUBMITTED,
    TERM_INPUT_CANCELLED,
    TERM_INPUT_QUIT,
} TermInputResult;

bool term_init(void);
void term_setup_signal(void);
void term_shutdown(void);
bool term_is_quit(void);

TermSize term_size(void);
void term_clear(void);
void term_move(int row, int col);
void term_set_style(TermStyle style);
void term_reset_style(void);
void term_flush(void);

double term_now(void);
void term_sleep_until(double deadline);
void term_fps_init(TermFpsController* c, double fps);
void term_fps_begin(TermFpsController* c);
void term_fps_end(TermFpsController* c);

void term_draw_begin(void);
void term_draw_end(void);
void term_draw_ui_frame(const char* title, TermStyle style);
void term_draw_text(int row, int col, const char* text, TermStyle style);
void term_draw_text_width(
    int row, int col, int width, const char* text, TermStyle style);

void term_input_clear(TermInput* input);
void term_input_set(TermInput* input, const char* text);
TermInputResult term_input_read(TermInput* input);
void term_draw_input(
    int row, int col, int width, TermInput* input, TermStyle text_style, TermStyle cursor_style);
