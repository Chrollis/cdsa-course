#include "lexer.h"
#include <assert.h>
#include <ctype.h>
#include <stdint.h>
#include <string.h>

// Count characters that are valid digits in radix (both letter cases).
static int expr_token_legal_len_in_radix(const char* input, int size, int start, int radix) {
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
// the next token, so "2E+PI" becomes 2, E, +, PI for implicit multiplication.
static int expr_token_scan_decimal(const char* input, int size, int start, ExprToken* out) {
    assert(input != NULL && size >= 0 && out != NULL);
    assert(start >= 0 && start < size);
    int int_len = expr_token_legal_len_in_radix(input, size, start, 10);
    int point = 0;
    int fra_len = 0, exp_len = 0;
    if (start + int_len < size) {
        if (input[start + int_len] == '.') {
            point = 1;
            fra_len = expr_token_legal_len_in_radix(input, size, start + int_len + 1, 10);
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
            exp_len = expr_token_legal_len_in_radix(input, size, exp_start + exp_signal, 10);
            if (exp_len != 0) {
                *out = (ExprToken){
                    EXPR_TOKEN_DECIMAL,
                    start,
                    exp_start + exp_signal + exp_len - start,
                };
                return exp_start + exp_signal + exp_len;
            }
        }
    }
    *out = (ExprToken){
        EXPR_TOKEN_DECIMAL,
        start,
        exp_start - start,
    };
    return exp_start;
}

// Radix syntax is prefix + optional integer + optional fraction, but at least
// one digit overall. The prefix is case-insensitive, and both 0b.1 and 0b1.
// are valid; 0b and 0b. are invalid tokens.
static int expr_token_scan_radix(
    const char* input, int size, int start, ExprToken* out, int radix, ExprTokenType type) {
    assert(input != NULL && size >= 0 && out != NULL);
    assert(radix >= 2 && radix <= 36);
    assert(start >= 0 && start < size);
    int int_len = expr_token_legal_len_in_radix(input, size, start + 2, radix);
    int point = 0, fra_len = 0;

    if (start + 2 + int_len < size) {
        if (input[start + 2 + int_len] == '.') {
            point = 1;
            fra_len = expr_token_legal_len_in_radix(input, size, start + int_len + 3, radix);
        }
    }

    if (fra_len == 0 && int_len == 0) {
        *out = (ExprToken){
            EXPR_TOKEN_INVALID,
            start,
            2 + point,
        };
        return start + 2 + point;
    }

    *out = (ExprToken){
        type,
        start,
        2 + int_len + point + fra_len,
    };
    return start + 2 + int_len + point + fra_len;
}

static int expr_token_scan_number(const char* input, int size, int start, ExprToken* out) {
    assert(input != NULL && size >= 0 && out != NULL);
    assert(start >= 0 && start < size);

    if (input[start] == '0' && start + 1 < size) {
        char next = input[start + 1];
        if (next == 'b' || next == 'B') {
            return expr_token_scan_radix(input, size, start, out, 2, EXPR_TOKEN_BINARY);
        } else if (next == 'o' || next == 'O') {
            return expr_token_scan_radix(input, size, start, out, 8, EXPR_TOKEN_OCTAL);
        } else if (next == 'x' || next == 'X') {
            return expr_token_scan_radix(input, size, start, out, 16, EXPR_TOKEN_HEXADECIMAL);
        }
    }
    return expr_token_scan_decimal(input, size, start, out);
}

static int expr_token_scan_signs(const char* input, int size, int start, ExprToken* out) {
    assert(input != NULL && size >= 0 && out != NULL);
    assert(start >= 0 && start < size);

    if (strchr("+-*/^%", input[start]) != NULL) {
        *out = (ExprToken){
            EXPR_TOKEN_OPERATOR,
            start,
            1,
        };
        return start + 1;
    }

    if (strchr("([{}])", input[start]) != NULL) {
        *out = (ExprToken){
            EXPR_TOKEN_BRACKET,
            start,
            1,
        };
        return start + 1;
    }

    // Keep one- and two-character operators as-is; the parser normalizes
    // a single '=' to '=='.
    if (strchr("<>!=", input[start]) != NULL) {
        if (start + 1 < size && input[start + 1] == '=') {
            *out = (ExprToken){
                EXPR_TOKEN_OPERATOR,
                start,
                2,
            };
            return start + 2;
        } else {
            *out = (ExprToken){
                EXPR_TOKEN_OPERATOR,
                start,
                1,
            };
            return start + 1;
        }
    }

    *out = (ExprToken){
        EXPR_TOKEN_INVALID,
        start,
        1,
    };
    return start + 1;
}

typedef struct ExprKeyword {
    const char* text;
    int length;
    ExprTokenType type;
} ExprKeyword;

static const ExprKeyword KEYWORDS[] = {
    {"pi", 2, EXPR_TOKEN_CONSTANT},   {"e", 1, EXPR_TOKEN_CONSTANT},     {"phi", 3, EXPR_TOKEN_CONSTANT},
    {"inf", 3, EXPR_TOKEN_CONSTANT},  {"sin", 3, EXPR_TOKEN_FUNCTION},   {"cos", 3, EXPR_TOKEN_FUNCTION},
    {"tan", 3, EXPR_TOKEN_FUNCTION},  {"cot", 3, EXPR_TOKEN_FUNCTION},   {"sec", 3, EXPR_TOKEN_FUNCTION},
    {"csc", 3, EXPR_TOKEN_FUNCTION},  {"asin", 4, EXPR_TOKEN_FUNCTION},  {"acos", 4, EXPR_TOKEN_FUNCTION},
    {"atan", 4, EXPR_TOKEN_FUNCTION}, {"acot", 4, EXPR_TOKEN_FUNCTION},  {"asec", 4, EXPR_TOKEN_FUNCTION},
    {"acsc", 4, EXPR_TOKEN_FUNCTION}, {"log", 3, EXPR_TOKEN_FUNCTION},   {"ln", 2, EXPR_TOKEN_FUNCTION},
    {"exp", 3, EXPR_TOKEN_FUNCTION},  {"sqrt", 4, EXPR_TOKEN_FUNCTION},  {"cbrt", 4, EXPR_TOKEN_FUNCTION},
    {"abs", 3, EXPR_TOKEN_FUNCTION},  {"floor", 5, EXPR_TOKEN_FUNCTION}, {"ceil", 4, EXPR_TOKEN_FUNCTION},
};

static int expr_keyword_stricmp(const char* str, const ExprKeyword* word) {
    for (int pos = 0; pos < word->length; ++pos) {
        if (tolower((uint8_t)str[pos]) != (uint8_t)word->text[pos]) {
            return 0;
        }
    }
    return 1;
}

// Match the whole ASCII letter run against the keyword table without copying.
// Unknown identifiers remain one INVALID token instead of being split.
static int expr_token_scan_keyword(const char* input, int size, int start, ExprToken* out) {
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
        if (KEYWORDS[k].length == len && expr_keyword_stricmp(input + start, KEYWORDS + k)) {
            *out = (ExprToken){
                KEYWORDS[k].type,
                start,
                len,
            };
            return start + len;
        }
    }

    *out = (ExprToken){
        EXPR_TOKEN_INVALID,
        start,
        len,
    };
    return start + len;
}

int expr_token_scan_once(const char* input, int size, int start, ExprToken* out) {
    assert(input != NULL && size >= 0 && out != NULL);
    assert(start >= 0 && start < size);

    char c = input[start];
    if ((c >= '0' && c <= '9') ||
        (c == '.' && start + 1 < size && input[start + 1] >= '0' && input[start + 1] <= '9')) {
        return expr_token_scan_number(input, size, start, out);
    }
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return expr_token_scan_keyword(input, size, start, out);
    }
    return expr_token_scan_signs(input, size, start, out);
}

int expr_token_scan_space(const char* input, int size, int start) {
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
