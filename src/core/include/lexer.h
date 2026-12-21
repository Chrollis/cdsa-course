#pragma once

typedef enum ExprTokenType {
    EXPR_TOKEN_DECIMAL,
    EXPR_TOKEN_BINARY,
    EXPR_TOKEN_OCTAL,
    EXPR_TOKEN_HEXADECIMAL,
    EXPR_TOKEN_CONSTANT,
    EXPR_TOKEN_OPERATOR,
    EXPR_TOKEN_FUNCTION,
    EXPR_TOKEN_BRACKET,
    EXPR_TOKEN_INVALID,
} ExprTokenType;

typedef struct ExprToken {
    ExprTokenType type;
    int start;
    int length;
} ExprToken;

// Scan exactly one token starting at input[start] (start must be < size).
// Leading whitespace is not skipped. Returns the cursor immediately after the
// token. A known invalid lexeme (unknown identifier, malformed prefix, unknown
// character) is returned as one EXPR_TOKEN_INVALID token with its span.
int expr_token_scan_once(const char* input, int size, int start, ExprToken* out);

// Skip ASCII whitespace starting at input[start] and return the next cursor.
// start may equal size.
int expr_token_scan_space(const char* input, int size, int start);
