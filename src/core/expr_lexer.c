#include "expr_lexer.h"
#include <assert.h>
#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "utils.h"

// Count characters that are valid digits in radix (both letter cases).
static int expr_lexeme_legal_len_in_radix(const char* input, int size, int start, int radix) {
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

// Decimal syntax: digits[.digits] or .digits, followed by an optional exponent.
// A complete exponent (e/E, optional sign, at least one digit) has priority.
// If e/E does not start a complete exponent, stop before it and leave it for
// the next lexeme, so "2E+PI" becomes 2, E, +, PI for implicit multiplication.
static int expr_lexeme_scan_decimal(const char* input, int size, int start, ExprLexeme* out) {
    assert(input != NULL && size >= 0 && out != NULL);
    assert(start >= 0 && start < size);
    int int_len = expr_lexeme_legal_len_in_radix(input, size, start, 10);
    int point = 0;
    int fra_len = 0, exp_len = 0;
    if (start + int_len < size) {
        if (input[start + int_len] == '.') {
            point = 1;
            fra_len = expr_lexeme_legal_len_in_radix(input, size, start + int_len + 1, 10);
        }
    }

    assert(int_len != 0 || fra_len != 0);
    int exp_start = start + int_len + point + fra_len;
    int exp_signal = 0;
    if (exp_start < size) {
        if (input[exp_start] == 'e' || input[exp_start] == 'E') {
            exp_signal += 1;
            if (exp_start + 1 < size) {
                if (input[exp_start + 1] == '+' || input[exp_start + 1] == '-') {
                    exp_signal += 1;
                }
            }
            exp_len = expr_lexeme_legal_len_in_radix(input, size, exp_start + exp_signal, 10);
            if (exp_len != 0) {
                *out = (ExprLexeme){
                    EXPR_LEXEME_DECIMAL,
                    start,
                    exp_start + exp_signal + exp_len - start,
                };
                return exp_start + exp_signal + exp_len;
            }
        }
    }
    *out = (ExprLexeme){
        EXPR_LEXEME_DECIMAL,
        start,
        exp_start - start,
    };
    return exp_start;
}

// Radix syntax is prefix + optional integer + optional fraction, but at least
// one digit overall. The prefix is case-insensitive, and both 0b.1 and 0b1.
// are valid; 0b and 0b. are invalid lexemes.
static int expr_lexeme_scan_radix(
    const char* input, int size, int start, ExprLexeme* out, int radix, ExprLexemeType type) {
    assert(input != NULL && size >= 0 && out != NULL);
    assert(radix >= 2 && radix <= 36);
    assert(start >= 0 && start < size);
    int int_len = expr_lexeme_legal_len_in_radix(input, size, start + 2, radix);
    int point = 0, fra_len = 0;

    if (start + 2 + int_len < size) {
        if (input[start + 2 + int_len] == '.') {
            point = 1;
            fra_len = expr_lexeme_legal_len_in_radix(input, size, start + int_len + 3, radix);
        }
    }

    if (fra_len == 0 && int_len == 0) {
        *out = (ExprLexeme){
            EXPR_LEXEME_INVALID_NUMBER,
            start,
            2 + point,
        };
        return start + 2 + point;
    }

    *out = (ExprLexeme){
        type,
        start,
        2 + int_len + point + fra_len,
    };
    return start + 2 + int_len + point + fra_len;
}

static int expr_lexeme_scan_number(const char* input, int size, int start, ExprLexeme* out) {
    assert(input != NULL && size >= 0 && out != NULL);
    assert(start >= 0 && start < size);

    if (input[start] == '0' && start + 1 < size) {
        char next = input[start + 1];
        if (next == 'b' || next == 'B') {
            return expr_lexeme_scan_radix(input, size, start, out, 2, EXPR_LEXEME_BINARY);
        } else if (next == 'o' || next == 'O') {
            return expr_lexeme_scan_radix(input, size, start, out, 8, EXPR_LEXEME_OCTAL);
        } else if (next == 'x' || next == 'X') {
            return expr_lexeme_scan_radix(input, size, start, out, 16, EXPR_LEXEME_HEXADECIMAL);
        }
    }
    return expr_lexeme_scan_decimal(input, size, start, out);
}

static int expr_lexeme_scan_signs(const char* input, int size, int start, ExprLexeme* out) {
    assert(input != NULL && size >= 0 && out != NULL);
    assert(start >= 0 && start < size);

    if (strchr("+-*/^%", input[start]) != NULL) {
        *out = (ExprLexeme){
            EXPR_LEXEME_OPERATOR,
            start,
            1,
        };
        return start + 1;
    }

    if (strchr("([{}])", input[start]) != NULL) {
        *out = (ExprLexeme){
            EXPR_LEXEME_BRACKET,
            start,
            1,
        };
        return start + 1;
    }

    // Keep one- and two-character operators as-is; the parser normalizes
    // a single '=' to '=='.
    if (strchr("<>!=", input[start]) != NULL) {
        if (start + 1 < size && input[start + 1] == '=') {
            *out = (ExprLexeme){
                EXPR_LEXEME_OPERATOR,
                start,
                2,
            };
            return start + 2;
        } else {
            *out = (ExprLexeme){
                EXPR_LEXEME_OPERATOR,
                start,
                1,
            };
            return start + 1;
        }
    }

    *out = (ExprLexeme){
        EXPR_LEXEME_INVALID_CHARACTER,
        start,
        1,
    };
    return start + 1;
}

typedef struct ExprKeyword {
    const char* text;
    int len;
    ExprLexemeType type;
} ExprKeyword;

static const ExprKeyword KEYWORDS[] = {
    {"pi", 2, EXPR_LEXEME_CONSTANT},   {"e", 1, EXPR_LEXEME_CONSTANT},     {"phi", 3, EXPR_LEXEME_CONSTANT},
    {"inf", 3, EXPR_LEXEME_CONSTANT},  {"sin", 3, EXPR_LEXEME_FUNCTION},   {"cos", 3, EXPR_LEXEME_FUNCTION},
    {"tan", 3, EXPR_LEXEME_FUNCTION},  {"cot", 3, EXPR_LEXEME_FUNCTION},   {"sec", 3, EXPR_LEXEME_FUNCTION},
    {"csc", 3, EXPR_LEXEME_FUNCTION},  {"asin", 4, EXPR_LEXEME_FUNCTION},  {"acos", 4, EXPR_LEXEME_FUNCTION},
    {"atan", 4, EXPR_LEXEME_FUNCTION}, {"acot", 4, EXPR_LEXEME_FUNCTION},  {"asec", 4, EXPR_LEXEME_FUNCTION},
    {"acsc", 4, EXPR_LEXEME_FUNCTION}, {"log", 3, EXPR_LEXEME_FUNCTION},   {"ln", 2, EXPR_LEXEME_FUNCTION},
    {"exp", 3, EXPR_LEXEME_FUNCTION},  {"sqrt", 4, EXPR_LEXEME_FUNCTION},  {"cbrt", 4, EXPR_LEXEME_FUNCTION},
    {"abs", 3, EXPR_LEXEME_FUNCTION},  {"floor", 5, EXPR_LEXEME_FUNCTION}, {"ceil", 4, EXPR_LEXEME_FUNCTION},
};

// Match the whole ASCII letter run against the keyword table without copying.
// Unknown identifiers remain one INVALID lexeme instead of being split.
static int expr_lexeme_scan_keyword(const char* input, int size, int start, ExprLexeme* out) {
    assert(input != NULL && size >= 0 && out != NULL);
    assert(start >= 0 && start < size);

    int i = start;
    while (i < size) {
        uint8_t c = input[i];
        if (isalpha(c)) {
            i++;
        } else {
            break;
        }
    }
    const int len = i - start;
    const int cnt = sizeof(KEYWORDS) / sizeof(ExprKeyword);
    for (int k = 0; k < cnt; ++k) {
        if (KEYWORDS[k].len == len && my_strnicmp(input + start, KEYWORDS[k].text, KEYWORDS[k].len)) {
            *out = (ExprLexeme){
                KEYWORDS[k].type,
                start,
                len,
            };
            return start + len;
        }
    }

    *out = (ExprLexeme){
        EXPR_LEXEME_UNKNOWN_IDENTIFIER,
        start,
        len,
    };
    return start + len;
}

// Scan exactly one lexeme starting at input[start] (start must be < size).
// Leading whitespace is not skipped. Returns the cursor immediately after the
// lexeme. A known invalid lexeme (unknown identifier, malformed prefix, unknown
// character) is returned as one EXPR_LEXEME_INVALID lexeme with its span.
static int expr_lexeme_scan_once(const char* input, int size, int start, ExprLexeme* out) {
    assert(input != NULL && size >= 0 && out != NULL);
    assert(start >= 0 && start < size);

    char c = input[start];
    if ((c >= '0' && c <= '9') ||
        (c == '.' && start + 1 < size && input[start + 1] >= '0' && input[start + 1] <= '9')) {
        return expr_lexeme_scan_number(input, size, start, out);
    }
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return expr_lexeme_scan_keyword(input, size, start, out);
    }
    return expr_lexeme_scan_signs(input, size, start, out);
}

// Skip ASCII whitespace starting at input[start] and return the next cursor.
// start may equal size.
static int expr_lexeme_scan_space(const char* input, int size, int start) {
    assert(input != NULL && size >= 0);
    assert(start >= 0 && start <= size);
    while (start < size) {
        uint8_t c = input[start];
        if (isspace(c)) {
            start++;
        } else {
            break;
        }
    }
    return start;
}

List expr_lexeme_scan(const char* input, int size) {
    assert(input != NULL && size >= 0);
    List res = list_create(sizeof(ExprLexeme));
    int start = 0;
    while (start < size) {
        start = expr_lexeme_scan_space(input, size, start);
        if (start >= size) break;
        ExprLexeme lexeme;
        start = expr_lexeme_scan_once(input, size, start, &lexeme);
        list_push_back(&res, &lexeme);
    }
    return res;
}

static double expr_token_parse_in_radix(const char* token, int len, int radix) {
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

static double expr_token_parse_decimal(const char* token, int len) {
    assert(token != NULL && len > 0);

    int exp_pos = -1;
    for (int i = 0; i < len; ++i) {
        if (token[i] == 'e' || token[i] == 'E') {
            exp_pos = i;
            break;
        }
    }

    if (exp_pos == -1) {
        return expr_token_parse_in_radix(token, len, 10);
    }

    double significand = expr_token_parse_in_radix(token, exp_pos, 10);
    int exp_sign = 1;
    int exp_start = exp_pos + 1;
    if (exp_start < len && (token[exp_start] == '+' || token[exp_start] == '-')) {
        if (token[exp_start] == '-') exp_sign = -1;
        exp_start += 1;
    }
    assert(exp_start < len);

    double exponent = expr_token_parse_in_radix(token + exp_start, len - exp_start, 10);
    return significand * pow(10.0, exp_sign * exponent);
}

static ExprToken expr_token_from_number(const char* input, const ExprLexeme* lexeme) {
    assert(input != NULL && lexeme != NULL);
    assert(lexeme->len > 0);

    const char* token = input + lexeme->start;
    double value = 0.0;
    switch (lexeme->type) {
        case EXPR_LEXEME_DECIMAL:
            value = expr_token_parse_decimal(token, lexeme->len);
            break;
        case EXPR_LEXEME_BINARY:
            assert(lexeme->len > 2);
            value = expr_token_parse_in_radix(token + 2, lexeme->len - 2, 2);
            break;
        case EXPR_LEXEME_OCTAL:
            assert(lexeme->len > 2);
            value = expr_token_parse_in_radix(token + 2, lexeme->len - 2, 8);
            break;
        case EXPR_LEXEME_HEXADECIMAL:
            assert(lexeme->len > 2);
            value = expr_token_parse_in_radix(token + 2, lexeme->len - 2, 16);
            break;
        default:
            assert(false);
            break;
    }

    return (ExprToken){
        .type = EXPR_TOKEN_NUM,
        .op = EXPR_OP_PUSH,
        .start = lexeme->start,
        .len = lexeme->len,
        .value = value,
    };
}

static ExprToken expr_token_from_constant(const char* input, const ExprLexeme* lexeme) {
    assert(input != NULL && lexeme != NULL);
    assert(lexeme->type == EXPR_LEXEME_CONSTANT && lexeme->len > 0);

    double value = 0.0;
    const char* token = input + lexeme->start;
    if (lexeme->len == 1) {
        if (my_strnicmp(token, "e", 1)) {
            value = 2.7182818284590;
        } else {
            assert(false);
        }
    } else if (lexeme->len == 2) {
        if (my_strnicmp(token, "pi", 2)) {
            value = 3.1415926535898;
        } else {
            assert(false);
        }
    } else if (lexeme->len == 3) {
        if (my_strnicmp(token, "phi", 3)) {
            value = 0.6180339887499;
        } else if (my_strnicmp(token, "inf", 3)) {
            value = INFINITY;
        } else {
            assert(false);
        }
    } else {
        assert(false);
    }

    return (ExprToken){
        .type = EXPR_TOKEN_NUM,
        .op = EXPR_OP_PUSH,
        .start = lexeme->start,
        .len = lexeme->len,
        .value = value,
    };
}

static ExprToken expr_token_from_operator(const char* input, const ExprLexeme* lexeme) {
    assert(input != NULL && lexeme != NULL);
    assert(lexeme->type == EXPR_LEXEME_OPERATOR && lexeme->len > 0);

    typedef struct ExprOperatorName {
        const char* text;
        int len;
        ExprOpcode op;
    } ExprOperatorName;

    static const ExprOperatorName OPERATORS[] = {
        {"+", 1, EXPR_OP_ADD},  {"-", 1, EXPR_OP_SUB},  {"*", 1, EXPR_OP_MUL}, {"%", 1, EXPR_OP_MOD},
        {"^", 1, EXPR_OP_POW},  {"!", 1, EXPR_OP_FACT}, {"=", 1, EXPR_OP_EQ},  {"==", 2, EXPR_OP_EQ},
        {"!=", 2, EXPR_OP_NE},  {"<", 1, EXPR_OP_LT},   {"<=", 2, EXPR_OP_LE}, {">", 1, EXPR_OP_GT},
        {">=", 2, EXPR_OP_GE},  {"/", 1, EXPR_OP_DIV},
    };

    const char* token = input + lexeme->start;
    const int count = sizeof(OPERATORS) / sizeof(OPERATORS[0]);
    for (int i = 0; i < count; ++i) {
        if (OPERATORS[i].len == lexeme->len &&
            memcmp(token, OPERATORS[i].text, (size_t)lexeme->len) == 0) {
            return (ExprToken){
                .type = EXPR_TOKEN_OPERATOR,
                .op = OPERATORS[i].op,
                .start = lexeme->start,
                .len = lexeme->len,
                .value = 0.0,
            };
        }
    }

    assert(false);
    return (ExprToken){0};
}

static ExprToken expr_token_from_function(const char* input, const ExprLexeme* lexeme) {
    assert(input != NULL && lexeme != NULL);
    assert(lexeme->type == EXPR_LEXEME_FUNCTION && lexeme->len > 0);

    typedef struct ExprFunctionName {
        const char* text;
        int len;
        ExprOpcode op;
    } ExprFunctionName;

    static const ExprFunctionName FUNCTIONS[] = {
        {"sin", 3, EXPR_OP_SIN},     {"cos", 3, EXPR_OP_COS},     {"tan", 3, EXPR_OP_TAN},
        {"cot", 3, EXPR_OP_COT},     {"sec", 3, EXPR_OP_SEC},     {"csc", 3, EXPR_OP_CSC},
        {"asin", 4, EXPR_OP_ASIN},   {"acos", 4, EXPR_OP_ACOS},   {"atan", 4, EXPR_OP_ATAN},
        {"acot", 4, EXPR_OP_ACOT},   {"asec", 4, EXPR_OP_ASEC},   {"acsc", 4, EXPR_OP_ACSC},
        {"log", 3, EXPR_OP_LOG},     {"ln", 2, EXPR_OP_LN},       {"exp", 3, EXPR_OP_EXP},
        {"sqrt", 4, EXPR_OP_SQRT},   {"cbrt", 4, EXPR_OP_CBRT},   {"abs", 3, EXPR_OP_ABS},
        {"floor", 5, EXPR_OP_FLOOR}, {"ceil", 4, EXPR_OP_CEIL},
    };

    const char* token = input + lexeme->start;
    const int count = sizeof(FUNCTIONS) / sizeof(FUNCTIONS[0]);
    for (int i = 0; i < count; ++i) {
        if (FUNCTIONS[i].len == lexeme->len &&
            my_strnicmp(token, FUNCTIONS[i].text, FUNCTIONS[i].len)) {
            return (ExprToken){
                .type = EXPR_TOKEN_FUNCTION,
                .op = FUNCTIONS[i].op,
                .start = lexeme->start,
                .len = lexeme->len,
                .value = 0.0,
            };
        }
    }

    assert(false);
    return (ExprToken){0};
}

static ExprToken expr_token_from_bracket(const char* input, const ExprLexeme* lexeme) {
    assert(input != NULL && lexeme != NULL);
    assert(lexeme->type == EXPR_LEXEME_BRACKET && lexeme->len == 1);

    ExprTokenType type = EXPR_TOKEN_LPAREN;
    switch (input[lexeme->start]) {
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

    return (ExprToken){
        .type = type,
        .op = EXPR_OP_NONE,
        .start = lexeme->start,
        .len = lexeme->len,
        .value = 0.0,
    };
}

static ExprToken expr_token_from_lexeme(const char* input, int size, const ExprLexeme* lexeme) {
    assert(input != NULL && size >= 0 && lexeme != NULL);
    assert(lexeme->start >= 0 && lexeme->len > 0);
    assert(lexeme->start + lexeme->len <= size);
    assert((lexeme->type & EXPR_LEXEME_TYPE_INVALID) == 0);

    switch (lexeme->type) {
        case EXPR_LEXEME_DECIMAL:
        case EXPR_LEXEME_BINARY:
        case EXPR_LEXEME_OCTAL:
        case EXPR_LEXEME_HEXADECIMAL:
            return expr_token_from_number(input, lexeme);
        case EXPR_LEXEME_CONSTANT:
            return expr_token_from_constant(input, lexeme);
        case EXPR_LEXEME_OPERATOR:
            return expr_token_from_operator(input, lexeme);
        case EXPR_LEXEME_FUNCTION:
            return expr_token_from_function(input, lexeme);
        case EXPR_LEXEME_BRACKET:
            return expr_token_from_bracket(input, lexeme);
        default:
            assert(false);
            return (ExprToken){0};
    }
}

List expr_tokenize(const char* input, int size, List* errors) {
    assert(input != NULL && size >= 0 && errors != NULL);

    List lexemes = expr_lexeme_scan(input, size);
    List res = list_create(sizeof(ExprToken));

    for (ListNode* cur = lexemes.head; cur->next != NULL; cur = cur->next) {
        const ExprLexeme* lexeme = (const ExprLexeme*)cur->next->val;
        if ((lexeme->type & EXPR_LEXEME_TYPE_INVALID) != 0) {
            ExprError err = {
                .start = lexeme->start,
                .len = lexeme->len,
            };
            switch (lexeme->type) {
                case EXPR_LEXEME_INVALID_NUMBER:
                    err.code = EXPR_ERROR_INVALID_NUMBER;
                    break;
                case EXPR_LEXEME_INVALID_CHARACTER:
                    err.code = EXPR_ERROR_INVALID_CHARACTER;
                    break;
                case EXPR_LEXEME_UNKNOWN_IDENTIFIER:
                    err.code = EXPR_ERROR_UNKNOWN_IDENTIFIER;
                    break;
                default:
                    assert(false);
            }
            list_push_back(errors, &err);
            continue;
        }
        ExprToken token = expr_token_from_lexeme(input, size, lexeme);
        list_push_back(&res, &token);
    }

    list_destroy(&lexemes);
    return res;
}
