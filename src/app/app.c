#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "app.h"
#include "app_expr.h"
#include "app_huffman.h"
#include "app_map.h"
#include "app_ui.h"
#include "app_util.h"
#include "term.h"

typedef enum AppPage {
    APP_PAGE_MENU,
    APP_PAGE_EXPRESSION,
    APP_PAGE_HUFFMAN,
    APP_PAGE_MAP,
} AppPage;

typedef struct App {
    AppPage page;
    TermInput input;
    AppLog menu_log;
    AppExpression expression;
    AppHuffman huffman;
    AppMap map;
} App;

static void app_draw_main_menu(App* app, TermSize size) {
    TermStyle accent = app_style(TERM_ATTR_BOLD, 255, 196, 87);
    TermStyle text = app_style(0, 232, 232, 232);
    TermStyle muted = app_style(TERM_ATTR_DIM, 150, 160, 170);

    app_draw_frame_begin("CDSA Course");
    app_draw_text(size, 3, 4, "Workspaces", accent);
    app_draw_text(size, 5, 4, "1  Expression calculator", text);
    app_draw_text(size, 6, 4, "2  Huffman codec", text);
    app_draw_text(size, 7, 4, "3  Map pathfinder", text);
    app_draw_text(size, 9, 4, "q  Quit", muted);
    app_draw_log(size, &app->menu_log, 11);
    app_draw_prompt(size, NULL, APP_TONE_TEXT, &app->input);
    term_draw_end();
}

static void app_draw(App* app) {
    TermSize size = term_size();
    switch (app->page) {
        case APP_PAGE_EXPRESSION:
            app_expression_draw(&app->expression, size, &app->input);
            break;
        case APP_PAGE_HUFFMAN:
            app_huffman_draw(&app->huffman, size, &app->input);
            break;
        case APP_PAGE_MAP:
            app_map_draw(&app->map, size, &app->input);
            break;
        case APP_PAGE_MENU:
        default:
            app_draw_main_menu(app, size);
            break;
    }
}

static void app_submit_main(App* app, bool* running) {
    const char* text = app->input.text;
    app_log_clear(&app->menu_log);

    if (app_command_is(text, "q")) {
        *running = false;
    } else if (app_command_is(text, "1")) {
        app->page = APP_PAGE_EXPRESSION;
        term_input_clear(&app->input);
        return;
    } else if (app_command_is(text, "2")) {
        app->page = APP_PAGE_HUFFMAN;
        term_input_clear(&app->input);
        return;
    } else if (app_command_is(text, "3")) {
        app->page = APP_PAGE_MAP;
        app_map_enter(&app->map);
        term_input_clear(&app->input);
        return;
    } else if (text[0] != '\0') {
        app_log_add(&app->menu_log, APP_TONE_ERROR, "Unknown option: %s", text);
    }
    term_input_clear(&app->input);
}

static bool app_handle_cancel(App* app) {
    if (app->input.length > 0) {
        term_input_clear(&app->input);
        return false;
    }

    switch (app->page) {
        case APP_PAGE_MENU:
            return true;
        case APP_PAGE_EXPRESSION:
            app->page = APP_PAGE_MENU;
            return false;
        case APP_PAGE_HUFFMAN:
            if (app_huffman_cancel(&app->huffman)) app->page = APP_PAGE_MENU;
            term_input_clear(&app->input);
            return false;
        case APP_PAGE_MAP:
            if (app_map_cancel(&app->map)) app->page = APP_PAGE_MENU;
            term_input_clear(&app->input);
            return false;
        default:
            return false;
    }
}

static void app_init(App* app) {
    memset(app, 0, sizeof *app);
    app->page = APP_PAGE_MENU;
    app_map_init(&app->map);
    term_input_clear(&app->input);
}

static void app_destroy(App* app) {
    app_map_destroy(&app->map);
}

int app_run(void) {
    if (!term_init()) {
        fprintf(stderr, "error: stdin and stdout must be interactive terminals\n");
        return 1;
    }
    term_setup_signal();

    App app;
    app_init(&app);
    bool running = true;

    while (running && !term_is_quit()) {
        app_draw(&app);

        TermInputResult result = term_input_read(&app.input);
        if (result == TERM_INPUT_QUIT) break;
        if (result == TERM_INPUT_EDITING) continue;
        if (result == TERM_INPUT_CANCELLED) {
            if (app_handle_cancel(&app)) running = false;
            continue;
        }

        switch (app.page) {
            case APP_PAGE_MENU:
                app_submit_main(&app, &running);
                break;
            case APP_PAGE_EXPRESSION:
                app_expression_submit(&app.expression, &app.input);
                break;
            case APP_PAGE_HUFFMAN:
                app_huffman_submit(&app.huffman, &app.input);
                break;
            case APP_PAGE_MAP:
                app_map_submit(&app.map, term_size(), &app.input);
                break;
            default:
                break;
        }
    }

    app_destroy(&app);
    term_shutdown();
    return 0;
}
