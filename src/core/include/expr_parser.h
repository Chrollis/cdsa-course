#pragma once
#include <stdbool.h>
#include "expr_error.h"
#include "expr_lexer.h"

// Grammar (recursive descent, precedence from low to high):
//
//   expr           := comparison
//   comparison     := additive ( comparison_op additive )?   // non-associative
//   additive       := multiplicative ( ('+' | '-') multiplicative )*
//   multiplicative := unary ( ('*' | '/' | '%') unary
//                           | implicit_mul unary )*
//   unary          := ('+' | '-') unary | power
//   power          := postfix ( '^' unary )?                 // right-associative
//   postfix        := primary ( '!' )*
//   primary        := NUM | CONSTANT
//                   | '(' expr ')' | '[' expr ']' | '{' expr '}'
//                   | FUNCTION primary
//                   | LOG primary primary
//
// Notable rules:
//   - Tokenizer emits '+' and '-' as EXPR_OP_ADD / EXPR_OP_SUB. Only the parser
//     reinterprets a prefix one as EXPR_OP_POS / EXPR_OP_NEG. Consecutive
//     unary signs such as "--2" and "+-2" are allowed and associate right.
//   - '^' parses its right operand through unary, so "2^-3" works and
//     "2^3^2" means 2^(3^2).
//   - Unary '-' is parsed through power, so "-2^2" means -(2^2).
//   - A no-parentheses FUNCTION consumes exactly one primary: "sin2" is
//     sin(2). Function application associates right, so both "sin(cos2)" and
//     "sin cos2" (spaces separate the function names) are nested calls.
//     The function result is a primary: "sin2^2" is (sin(2))^2.
//   - LOG is binary and consumes two consecutive primaries. Parentheses are
//     optional around either argument because a bracket group is itself a
//     primary: "log2(8)", "log(2)(8)" and, with spacing to separate the
//     primaries, "log2 8" can all reach this rule. Whether input reaches the
//     parser is decided by lexer/validation; the parser accepts any two valid
//     primaries after LOG.
//   - Implicit multiplication is inserted only when a parsed NUM operand is
//     immediately followed by a CONSTANT or FUNCTION token:
//       "2PI"   -> 2 * PI
//       "2sin2" -> 2 * sin(2)
//     NUM-NUM, CONSTANT-NUM, CONSTANT-CONSTANT, FUNCTION-FUNCTION and
//     number/bracket adjacency require an explicit '*'.
//   - Comparison operators ("=", "==", "!=", "<", "<=", ">", ">=") are
//     non-associative: at most one comparison per comparison expression.
//     Single '=' and '==' are both EXPR_OP_EQ after tokenization.
//   - '!' is postfix factorial; "!=" has already been tokenized as EXPR_OP_NE.
//
// Expression output is postfix order: operands/constants emit
// EXPR_OP_PUSH with their value, brackets emit no instruction, and each
// operator/function is appended after its operands. The returned List owns
// ExprInstruction elements and is destroyed by the caller; syntax errors are
// appended to errors with source start/len spans.
typedef struct ExprInstruction {
    ExprOpcode op;
    double value;  // only for EXPR_OP_PUSH
} ExprInstruction;

List expr_parse(const List* tokens, List* errors);
