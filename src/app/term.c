#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "term.h"
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <conio.h>
#include <io.h>
#include <windows.h>
#else
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#endif

static bool g_active = false;

#ifdef _WIN32
static HANDLE g_out, g_in;
static DWORD g_saved_out_mode;
static DWORD g_saved_in_mode;
static UINT g_saved_out_cp;
static UINT g_saved_in_cp;

static volatile LONG g_quit = 0;
static BOOL WINAPI ctrl_handler(DWORD type) {
    switch (type) {
        case CTRL_C_EVENT:
        case CTRL_BREAK_EVENT:
        case CTRL_CLOSE_EVENT:
            InterlockedExchange(&g_quit, 1);
            return TRUE;
        default:
            return FALSE;
    }
}
#else
static volatile sig_atomic_t g_quit = 0;
static struct termios g_saved_termios;
static void on_signal(int sig) {
    (void)sig;
    g_quit = 1;
}

#endif

static void term_restore_platform(void) {
#ifdef _WIN32
    SetConsoleMode(g_out, g_saved_out_mode);
    SetConsoleMode(g_in, g_saved_in_mode);
    SetConsoleOutputCP(g_saved_out_cp);
    SetConsoleCP(g_saved_in_cp);
#else
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_saved_termios);
#endif
}

bool term_init(void) {
#ifdef _WIN32
    if (!_isatty(_fileno(stdin)) || !_isatty(_fileno(stdout))) return false;
    g_out = GetStdHandle(STD_OUTPUT_HANDLE);
    g_in = GetStdHandle(STD_INPUT_HANDLE);
    if (!GetConsoleMode(g_out, &g_saved_out_mode)) return false;
    if (!GetConsoleMode(g_in, &g_saved_in_mode)) return false;

    g_saved_out_cp = GetConsoleOutputCP();
    g_saved_in_cp = GetConsoleCP();
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    DWORD mode = g_saved_out_mode | ENABLE_PROCESSED_OUTPUT;
#ifdef ENABLE_VIRTUAL_TERMINAL_PROCESSING
    mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
#endif
    if (!SetConsoleMode(g_out, mode)) {
        term_restore_platform();
        return false;
    }

    DWORD input_mode = g_saved_in_mode;
    input_mode &= ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT);
#ifdef ENABLE_QUICK_EDIT_MODE
    input_mode &= ~ENABLE_QUICK_EDIT_MODE;
    input_mode |= ENABLE_EXTENDED_FLAGS;
#endif
    if (!SetConsoleMode(g_in, input_mode)) {
        term_restore_platform();
        return false;
    }
#else
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) return false;
    if (tcgetattr(STDIN_FILENO, &g_saved_termios) != 0) return false;

    struct termios input_mode = g_saved_termios;
    input_mode.c_lflag &= (tcflag_t) ~(ECHO | ICANON | IEXTEN);
    input_mode.c_iflag &= (tcflag_t) ~(IXON | ICRNL);
    input_mode.c_cc[VMIN] = 1;
    input_mode.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &input_mode) != 0) return false;
#endif

    fputs("\033[?1049h\033[?25l\033[2J\033[H", stdout);
    fflush(stdout);
    g_active = true;
    atexit(term_shutdown);
    return true;
}

void term_setup_signal(void) {
#ifdef _WIN32
    SetConsoleCtrlHandler(ctrl_handler, TRUE);
#else
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGHUP, &sa, NULL);
#endif
}

void term_shutdown(void) {
    if (!g_active) return;

    fputs("\033[0m\033[?25h\033[?1049l", stdout);
    fflush(stdout);

    term_restore_platform();
    g_active = false;
}

bool term_is_quit(void) {
#ifdef _WIN32
    return (bool)g_quit;
#else
    return (bool)g_quit;
#endif
}

TermSize term_size(void) {
    TermSize size = {24, 80};
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
        size.cols = info.srWindow.Right - info.srWindow.Left + 1;
        size.rows = info.srWindow.Bottom - info.srWindow.Top + 1;
    }
#else
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0) {
        size.cols = ws.ws_col;
        size.rows = ws.ws_row;
    }
#endif
    return size;
}

void term_move(int row, int col) {
    char buf[128];
    int n = snprintf(buf, sizeof buf, "\033[%d;%dH", row, col);
    fwrite(buf, 1, (size_t)n, stdout);
}

void term_clear(void) {
    fputs("\033[2J\033[H", stdout);
}

void term_set_style(TermStyle style) {
    char buf[128];
    int n = snprintf(buf, sizeof buf, "\033[0");

    if (style.attrs & TERM_ATTR_BOLD) n += snprintf(buf + n, sizeof buf - n, ";1");
    if (style.attrs & TERM_ATTR_DIM) n += snprintf(buf + n, sizeof buf - n, ";2");
    if (style.attrs & TERM_ATTR_ITALIC) n += snprintf(buf + n, sizeof buf - n, ";3");
    if (style.attrs & TERM_ATTR_UNDERLINE) n += snprintf(buf + n, sizeof buf - n, ";4");
    if (style.attrs & TERM_ATTR_BLINK) n += snprintf(buf + n, sizeof buf - n, ";5");
    if (style.attrs & TERM_ATTR_REVERSE) n += snprintf(buf + n, sizeof buf - n, ";7");
    if (style.attrs & TERM_ATTR_HIDDEN) n += snprintf(buf + n, sizeof buf - n, ";8");
    if (style.attrs & TERM_ATTR_STRIKETHROUGH) n += snprintf(buf + n, sizeof buf - n, ";9");

    if (style.has_fg) {
        n += snprintf(
            buf + n, sizeof buf - n, ";38;2;%u;%u;%u", (unsigned)style.fg.r, (unsigned)style.fg.g,
            (unsigned)style.fg.b);
    }
    if (style.has_bg) {
        n += snprintf(
            buf + n, sizeof buf - n, ";48;2;%u;%u;%u", (unsigned)style.bg.r, (unsigned)style.bg.g,
            (unsigned)style.bg.b);
    }

    n += snprintf(buf + n, sizeof buf - n, "m");

    fwrite(buf, 1, (size_t)n, stdout);
}

void term_reset_style(void) {
    fputs("\033[0m", stdout);
}

void term_flush(void) {
    fflush(stdout);
}

double term_now(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq = {0};
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
#endif
}

void term_sleep_until(double deadline) {
#ifdef _WIN32
    double now = term_now();
    double rem = deadline - now;
    if (rem <= 0) return;
    unsigned ms = (unsigned)(rem * 1e3);
    if (ms > 0) Sleep(ms);
    while (term_now() < deadline) {
        _mm_pause();
    }
#else
    struct timespec ts;
    ts.tv_sec(time_t) deadline;
    ts.tv_nsec = (long)((deadline - (double)ts.tv_sec) * 1e9);
    while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL) == EINTR);
#endif
}

void term_fps_init(TermFpsController* c, double fps) {
    c->fps = fps;
    c->frame_time = 1.0 / fps;
    c->start_time = term_now();
    c->frame_index = 0;
}

void term_fps_begin(TermFpsController* c) {
    double target = c->start_time + (double)c->frame_index * c->frame_time;
    term_sleep_until(target);
}

void term_fps_end(TermFpsController* c) {
    c->frame_index += 1;
}

static TermSize g_ts = {24, 80};

typedef struct TermCell {
    char ch;
    TermStyle style;
} TermCell;

/*
 * A fixed 10 MiB cell arena keeps frame ownership trivial: no allocation,
 * no failure path while resizing, and oversized terminals simply do not draw.
 */
#define TERM_FRAME_BUFFER_BYTES (10u * 1024u * 1024u)
static TermCell g_frame_buffer[TERM_FRAME_BUFFER_BYTES / sizeof(TermCell)];
static size_t g_frame_cell_count;

static bool term_color_equal(TermColor lhs, TermColor rhs) {
    return lhs.r == rhs.r && lhs.g == rhs.g && lhs.b == rhs.b;
}

static bool term_style_equal(TermStyle lhs, TermStyle rhs) {
    if (lhs.attrs != rhs.attrs || lhs.has_fg != rhs.has_fg || lhs.has_bg != rhs.has_bg) {
        return false;
    }
    if (lhs.has_fg && !term_color_equal(lhs.fg, rhs.fg)) return false;
    if (lhs.has_bg && !term_color_equal(lhs.bg, rhs.bg)) return false;
    return true;
}

static void term_frame_clear_cells(void) {
    TermStyle style = {0};
    for (size_t i = 0; i < g_frame_cell_count; ++i) {
        g_frame_buffer[i].ch = ' ';
        g_frame_buffer[i].style = style;
    }
}

void term_draw_begin(void) {
    TermSize ts = term_size();
    g_ts = ts;
    g_frame_cell_count = 0;

    if (ts.rows <= 0 || ts.cols <= 0) return;
    size_t cells = (size_t)ts.rows * (size_t)ts.cols;
    if (cells > TERM_FRAME_BUFFER_BYTES / sizeof(TermCell)) return;

    g_frame_cell_count = cells;
    term_frame_clear_cells();
}

void term_draw_end(void) {
    if (g_frame_cell_count == 0) return;

    TermStyle active = {0};
    bool has_active = false;

    for (int row = 0; row < g_ts.rows; ++row) {
        term_move(row + 1, 1);
        for (int col = 0; col < g_ts.cols; ++col) {
            const TermCell* cell = &g_frame_buffer[(size_t)row * (size_t)g_ts.cols + (size_t)col];
            if (!has_active || !term_style_equal(active, cell->style)) {
                term_set_style(cell->style);
                active = cell->style;
                has_active = true;
            }
            fputc(cell->ch != '\0' ? cell->ch : ' ', stdout);
        }
    }
    term_reset_style();
    term_flush();
}

/* Title is measured in single-column characters; ASCII is expected. */
void term_draw_ui_frame(const char* title, TermStyle style) {
    if (g_frame_cell_count == 0) return;

    term_frame_clear_cells();

    if (g_ts.rows < 2 || g_ts.cols < 2) {
        if (title != NULL && title[0] != '\0') {
            size_t len = strlen(title);
            if (len > (size_t)g_ts.cols) len = (size_t)g_ts.cols;
            for (size_t i = 0; i < len; ++i) {
                g_frame_buffer[i].ch = title[i];
                g_frame_buffer[i].style = style;
            }
        }
        return;
    }

    const int rows = g_ts.rows;
    const int cols = g_ts.cols;
    const int last_row = rows - 1;
    const int last_col = cols - 1;
    const int top_offset = 0;
    const int bottom_offset = last_row * cols;

    for (int col = 1; col < last_col; ++col) {
        g_frame_buffer[top_offset + col].ch = '-';
        g_frame_buffer[top_offset + col].style = style;
        g_frame_buffer[bottom_offset + col].ch = '-';
        g_frame_buffer[bottom_offset + col].style = style;
    }
    for (int row = 1; row < last_row; ++row) {
        g_frame_buffer[row * cols].ch = '|';
        g_frame_buffer[row * cols].style = style;
        g_frame_buffer[row * cols + last_col].ch = '|';
        g_frame_buffer[row * cols + last_col].style = style;
    }

    g_frame_buffer[top_offset].ch = '+';
    g_frame_buffer[top_offset].style = style;
    g_frame_buffer[top_offset + last_col].ch = '+';
    g_frame_buffer[top_offset + last_col].style = style;
    g_frame_buffer[bottom_offset].ch = '+';
    g_frame_buffer[bottom_offset].style = style;
    g_frame_buffer[bottom_offset + last_col].ch = '+';
    g_frame_buffer[bottom_offset + last_col].style = style;

    const int interior = cols - 2;
    if (interior >= 3 && title != NULL && title[0] != '\0') {
        size_t title_len = strlen(title);
        const size_t max_title_len = (size_t)(interior - 2);
        if (title_len > max_title_len) title_len = max_title_len;

        int text_len = (int)title_len + 2;
        int start = 1 + (interior - text_len) / 2;
        g_frame_buffer[start].ch = ' ';
        g_frame_buffer[start].style = style;
        for (size_t i = 0; i < title_len; ++i) {
            char c = title[i];
            g_frame_buffer[start + 1 + (int)i].ch =
                (c == '\r' || c == '\n') ? ' ' : c;
            g_frame_buffer[start + 1 + (int)i].style = style;
        }
        g_frame_buffer[start + 1 + (int)title_len].ch = ' ';
        g_frame_buffer[start + 1 + (int)title_len].style = style;
    }
}

void term_draw_text(int row, int col, const char* text, TermStyle style) {
    if (g_frame_cell_count == 0 || text == NULL) return;
    term_draw_text_width(row, col, g_ts.cols - col + 1, text, style);
}

void term_draw_text_width(
    int row, int col, int width, const char* text, TermStyle style) {
    if (g_frame_cell_count == 0 || text == NULL || width <= 0) return;

    int x = col - 1;
    const int y = row - 1;
    if (y < 0 || y >= g_ts.rows || x >= g_ts.cols) return;

    for (int i = 0; *text != '\0' && i < width && x < g_ts.cols; ++text, ++x, ++i) {
        if (x < 0) continue;

        unsigned char ch = (unsigned char)*text;
        if (ch < 0x20 || ch == 0x7f) ch = ' ';

        TermCell* cell = &g_frame_buffer[(size_t)y * (size_t)g_ts.cols + (size_t)x];
        cell->ch = (char)ch;
        cell->style = style;
    }
}

static bool term_read_key(TermKey* out) {
    *out = (TermKey){0};

#ifdef _WIN32
    for (;;) {
        if (term_is_quit()) return false;
        int ch = _getch();
        if (ch == EOF) return false;
        if (ch == 3) {
            g_quit = 1;
            return false;
        }

        if (ch == 0 || ch == 0xe0) {
            int ext = _getch();
            switch (ext) {
                case 71:
                    out->type = TERM_KEY_HOME;
                    return true;
                case 72:
                    out->type = TERM_KEY_UP;
                    return true;
                case 75:
                    out->type = TERM_KEY_LEFT;
                    return true;
                case 77:
                    out->type = TERM_KEY_RIGHT;
                    return true;
                case 79:
                    out->type = TERM_KEY_END;
                    return true;
                case 80:
                    out->type = TERM_KEY_DOWN;
                    return true;
                case 83:
                    out->type = TERM_KEY_DELETE;
                    return true;
                default:
                    continue;
            }
        }

        if (ch == '\r' || ch == '\n') {
            out->type = TERM_KEY_ENTER;
            return true;
        }
        if (ch == 8 || ch == 127) {
            out->type = TERM_KEY_BACKSPACE;
            return true;
        }
        if (ch == 27) {
            out->type = TERM_KEY_ESCAPE;
            return true;
        }
        if (ch >= 32 && ch <= 255) {
            out->type = TERM_KEY_CHAR;
            out->ch = (char)ch;
            return true;
        }
    }
#else
    for (;;) {
        if (g_quit) return false;

        unsigned char ch = 0;
        ssize_t read_count;
        do {
            read_count = read(STDIN_FILENO, &ch, 1);
        } while (read_count < 0 && errno == EINTR && !g_quit);
        if (g_quit || read_count <= 0) return false;

        if (ch == '\r' || ch == '\n') {
            out->type = TERM_KEY_ENTER;
            return true;
        }
        if (ch == 127 || ch == 8) {
            out->type = TERM_KEY_BACKSPACE;
            return true;
        }
        if (ch != 27) {
            if (ch < 32) continue;
            out->type = TERM_KEY_CHAR;
            out->ch = (char)ch;
            return true;
        }

        struct pollfd pfd = {STDIN_FILENO, POLLIN, 0};
        int ready = poll(&pfd, 1, 25);
        if (ready <= 0 || (pfd.revents & POLLIN) == 0) {
            out->type = TERM_KEY_ESCAPE;
            return true;
        }

        unsigned char second = 0;
        if (read(STDIN_FILENO, &second, 1) != 1) {
            out->type = TERM_KEY_ESCAPE;
            return true;
        }
        if (second != '[' && second != 'O') {
            out->type = TERM_KEY_ESCAPE;
            return true;
        }

        unsigned char third = 0;
        if (read(STDIN_FILENO, &third, 1) != 1) {
            out->type = TERM_KEY_ESCAPE;
            return true;
        }
        switch (third) {
            case 'A':
                out->type = TERM_KEY_UP;
                return true;
            case 'B':
                out->type = TERM_KEY_DOWN;
                return true;
            case 'C':
                out->type = TERM_KEY_RIGHT;
                return true;
            case 'D':
                out->type = TERM_KEY_LEFT;
                return true;
            case 'H':
                out->type = TERM_KEY_HOME;
                return true;
            case 'F':
                out->type = TERM_KEY_END;
                return true;
            default:
                break;
        }

        int param = third >= '0' && third <= '9' ? third - '0' : -1;
        while (param >= 0) {
            unsigned char next = 0;
            if (read(STDIN_FILENO, &next, 1) != 1) break;
            if (next == '~') {
                if (param == 1 || param == 7) out->type = TERM_KEY_HOME;
                else if (param == 4 || param == 8) out->type = TERM_KEY_END;
                else if (param == 3) out->type = TERM_KEY_DELETE;
                else out->type = TERM_KEY_ESCAPE;
                return true;
            }
            if (next >= '0' && next <= '9') {
                param = param * 10 + next - '0';
            } else {
                param = -1;
            }
        }
        out->type = TERM_KEY_ESCAPE;
        return true;
    }
#endif
}

void term_input_clear(TermInput* input) {
    if (input == NULL) return;
    input->text[0] = '\0';
    input->length = 0;
    input->cursor = 0;
    input->view = 0;
}

void term_input_set(TermInput* input, const char* text) {
    term_input_clear(input);
    if (input == NULL || text == NULL) return;

    size_t len = strlen(text);
    if (len >= TERM_INPUT_CAPACITY) len = TERM_INPUT_CAPACITY - 1;
    memcpy(input->text, text, len);
    input->text[len] = '\0';
    input->length = (int)len;
    input->cursor = (int)len;
}

TermInputResult term_input_read(TermInput* input) {
    if (input == NULL) return TERM_INPUT_QUIT;

    TermKey key;
    if (!term_read_key(&key)) return TERM_INPUT_QUIT;

    switch (key.type) {
        case TERM_KEY_CHAR:
            if (input->length < TERM_INPUT_CAPACITY - 1) {
                memmove(
                    input->text + input->cursor + 1,
                    input->text + input->cursor,
                    (size_t)(input->length - input->cursor + 1));
                input->text[input->cursor] = key.ch;
                input->cursor += 1;
                input->length += 1;
            }
            return TERM_INPUT_EDITING;
        case TERM_KEY_BACKSPACE:
            if (input->cursor > 0) {
                memmove(
                    input->text + input->cursor - 1,
                    input->text + input->cursor,
                    (size_t)(input->length - input->cursor + 1));
                input->cursor -= 1;
                input->length -= 1;
            }
            return TERM_INPUT_EDITING;
        case TERM_KEY_DELETE:
            if (input->cursor < input->length) {
                memmove(
                    input->text + input->cursor,
                    input->text + input->cursor + 1,
                    (size_t)(input->length - input->cursor));
                input->length -= 1;
            }
            return TERM_INPUT_EDITING;
        case TERM_KEY_LEFT:
            if (input->cursor > 0) input->cursor -= 1;
            return TERM_INPUT_EDITING;
        case TERM_KEY_RIGHT:
            if (input->cursor < input->length) input->cursor += 1;
            return TERM_INPUT_EDITING;
        case TERM_KEY_HOME:
            input->cursor = 0;
            return TERM_INPUT_EDITING;
        case TERM_KEY_END:
            input->cursor = input->length;
            return TERM_INPUT_EDITING;
        case TERM_KEY_ENTER:
            return TERM_INPUT_SUBMITTED;
        case TERM_KEY_ESCAPE:
            return TERM_INPUT_CANCELLED;
        case TERM_KEY_UP:
        case TERM_KEY_DOWN:
        default:
            return TERM_INPUT_EDITING;
    }
}

void term_draw_input(
    int row, int col, int width, TermInput* input, TermStyle text_style, TermStyle cursor_style) {
    if (g_frame_cell_count == 0 || input == NULL || width <= 0) return;
    if (row <= 0 || row > g_ts.rows || col <= 0 || col > g_ts.cols) return;

    if (input->cursor < 0) input->cursor = 0;
    if (input->cursor > input->length) input->cursor = input->length;

    if (input->view < 0) input->view = 0;
    if (input->cursor < input->view) input->view = input->cursor;
    if (input->cursor >= input->view + width) {
        input->view = input->cursor - width + 1;
    }
    if (input->view > input->length) input->view = input->length;

    int y = row - 1;
    for (int i = 0; i < width && col - 1 + i < g_ts.cols; ++i) {
        int index = input->view + i;
        char ch = ' ';
        if (index < input->length) {
            unsigned char raw = (unsigned char)input->text[index];
            ch = raw >= 0x20 && raw != 0x7f ? (char)raw : ' ';
        }

        TermCell* cell = &g_frame_buffer[(size_t)y * (size_t)g_ts.cols + (size_t)(col - 1 + i)];
        cell->ch = ch;
        cell->style = index == input->cursor ? cursor_style : text_style;
    }
}
