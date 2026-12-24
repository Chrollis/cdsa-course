#include "expr_lexer.h"
#include <assert.h>
#include <ctype.h>
#include <math.h>
#include <string.h>
#include "utils.h"

static bool expr_is_alpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static int expr_legal_len_in_radix(const char* input, int size, int start, int radix) {
    assert(input != NULL && size >= 0 && radix >= 2 && radix <= 36);
    assert(start >= 0 && start <= size);
    int i = start;
    while (i < size) {
        char c = input[i];
        if (c >= '0' && c <= '9') {
            if (c - '0' >= radix) break;
        } else if (c >= 'A' && c <= 'Z') {
            if (c - 'A' + 10 >= radix) break;
        } else if (c >= 'a' && c <= 'z') {
            if (c - 'a' + 10 >= radix) break;
        } else {
            break;
        }
        ++i;
    }
    return i - start;
}

static double expr_parse_in_radix(const char* token, int len, int radix) {
    assert(token != NULL && len > 0);
    assert(radix >= 2 && radix <= 36);

    double int_part = 0.0, frac_part = 0.0;
    double inv_radix = 1.0 / radix, scale = inv_radix;
    bool has_int = false, has_frac = false, met_point = false;

    for (int i = 0; i < len; ++i) {
        char c = token[i];
        if (c == '.') {
            assert(!met_point);
            met_point = true;
            continue;
        }

        int val = 0;
        if (c >= '0' && c <= '9') {
            val = c - '0';
        } else if (c >= 'A' && c <= 'Z') {
            val = c - 'A' + 10;
        } else if (c >= 'a' && c <= 'z') {
            val = c - 'a' + 10;
        } else {
            assert(false);
        }
        assert(val < radix);

        if (met_point) {
            has_frac = true;
            frac_part += scale * val;
            scale *= inv_radix;
        } else {
            has_int = true;
            int_part = int_part * radix + val;
        }
    }

    assert(has_int || has_frac);
    return int_part + frac_part;
}

static double expr_parse_decimal(const char* token, int len) {
    assert(token != NULL && len > 0);

    int exp_pos = -1;
    for (int i = 0; i < len; ++i) {
        if (token[i] == 'e' || token[i] == 'E') {
            exp_pos = i;
            break;
        }
    }

    if (exp_pos == -1) {
        return expr_parse_in_radix(token, len, 10);
    }

    double significand = expr_parse_in_radix(token, exp_pos, 10);
    int exp_sign = 1;
    int exp_start = exp_pos + 1;
    if (exp_start < len && (token[exp_start] == '+' || token[exp_start] == '-')) {
        if (token[exp_start] == '-') exp_sign = -1;
        exp_start += 1;
    }
    assert(exp_start < len);

    double exponent = expr_parse_in_radix(token + exp_start, len - exp_start, 10);
    return significand * pow(10.0, exp_sign * exponent);
}

static void expr_push_token(List* tokens, ExprTokenType type, ExprOpcode op, int start, int len, double value) {
    assert(tokens != NULL && tokens->elem_size == sizeof(ExprToken));
    ExprToken token = {
        .type = type,
        .op = op,
        .start = start,
        .len = len,
        .value = value,
    };
    list_push_back(tokens, &token);
}

static int expr_skip_space(const char* input, int size, int start) {
    assert(input != NULL && size >= 0);
    assert(start >= 0 && start <= size);
    while (start < size && isspace((uint8_t)input[start])) {
        start += 1;
    }
    return start;
}

static bool expr_constant_value(const char* token, int len, double* out) {
    if (len == 1 && my_strnicmp(token, "e", 1) == 0) {
        *out = 2.7182818284590;
        return true;
    }
    if (len == 2 && my_strnicmp(token, "pi", 2) == 0) {
        *out = 3.1415926535898;
        return true;
    }
    if (len == 3 && my_strnicmp(token, "phi", 3) == 0) {
        *out = 0.6180339887499;
        return true;
    }
    if (len == 3 && my_strnicmp(token, "inf", 3) == 0) {
        *out = INFINITY;
        return true;
    }
    return false;
}

typedef struct ExprFunctionName {
    const char* text;
    int len;
    ExprOpcode op;
} ExprFunctionName;

static const ExprFunctionName FUNCTIONS[] = {
    {"sin", 3, EXPR_OP_SIN},   {"cos", 3, EXPR_OP_COS},   {"tan", 3, EXPR_OP_TAN},     {"cot", 3, EXPR_OP_COT},
    {"sec", 3, EXPR_OP_SEC},   {"csc", 3, EXPR_OP_CSC},   {"asin", 4, EXPR_OP_ASIN},   {"acos", 4, EXPR_OP_ACOS},
    {"atan", 4, EXPR_OP_ATAN}, {"acot", 4, EXPR_OP_ACOT}, {"asec", 4, EXPR_OP_ASEC},   {"acsc", 4, EXPR_OP_ACSC},
    {"log", 3, EXPR_OP_LOG},   {"ln", 2, EXPR_OP_LN},     {"exp", 3, EXPR_OP_EXP},     {"sqrt", 4, EXPR_OP_SQRT},
    {"cbrt", 4, EXPR_OP_CBRT}, {"abs", 3, EXPR_OP_ABS},   {"floor", 5, EXPR_OP_FLOOR}, {"ceil", 4, EXPR_OP_CEIL},
};

static int expr_scan_identifier(const char* input, int size, int start, List* tokens, List* errors) {
    int end = start;
    while (end < size && expr_is_alpha(input[end])) {
        end += 1;
    }
    const int len = end - start;
    const char* text = input + start;

    double value = 0.0;
    if (expr_constant_value(text, len, &value)) {
        expr_push_token(tokens, EXPR_TOKEN_CONSTANT, EXPR_OP_PUSH, start, len, value);
        return end;
    }

    const int count = sizeof(FUNCTIONS) / sizeof(FUNCTIONS[0]);
    for (int i = 0; i < count; ++i) {
        if (FUNCTIONS[i].len == len && my_strnicmp(text, FUNCTIONS[i].text, len) == 0) {
            expr_push_token(tokens, EXPR_TOKEN_FUNCTION, FUNCTIONS[i].op, start, len, 0.0);
            return end;
        }
    }

    expr_push_error(errors, EXPR_ERROR_UNKNOWN_IDENTIFIER, start, len);
    return end;
}

static int expr_scan_radix(const char* input, int size, int start, List* tokens, List* errors, int radix) {
    const int int_len = expr_legal_len_in_radix(input, size, start + 2, radix);
    int point = 0;
    int fra_len = 0;

    if (start + 2 + int_len < size && input[start + 2 + int_len] == '.') {
        point = 1;
        fra_len = expr_legal_len_in_radix(input, size, start + int_len + 3, radix);
    }

    if (fra_len == 0 && int_len == 0) {
        const int len = 2 + point;
        expr_push_error(errors, EXPR_ERROR_INVALID_NUMBER, start, len);
        return start + len;
    }

    const int len = 2 + int_len + point + fra_len;
    const double value = expr_parse_in_radix(input + start + 2, len - 2, radix);
    expr_push_token(tokens, EXPR_TOKEN_NUM, EXPR_OP_PUSH, start, len, value);
    return start + len;
}

static int expr_scan_number(const char* input, int size, int start, List* tokens, List* errors) {
    if (input[start] == '0' && start + 1 < size) {
        const char next = input[start + 1];
        if (next == 'b' || next == 'B') {
            return expr_scan_radix(input, size, start, tokens, errors, 2);
        }
        if (next == 'o' || next == 'O') {
            return expr_scan_radix(input, size, start, tokens, errors, 8);
        }
        if (next == 'x' || next == 'X') {
            return expr_scan_radix(input, size, start, tokens, errors, 16);
        }
    }

    const int int_len = expr_legal_len_in_radix(input, size, start, 10);
    int point = 0;
    int fra_len = 0;
    if (start + int_len < size && input[start + int_len] == '.') {
        point = 1;
        fra_len = expr_legal_len_in_radix(input, size, start + int_len + 1, 10);
    }

    assert(int_len != 0 || fra_len != 0);
    const int exp_start = start + int_len + point + fra_len;
    int end = exp_start;
    if (exp_start < size && (input[exp_start] == 'e' || input[exp_start] == 'E')) {
        int signal = 1;
        if (exp_start + 1 < size && (input[exp_start + 1] == '+' || input[exp_start + 1] == '-')) {
            signal += 1;
        }
        const int exp_len = expr_legal_len_in_radix(input, size, exp_start + signal, 10);
        if (exp_len != 0) {
            end = exp_start + signal + exp_len;
        }
    }

    const int len = end - start;
    const double value = expr_parse_decimal(input + start, len);
    expr_push_token(tokens, EXPR_TOKEN_NUM, EXPR_OP_PUSH, start, len, value);
    return end;
}

static int expr_scan_bracket(const char* input, int size, int start, List* tokens) {
    (void)size;
    ExprTokenType type = EXPR_TOKEN_LPAREN;
    switch (input[start]) {
        case '(':
            type = EXPR_TOKEN_LPAREN;
            break;
        case ')':
            type = EXPR_TOKEN_RPAREN;
            break;
        case '[':
            type = EXPR_TOKEN_LBRACKET;
            break;
        case ']':
            type = EXPR_TOKEN_RBRACKET;
            break;
        case '{':
            type = EXPR_TOKEN_LBRACE;
            break;
        case '}':
            type = EXPR_TOKEN_RBRACE;
            break;
        default:
            assert(false);
            break;
    }
    expr_push_token(tokens, type, EXPR_OP_NONE, start, 1, 0.0);
    return start + 1;
}

static int expr_scan_operator(const char* input, int size, int start, List* tokens, List* errors) {
    const char c = input[start];
    const bool has_next = start + 1 < size;
    const char next = has_next ? input[start + 1] : '\0';

    ExprOpcode op = EXPR_OP_NONE;
    int len = 1;
    switch (c) {
        case '+':
            op = EXPR_OP_ADD;
            break;
        case '-':
            op = EXPR_OP_SUB;
            break;
        case '*':
            op = EXPR_OP_MUL;
            break;
        case '/':
            op = EXPR_OP_DIV;
            break;
        case '%':
            op = EXPR_OP_MOD;
            break;
        case '^':
            op = EXPR_OP_POW;
            break;
        case '=':
            op = EXPR_OP_EQ;
            if (next == '=') len = 2;
            break;
        case '<':
            op = next == '=' ? EXPR_OP_LE : EXPR_OP_LT;
            if (next == '=') len = 2;
            break;
        case '>':
            op = next == '=' ? EXPR_OP_GE : EXPR_OP_GT;
            if (next == '=') len = 2;
            break;
        case '!':
            if (next == '=') {
                op = EXPR_OP_NE;
                len = 2;
            } else {
                op = EXPR_OP_FACT;
            }
            break;
        default:
            expr_push_error(errors, EXPR_ERROR_INVALID_CHARACTER, start, 1);
            return start + 1;
    }

    expr_push_token(tokens, EXPR_TOKEN_OPERATOR, op, start, len, 0.0);
    return start + len;
}

List expr_tokenize(const char* input, int size, List* errors) {
    assert(input != NULL && size >= 0 && errors != NULL);

    List tokens = list_create(sizeof(ExprToken));
    int pos = 0;
    while (pos < size) {
        pos = expr_skip_space(input, size, pos);
        if (pos >= size) break;

        const char c = input[pos];
        if ((c >= '0' && c <= '9') || (c == '.' && pos + 1 < size && input[pos + 1] >= '0' && input[pos + 1] <= '9')) {
            pos = expr_scan_number(input, size, pos, &tokens, errors);
        } else if (expr_is_alpha(c)) {
            pos = expr_scan_identifier(input, size, pos, &tokens, errors);
        } else if (strchr("([{}])", c) != NULL) {
            pos = expr_scan_bracket(input, size, pos, &tokens);
        } else {
            pos = expr_scan_operator(input, size, pos, &tokens, errors);
        }
    }
    return tokens;
}
