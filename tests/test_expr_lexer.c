#include "expr_lexer.h"
#include <ctype.h>
#include <math.h>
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
    ExprOpcode op;
    const char* text;
    double value;
    int check_value;
} ExpectedToken;

typedef struct ExpectedError {
    ExprErrorCode code;
    int start;
    const char* text;
} ExpectedError;

#define TOK_NUM(text, expected) {EXPR_TOKEN_NUM, EXPR_OP_PUSH, text, expected, 1}
#define TOK_CONST(text, expected) {EXPR_TOKEN_CONSTANT, EXPR_OP_PUSH, text, expected, 1}
#define TOK_FUNCTION(text, expected) {EXPR_TOKEN_FUNCTION, expected, text, 0.0, 0}
#define TOK_OPERATOR(text, expected) {EXPR_TOKEN_OPERATOR, expected, text, 0.0, 0}
#define TOK_BRACKET(text, expected) {expected, EXPR_OP_NONE, text, 0.0, 0}

static int check_tokens(const char* input, const ExpectedToken* expected, int count) {
    const int size = (int)strlen(input);
    List errors = list_create(sizeof(ExprError));
    List tokens = expr_tokenize(input, size, &errors);
    CHECK(list_size(&errors) == 0);
    CHECK(list_size(&tokens) == count);

    int pos = 0;
    ListNode* node = tokens.head->next;
    for (int i = 0; i < count; ++i) {
        while (pos < size && isspace((unsigned char)input[pos])) ++pos;
        CHECK(node != NULL);
        const ExprToken* token = (const ExprToken*)node->val;
        const int expected_len = (int)strlen(expected[i].text);

        CHECK(token->type == expected[i].type);
        CHECK(token->op == expected[i].op);
        CHECK(token->start == pos);
        CHECK(token->len == expected_len);
        CHECK(memcmp(input + token->start, expected[i].text, (size_t)token->len) == 0);
        if (expected[i].check_value) {
            if (isinf(expected[i].value)) {
                CHECK(isinf(token->value));
            } else {
                CHECK(fabs(token->value - expected[i].value) <= 1e-12);
            }
        }
        pos += expected_len;
        node = node->next;
    }

    while (pos < size && isspace((unsigned char)input[pos])) ++pos;
    CHECK(pos == size);
    CHECK(node == NULL);
    list_destroy(&tokens);
    list_destroy(&errors);
    return 0;
}

static int check_errors(
    const char* input, const ExpectedError* expected, int count, int token_count) {
    const int size = (int)strlen(input);
    List errors = list_create(sizeof(ExprError));
    List tokens = expr_tokenize(input, size, &errors);
    CHECK(list_size(&errors) == count);
    CHECK(list_size(&tokens) == token_count);

    ListNode* node = errors.head->next;
    for (int i = 0; i < count; ++i) {
        CHECK(node != NULL);
        const ExprError* error = (const ExprError*)node->val;
        const int expected_len = (int)strlen(expected[i].text);
        CHECK(error->code == expected[i].code);
        CHECK(error->start == expected[i].start);
        CHECK(error->len == expected_len);
        CHECK(memcmp(input + error->start, expected[i].text, (size_t)error->len) == 0);
        node = node->next;
    }
    CHECK(node == NULL);
    list_destroy(&tokens);
    list_destroy(&errors);
    return 0;
}

int main(void) {
    {
        const ExpectedToken expected[] = {
            TOK_NUM("12.5e-3", 0.0125),
            TOK_NUM(".5", 0.5),
            TOK_NUM("1.", 1.0),
            TOK_NUM("2E+3", 2000.0),
        };
        CHECK(check_tokens("12.5e-3 .5 1. 2E+3", expected, 4) == 0);
    }

    {
        const ExpectedToken expected[] = {
            TOK_NUM("2", 2.0),
            TOK_CONST("E", 2.7182818284590),
            TOK_OPERATOR("+", EXPR_OP_ADD),
            TOK_CONST("PI", 3.1415926535898),
        };
        CHECK(check_tokens("2E+PI", expected, 4) == 0);
    }

    {
        const ExpectedToken expected[] = {
            TOK_NUM("1", 1.0),
            TOK_CONST("e", 2.7182818284590),
            TOK_NUM("3", 3.0),
        };
        CHECK(check_tokens("1e 3", expected, 3) == 0);
    }

    {
        const ExpectedToken expected[] = {
            TOK_NUM("0b101", 5.0),
            TOK_NUM("0B101.01", 5.25),
            TOK_NUM("0o17.4", 15.5),
            TOK_NUM("0xAf.8", 175.5),
            TOK_NUM("0b.1", 0.5),
            TOK_NUM("0O.7", 0.875),
            TOK_NUM("0X.8", 0.5),
            TOK_NUM("0x1.", 1.0),
        };
        CHECK(check_tokens("0b101 0B101.01 0o17.4 0xAf.8 0b.1 0O.7 0X.8 0x1.", expected, 8) == 0);
    }

    {
        const ExpectedToken expected[] = {
            TOK_FUNCTION("Sin", EXPR_OP_SIN),
            TOK_BRACKET("(", EXPR_TOKEN_LPAREN),
            TOK_CONST("PI", 3.1415926535898),
            TOK_BRACKET(")", EXPR_TOKEN_RPAREN),
            TOK_OPERATOR("+", EXPR_OP_ADD),
            TOK_FUNCTION("cos", EXPR_OP_COS),
            TOK_BRACKET("(", EXPR_TOKEN_LPAREN),
            TOK_CONST("phi", 0.6180339887499),
            TOK_BRACKET(")", EXPR_TOKEN_RPAREN),
            TOK_OPERATOR("*", EXPR_OP_MUL),
            TOK_CONST("Inf", INFINITY),
        };
        CHECK(check_tokens("Sin(PI)+cos(phi)*Inf", expected, 11) == 0);
    }

    {
        const ExpectedToken expected[] = {
            TOK_OPERATOR("<=", EXPR_OP_LE),       TOK_OPERATOR(">=", EXPR_OP_GE),
            TOK_OPERATOR("==", EXPR_OP_EQ),       TOK_OPERATOR("!=", EXPR_OP_NE),
            TOK_OPERATOR("=", EXPR_OP_EQ),        TOK_OPERATOR("!", EXPR_OP_FACT),
            TOK_BRACKET("[", EXPR_TOKEN_LBRACKET), TOK_BRACKET("]", EXPR_TOKEN_RBRACKET),
            TOK_BRACKET("{", EXPR_TOKEN_LBRACE),   TOK_BRACKET("}", EXPR_TOKEN_RBRACE),
            TOK_BRACKET("(", EXPR_TOKEN_LPAREN),   TOK_BRACKET(")", EXPR_TOKEN_RPAREN),
        };
        CHECK(check_tokens("<= >= == != = ! [ ] { } ( )", expected, 12) == 0);
    }

    {
        const ExpectedToken expected[] = {
            TOK_NUM("1", 1.0),
            TOK_OPERATOR("+", EXPR_OP_ADD),
            TOK_NUM("2", 2.0),
        };
        CHECK(check_tokens("  1 + 2  ", expected, 3) == 0);
    }

    {
        const ExpectedError expected[] = {
            {EXPR_ERROR_INVALID_NUMBER, 0, "0x"},
        };
        CHECK(check_errors("0x", expected, 1, 0) == 0);
    }

    {
        const ExpectedError expected[] = {
            {EXPR_ERROR_INVALID_NUMBER, 0, "0b."},
        };
        CHECK(check_errors("0b.", expected, 1, 0) == 0);
    }

    {
        const ExpectedError expected[] = {
            {EXPR_ERROR_UNKNOWN_IDENTIFIER, 0, "foo"},
        };
        CHECK(check_errors("foo", expected, 1, 0) == 0);
    }

    {
        const ExpectedError expected[] = {
            {EXPR_ERROR_UNKNOWN_IDENTIFIER, 0, "sinx"},
        };
        CHECK(check_errors("sinx", expected, 1, 0) == 0);
    }

    {
        const ExpectedError expected[] = {
            {EXPR_ERROR_INVALID_CHARACTER, 0, "@"},
        };
        CHECK(check_errors("@", expected, 1, 0) == 0);
    }

    {
        const ExpectedError expected[] = {
            {EXPR_ERROR_INVALID_CHARACTER, 2, "@"},
            {EXPR_ERROR_INVALID_NUMBER, 6, "0x"},
        };
        CHECK(check_errors("1 @ 2 0x", expected, 2, 2) == 0);
    }

    {
        List errors = list_create(sizeof(ExprError));
        List tokens = expr_tokenize("", 0, &errors);
        CHECK(list_size(&tokens) == 0);
        CHECK(list_size(&errors) == 0);
        list_destroy(&tokens);
        list_destroy(&errors);
    }

    return 0;
}
