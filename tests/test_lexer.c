#include "lexer.h"
#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

typedef struct ExpectedToken {
    ExprTokenType type;
    const char* text;
} ExpectedToken;

static int check_scan(const char* input, const ExpectedToken* expected, int count) {
    const int size = (int)strlen(input);
    int pos = 0;

    for (int i = 0; i < count; ++i) {
        pos = expr_token_scan_space(input, size, pos);
        CHECK(pos < size);

        ExprToken token = {0};
        int next = expr_token_scan_once(input, size, pos, &token);
        const int expected_len = (int)strlen(expected[i].text);

        CHECK(token.type == expected[i].type);
        CHECK(token.start == pos);
        CHECK(token.length == expected_len);
        CHECK(memcmp(input + token.start, expected[i].text, (size_t)token.length) == 0);
        CHECK(next == token.start + token.length);
        pos = next;
    }

    CHECK(expr_token_scan_space(input, size, pos) == size);
    return 0;
}

int main(void) {
    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_DECIMAL, "12.5e-3"},
        };
        CHECK(check_scan("12.5e-3", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_DECIMAL, ".5"},
        };
        CHECK(check_scan(".5", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_DECIMAL, "1."},
        };
        CHECK(check_scan("1.", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_DECIMAL, "2E+3"},
        };
        CHECK(check_scan("2E+3", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_DECIMAL, "2"},
            {EXPR_TOKEN_CONSTANT, "E"},
            {EXPR_TOKEN_OPERATOR, "+"},
            {EXPR_TOKEN_CONSTANT, "PI"},
        };
        CHECK(check_scan("2E+PI", expected, 4) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_DECIMAL, "1"},
            {EXPR_TOKEN_CONSTANT, "e"},
        };
        CHECK(check_scan("1e", expected, 2) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_DECIMAL, "2"},
            {EXPR_TOKEN_CONSTANT, "e"},
            {EXPR_TOKEN_DECIMAL, "3"},
        };
        CHECK(check_scan("2 e 3", expected, 3) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_BINARY, "0b101"},
        };
        CHECK(check_scan("0b101", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_BINARY, "0B101.01"},
        };
        CHECK(check_scan("0B101.01", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_OCTAL, "0o17.4"},
        };
        CHECK(check_scan("0o17.4", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_HEXADECIMAL, "0xAf.8"},
        };
        CHECK(check_scan("0xAf.8", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_BINARY, "0b.1"},
        };
        CHECK(check_scan("0b.1", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_OCTAL, "0O.7"},
        };
        CHECK(check_scan("0O.7", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_HEXADECIMAL, "0X.8"},
        };
        CHECK(check_scan("0X.8", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_HEXADECIMAL, "0x1."},
        };
        CHECK(check_scan("0x1.", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_INVALID, "0x"},
        };
        CHECK(check_scan("0x", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_INVALID, "0b."},
        };
        CHECK(check_scan("0b.", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_FUNCTION, "Sin"},
            {EXPR_TOKEN_BRACKET, "("},
            {EXPR_TOKEN_CONSTANT, "PI"},
            {EXPR_TOKEN_BRACKET, ")"},
            {EXPR_TOKEN_OPERATOR, "+"},
            {EXPR_TOKEN_FUNCTION, "cos"},
            {EXPR_TOKEN_BRACKET, "("},
            {EXPR_TOKEN_CONSTANT, "phi"},
            {EXPR_TOKEN_BRACKET, ")"},
            {EXPR_TOKEN_OPERATOR, "*"},
            {EXPR_TOKEN_CONSTANT, "Inf"},
        };
        CHECK(check_scan("Sin(PI)+cos(phi)*Inf", expected, 11) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_INVALID, "foo"},
        };
        CHECK(check_scan("foo", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_INVALID, "sinx"},
        };
        CHECK(check_scan("sinx", expected, 1) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_OPERATOR, "<="},
            {EXPR_TOKEN_OPERATOR, ">="},
            {EXPR_TOKEN_OPERATOR, "=="},
            {EXPR_TOKEN_OPERATOR, "!="},
            {EXPR_TOKEN_OPERATOR, "="},
            {EXPR_TOKEN_OPERATOR, "!"},
            {EXPR_TOKEN_BRACKET, "["},
            {EXPR_TOKEN_BRACKET, "]"},
            {EXPR_TOKEN_BRACKET, "{"},
            {EXPR_TOKEN_BRACKET, "}"},
            {EXPR_TOKEN_BRACKET, "("},
            {EXPR_TOKEN_BRACKET, ")"},
        };
        CHECK(check_scan("<= >= == != = ! [ ] { } ( )", expected, 12) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_INVALID, "@"},
        };
        CHECK(check_scan("@", expected, 1) == 0);
    }

    {
        const char whitespace[] = "  \t\n";
        const int size = (int)strlen(whitespace);
        CHECK(expr_token_scan_space(whitespace, size, 0) == size);
        CHECK(expr_token_scan_space(whitespace, size, size) == size);
        CHECK(expr_token_scan_space("", 0, 0) == 0);
    }

    {
        const ExpectedToken expected[] = {
            {EXPR_TOKEN_DECIMAL, "1"},
            {EXPR_TOKEN_OPERATOR, "+"},
            {EXPR_TOKEN_DECIMAL, "2"},
        };
        CHECK(check_scan("  1 + 2  ", expected, 3) == 0);
    }

    return 0;
}
