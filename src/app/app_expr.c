#include "app_expr.h"
#include <math.h>
#include <string.h>
#include "expr_lexer.h"
#include "expr_parser.h"
#include "expr_solver.h"

static const char* app_expr_error_text(ExprErrorCode code) {
    switch (code) {
        case EXPR_ERROR_INVALID_CHARACTER:
            return "invalid character";
        case EXPR_ERROR_INVALID_NUMBER:
            return "invalid number";
        case EXPR_ERROR_UNKNOWN_IDENTIFIER:
            return "unknown identifier";
        case EXPR_ERROR_UNEXPECTED_TOKEN:
            return "unexpected token";
        case EXPR_ERROR_UNMATCHED_BRACKET:
            return "unmatched bracket";
        case EXPR_ERROR_MISSING_OPERAND:
            return "missing operand";
        case EXPR_ERROR_TRAILING_OPERATOR:
            return "trailing operator";
        case EXPR_ERROR_INVALID_FUNCTION_CALL:
            return "invalid function call";
        case EXPR_ERROR_TOO_DEEP:
            return "expression is nested too deeply";
        case EXPR_ERROR_NONE:
        default:
            return "expression error";
    }
}

static void app_evaluate_expression(const char* text, AppLog* log) {
    app_log_clear(log);
    app_log_add(log, APP_TONE_MUTED, "> %s", text);

    const int size = (int)strlen(text);
    List errors = list_create(sizeof(ExprError));
    List tokens = expr_tokenize(text, size, &errors);
    List program = expr_parse(&tokens, &errors);

    if (!list_empty(&errors)) {
        for (ListNode* node = errors.head->next; node != NULL; node = node->next) {
            const ExprError* error = (const ExprError*)node->val;
            char near[24] = {0};
            if (error->len > 0 && error->start >= 0 && error->start < size) {
                int shown = error->len < 20 ? error->len : 20;
                if (error->start + shown > size) shown = size - error->start;
                for (int i = 0; i < shown; ++i) {
                    unsigned char ch = (unsigned char)text[error->start + i];
                    near[i] = ch >= 0x20 && ch != 0x7f ? (char)ch : ' ';
                }
                near[shown] = '\0';
            }

            if (near[0] != '\0') {
                app_log_add(
                    log, APP_TONE_ERROR, "col %d: %s near '%s'", error->start + 1,
                    app_expr_error_text(error->code), near);
            } else {
                app_log_add(
                    log, APP_TONE_ERROR, "col %d: %s", error->start + 1,
                    app_expr_error_text(error->code));
            }
        }
    } else if (!list_empty(&program)) {
        double value = expr_solve(&program);
        AppTone tone = isfinite(value) ? APP_TONE_SUCCESS : APP_TONE_WARNING;
        app_log_add(log, tone, "= %.15g", value);
    } else {
        app_log_add(log, APP_TONE_ERROR, "expression produced no instructions");
    }

    list_destroy(&program);
    list_destroy(&tokens);
    list_destroy(&errors);
}

void app_expression_draw(
    const AppExpression* expression, TermSize size, TermInput* input) {
    TermStyle accent = app_style(TERM_ATTR_BOLD, 255, 196, 87);

    app_draw_frame_begin("Expression");
    app_draw_text(size, 3, 4, "Expression evaluator", accent);
    app_draw_log(size, &expression->log, 5);
    app_draw_prompt(size, NULL, APP_TONE_TEXT, input);
    term_draw_end();
}

void app_expression_submit(AppExpression* expression, TermInput* input) {
    if (input->text[0] != '\0') {
        app_evaluate_expression(input->text, &expression->log);
    }
    term_input_clear(input);
}
