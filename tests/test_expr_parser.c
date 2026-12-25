#include "expr_parser.h"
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

typedef struct ExpectedInstruction {
    ExprOpcode op;
    double value;
} ExpectedInstruction;

#define PUSH(value) {EXPR_OP_PUSH, value}
#define OP(opcode) {opcode, 0.0}

static int check_parse(const char* input, const ExpectedInstruction* expected, int count) {
    const int size = (int)strlen(input);
    List errors = list_create(sizeof(ExprError));
    List tokens = expr_tokenize(input, size, &errors);
    CHECK(list_size(&errors) == 0);

    List program = expr_parse(&tokens, &errors);
    CHECK(list_size(&errors) == 0);
    CHECK(list_size(&program) == count);

    ListNode* node = program.head->next;
    for (int i = 0; i < count; ++i) {
        CHECK(node != NULL);
        const ExprInstruction* ins = (const ExprInstruction*)node->val;
        CHECK(ins->op == expected[i].op);
        if (ins->op == EXPR_OP_PUSH) {
            if (isinf(expected[i].value)) {
                CHECK(isinf(ins->value));
            } else {
                CHECK(fabs(ins->value - expected[i].value) <= 1e-12);
            }
        }
        node = node->next;
    }
    CHECK(node == NULL);

    list_destroy(&program);
    list_destroy(&tokens);
    list_destroy(&errors);
    return 0;
}

static int check_parse_error(const char* input, ExprErrorCode expected_code) {
    const int size = (int)strlen(input);
    List errors = list_create(sizeof(ExprError));
    List tokens = expr_tokenize(input, size, &errors);
    CHECK(list_size(&errors) == 0);

    List program = expr_parse(&tokens, &errors);
    CHECK(list_size(&errors) >= 1);
    const ExprError* error = (const ExprError*)errors.head->next->val;
    CHECK(error->code == expected_code);

    list_destroy(&program);
    list_destroy(&tokens);
    list_destroy(&errors);
    return 0;
}

int main(void) {
    {
        const ExpectedInstruction expected[] = {PUSH(2.0)};
        CHECK(check_parse("2", expected, 1) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(2.0), PUSH(3.0), PUSH(4.0), OP(EXPR_OP_MUL), OP(EXPR_OP_ADD),
        };
        CHECK(check_parse("2+3*4", expected, 5) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(2.0), PUSH(2.0), OP(EXPR_OP_POW), OP(EXPR_OP_NEG),
        };
        CHECK(check_parse("-2^2", expected, 4) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(2.0), PUSH(3.0), OP(EXPR_OP_NEG), OP(EXPR_OP_POW),
        };
        CHECK(check_parse("2^-3", expected, 4) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(2.0), PUSH(3.0), PUSH(2.0), OP(EXPR_OP_POW), OP(EXPR_OP_POW),
        };
        CHECK(check_parse("2^3^2", expected, 5) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(3.0), OP(EXPR_OP_FACT), OP(EXPR_OP_FACT),
        };
        CHECK(check_parse("3!!", expected, 3) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(1.0), PUSH(2.0), OP(EXPR_OP_ADD), PUSH(3.0), OP(EXPR_OP_MUL),
        };
        CHECK(check_parse("(1+2)*3", expected, 5) == 0);
        CHECK(check_parse("[1+2]*3", expected, 5) == 0);
        CHECK(check_parse("{1+2}*3", expected, 5) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(2.0), PUSH(3.1415926535898), OP(EXPR_OP_MUL),
        };
        CHECK(check_parse("2PI", expected, 3) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(2.0), PUSH(2.0), OP(EXPR_OP_SIN), OP(EXPR_OP_MUL),
        };
        CHECK(check_parse("2sin2", expected, 4) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(2.0), OP(EXPR_OP_SIN),
        };
        CHECK(check_parse("sin2", expected, 2) == 0);
        CHECK(check_parse("sin(2)", expected, 2) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(2.0), OP(EXPR_OP_COS), OP(EXPR_OP_SIN),
        };
        CHECK(check_parse("sin(cos2)", expected, 3) == 0);
        CHECK(check_parse("sin cos2", expected, 3) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(2.0), OP(EXPR_OP_SIN), PUSH(2.0), OP(EXPR_OP_POW),
        };
        CHECK(check_parse("sin2^2", expected, 4) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(2.0), PUSH(8.0), OP(EXPR_OP_LOG),
        };
        CHECK(check_parse("log2(8)", expected, 3) == 0);
        CHECK(check_parse("log(2)(8)", expected, 3) == 0);
        CHECK(check_parse("log2 8", expected, 3) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(2.0), PUSH(3.0), OP(EXPR_OP_LT),
        };
        CHECK(check_parse("2<3", expected, 3) == 0);
    }

    {
        const ExpectedInstruction expected[] = {
            PUSH(2.0), PUSH(3.0), OP(EXPR_OP_EQ),
        };
        CHECK(check_parse("2=3", expected, 3) == 0);
        CHECK(check_parse("2==3", expected, 3) == 0);
    }

    {
        CHECK(check_parse_error("2 3", EXPR_ERROR_UNEXPECTED_TOKEN) == 0);
        CHECK(check_parse_error("PI2", EXPR_ERROR_UNEXPECTED_TOKEN) == 0);
        CHECK(check_parse_error("2(3)", EXPR_ERROR_UNEXPECTED_TOKEN) == 0);
        CHECK(check_parse_error("(2)3", EXPR_ERROR_UNEXPECTED_TOKEN) == 0);
        CHECK(check_parse_error("2^3 2", EXPR_ERROR_UNEXPECTED_TOKEN) == 0);
    }

    {
        CHECK(check_parse_error("1+", EXPR_ERROR_MISSING_OPERAND) == 0);
        CHECK(check_parse_error("log2+3(8)", EXPR_ERROR_UNEXPECTED_TOKEN) == 0);
        CHECK(check_parse_error("1<2<3", EXPR_ERROR_UNEXPECTED_TOKEN) == 0);
    }

    {
        List errors = list_create(sizeof(ExprError));
        List tokens = expr_tokenize("1+", 2, &errors);
        CHECK(list_size(&errors) == 0);
        List program = expr_parse(&tokens, &errors);
        CHECK(list_size(&errors) == 1);
        const ExprError* error = (const ExprError*)errors.head->next->val;
        CHECK(error->code == EXPR_ERROR_MISSING_OPERAND);
        CHECK(error->start == 2 && error->len == 0);
        list_destroy(&program);
        list_destroy(&tokens);
        list_destroy(&errors);
    }

    {
        CHECK(check_parse_error("(1+2", EXPR_ERROR_UNMATCHED_BRACKET) == 0);
        CHECK(check_parse_error("1+2)", EXPR_ERROR_UNMATCHED_BRACKET) == 0);
    }

    {
        enum { DEPTH = 300 };
        char deep[2 * DEPTH + 2];
        int len = 0;
        for (int i = 0; i < DEPTH; ++i) deep[len++] = '(';
        deep[len++] = '1';
        for (int i = 0; i < DEPTH; ++i) deep[len++] = ')';
        deep[len] = '\0';
        CHECK(check_parse_error(deep, EXPR_ERROR_TOO_DEEP) == 0);
    }

    return 0;
}
