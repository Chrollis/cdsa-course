#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "expr_lexer.h"

#define CHECK(condition)                                                                    \
    do {                                                                                    \
        if (!(condition)) {                                                                 \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            return 1;                                                                       \
        }                                                                                   \
    } while (0)

typedef struct ExpectedLexeme {
    ExprLexemeType type;
    const char* text;
} ExpectedLexeme;

static int check_scan(const char* input, const ExpectedLexeme* expected, int count) {
    const int size = (int)strlen(input);
    List lexemes = expr_lexeme_scan(input, size);
    CHECK(list_size(&lexemes) == count);

    int pos = 0;
    ListNode* node = lexemes.head->next;

    for (int i = 0; i < count; ++i) {
        while (pos < size && isspace((unsigned char)input[pos])) ++pos;
        CHECK(node != NULL);
        const ExprLexeme* lexeme = (const ExprLexeme*)node->val;
        const int expected_len = (int)strlen(expected[i].text);

        CHECK(lexeme->type == expected[i].type);
        CHECK(lexeme->start == pos);
        CHECK(lexeme->len == expected_len);
        CHECK(memcmp(input + lexeme->start, expected[i].text, (size_t)lexeme->len) == 0);
        pos += expected_len;
        node = node->next;
    }

    while (pos < size && isspace((unsigned char)input[pos])) ++pos;
    CHECK(pos == size);
    CHECK(node == NULL);
    list_destroy(&lexemes);
    return 0;
}

int main(void) {
    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_DECIMAL, "12.5e-3"},
        };
        CHECK(check_scan("12.5e-3", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_DECIMAL, ".5"},
        };
        CHECK(check_scan(".5", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_DECIMAL, "1."},
        };
        CHECK(check_scan("1.", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_DECIMAL, "2E+3"},
        };
        CHECK(check_scan("2E+3", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_DECIMAL, "2"},
            {EXPR_LEXEME_CONSTANT, "E"},
            {EXPR_LEXEME_OPERATOR, "+"},
            {EXPR_LEXEME_CONSTANT, "PI"},
        };
        CHECK(check_scan("2E+PI", expected, 4) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_DECIMAL, "1"},
            {EXPR_LEXEME_CONSTANT, "e"},
        };
        CHECK(check_scan("1e", expected, 2) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_DECIMAL, "2"},
            {EXPR_LEXEME_CONSTANT, "e"},
            {EXPR_LEXEME_DECIMAL, "3"},
        };
        CHECK(check_scan("2 e 3", expected, 3) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_BINARY, "0b101"},
        };
        CHECK(check_scan("0b101", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_BINARY, "0B101.01"},
        };
        CHECK(check_scan("0B101.01", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_OCTAL, "0o17.4"},
        };
        CHECK(check_scan("0o17.4", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_HEXADECIMAL, "0xAf.8"},
        };
        CHECK(check_scan("0xAf.8", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_BINARY, "0b.1"},
        };
        CHECK(check_scan("0b.1", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_OCTAL, "0O.7"},
        };
        CHECK(check_scan("0O.7", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_HEXADECIMAL, "0X.8"},
        };
        CHECK(check_scan("0X.8", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_HEXADECIMAL, "0x1."},
        };
        CHECK(check_scan("0x1.", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_INVALID_NUMBER, "0x"},
        };
        CHECK(check_scan("0x", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_INVALID_NUMBER, "0b."},
        };
        CHECK(check_scan("0b.", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_FUNCTION, "Sin"}, {EXPR_LEXEME_BRACKET, "("},    {EXPR_LEXEME_CONSTANT, "PI"},
            {EXPR_LEXEME_BRACKET, ")"},    {EXPR_LEXEME_OPERATOR, "+"},   {EXPR_LEXEME_FUNCTION, "cos"},
            {EXPR_LEXEME_BRACKET, "("},    {EXPR_LEXEME_CONSTANT, "phi"}, {EXPR_LEXEME_BRACKET, ")"},
            {EXPR_LEXEME_OPERATOR, "*"},   {EXPR_LEXEME_CONSTANT, "Inf"},
        };
        CHECK(check_scan("Sin(PI)+cos(phi)*Inf", expected, 11) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_UNKNOWN_IDENTIFIER, "foo"},
        };
        CHECK(check_scan("foo", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_UNKNOWN_IDENTIFIER, "sinx"},
        };
        CHECK(check_scan("sinx", expected, 1) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_OPERATOR, "<="}, {EXPR_LEXEME_OPERATOR, ">="}, {EXPR_LEXEME_OPERATOR, "=="},
            {EXPR_LEXEME_OPERATOR, "!="}, {EXPR_LEXEME_OPERATOR, "="},  {EXPR_LEXEME_OPERATOR, "!"},
            {EXPR_LEXEME_BRACKET, "["},   {EXPR_LEXEME_BRACKET, "]"},   {EXPR_LEXEME_BRACKET, "{"},
            {EXPR_LEXEME_BRACKET, "}"},   {EXPR_LEXEME_BRACKET, "("},   {EXPR_LEXEME_BRACKET, ")"},
        };
        CHECK(check_scan("<= >= == != = ! [ ] { } ( )", expected, 12) == 0);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_INVALID_CHARACTER, "@"},
        };
        CHECK(check_scan("@", expected, 1) == 0);
    }

    {
        const char whitespace[] = "  \t\n";
        const int size = (int)strlen(whitespace);
        List scanned = expr_lexeme_scan(whitespace, size);
        CHECK(list_size(&scanned) == 0);
        list_destroy(&scanned);

        scanned = expr_lexeme_scan("", 0);
        CHECK(list_size(&scanned) == 0);
        list_destroy(&scanned);
    }

    {
        const ExpectedLexeme expected[] = {
            {EXPR_LEXEME_DECIMAL, "1"},
            {EXPR_LEXEME_OPERATOR, "+"},
            {EXPR_LEXEME_DECIMAL, "2"},
        };
        CHECK(check_scan("  1 + 2  ", expected, 3) == 0);
    }

    return 0;
}
