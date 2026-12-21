#pragma once
#include <stdbool.h>
#include "expr_error.h"
#include "list.h"

#define EXPR_LEXEME_TYPE_INVALID 16u
typedef enum ExprLexemeType {
    EXPR_LEXEME_DECIMAL = 0,
    EXPR_LEXEME_BINARY,
    EXPR_LEXEME_OCTAL,
    EXPR_LEXEME_HEXADECIMAL,
    EXPR_LEXEME_CONSTANT,
    EXPR_LEXEME_OPERATOR,
    EXPR_LEXEME_FUNCTION,
    EXPR_LEXEME_BRACKET,
    EXPR_LEXEME_INVALID_CHARACTER = EXPR_LEXEME_TYPE_INVALID,
    EXPR_LEXEME_INVALID_NUMBER,
    EXPR_LEXEME_UNKNOWN_IDENTIFIER,
} ExprLexemeType;

typedef struct ExprLexeme {
    ExprLexemeType type;
    int start;
    int len;
} ExprLexeme;

List expr_lexeme_scan(const char* input, int size);

typedef enum ExprTokenType {
    EXPR_TOKEN_NUM,
    EXPR_TOKEN_OPERATOR,
    EXPR_TOKEN_FUNCTION,
    EXPR_TOKEN_LPAREN,
    EXPR_TOKEN_RPAREN,
    EXPR_TOKEN_LBRACKET,
    EXPR_TOKEN_RBRACKET,
    EXPR_TOKEN_LBRACE,
    EXPR_TOKEN_RBRACE,
} ExprTokenType;

typedef enum ExprOpcode {
    EXPR_OP_NONE = 0,
    EXPR_OP_PUSH,
    EXPR_OP_POS,
    EXPR_OP_NEG,

    EXPR_OP_ADD,
    EXPR_OP_SUB,
    EXPR_OP_MUL,
    EXPR_OP_DIV,
    EXPR_OP_MOD,
    EXPR_OP_POW,
    EXPR_OP_FACT,

    EXPR_OP_EQ,
    EXPR_OP_LT,
    EXPR_OP_GT,
    EXPR_OP_NE,
    EXPR_OP_LE,
    EXPR_OP_GE,

    EXPR_OP_SIN,
    EXPR_OP_COS,
    EXPR_OP_TAN,
    EXPR_OP_COT,
    EXPR_OP_SEC,
    EXPR_OP_CSC,

    EXPR_OP_ASIN,
    EXPR_OP_ACOS,
    EXPR_OP_ATAN,
    EXPR_OP_ACOT,
    EXPR_OP_ASEC,
    EXPR_OP_ACSC,

    EXPR_OP_LOG,
    EXPR_OP_LN,
    EXPR_OP_EXP,
    EXPR_OP_SQRT,
    EXPR_OP_CBRT,
    EXPR_OP_ABS,
    EXPR_OP_FLOOR,
    EXPR_OP_CEIL,
} ExprOpcode;

typedef struct ExprToken {
    ExprTokenType type;
    ExprOpcode op;  // EXPR_OP_NONE for brackets, EXPR_OP_PUSH for NUM
    int start;
    int len;
    double value;
} ExprToken;

List expr_tokenize(const char* input, int size, List* errors);
