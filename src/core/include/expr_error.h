#pragma once
#include "list.h"

// Error code shared by the lexer/tokenizer and parser stages.
typedef enum ExprErrorCode {
    EXPR_ERROR_NONE = 0,
    EXPR_ERROR_INVALID_CHARACTER,
    EXPR_ERROR_INVALID_NUMBER,
    EXPR_ERROR_UNKNOWN_IDENTIFIER,
    EXPR_ERROR_UNEXPECTED_TOKEN,
    EXPR_ERROR_UNMATCHED_BRACKET,
    EXPR_ERROR_MISSING_OPERAND,
    EXPR_ERROR_TRAILING_OPERATOR,
    EXPR_ERROR_INVALID_FUNCTION_CALL,
    EXPR_ERROR_TOO_DEEP,
} ExprErrorCode;

// start/len are a slice of the original expression. The caller maps code to
// a human-readable message.
typedef struct ExprError {
    ExprErrorCode code;
    int start;
    int len;
} ExprError;

void expr_push_error(List* errors, ExprErrorCode code, int start, int len);
