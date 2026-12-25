#include "expr_parser.h"
#include <assert.h>
#include <string.h>
#include "vector.h"

static bool expr_is_bracket_matched(const ExprToken* a, const ExprToken* b) {
    return (a->type == EXPR_TOKEN_LPAREN && b->type == EXPR_TOKEN_RPAREN) ||
           (a->type == EXPR_TOKEN_LBRACKET && b->type == EXPR_TOKEN_RBRACKET) ||
           (a->type == EXPR_TOKEN_LBRACE && b->type == EXPR_TOKEN_RBRACE);
}

static bool expr_validate_brackets(const List* tokens, List* errors) {
    assert(tokens != NULL && errors != NULL);
    Vector st = vector_create(sizeof(const ExprToken*));
    bool ok = true;
    for (ListNode* cur = tokens->head; cur->next != NULL; cur = cur->next) {
        const ExprToken* tok = (const ExprToken*)cur->next->val;
        switch (tok->type) {
            case EXPR_TOKEN_NUM:
            case EXPR_TOKEN_CONSTANT:
            case EXPR_TOKEN_OPERATOR:
            case EXPR_TOKEN_FUNCTION:
                continue;
            case EXPR_TOKEN_LPAREN:
            case EXPR_TOKEN_LBRACKET:
            case EXPR_TOKEN_LBRACE:
                vector_push_back(&st, &tok);
                break;
            case EXPR_TOKEN_RPAREN:
            case EXPR_TOKEN_RBRACKET:
            case EXPR_TOKEN_RBRACE:
                if (vector_empty(&st)) {
                    expr_push_error(errors, EXPR_ERROR_UNMATCHED_BRACKET, tok->start, tok->len);
                    ok = false;
                } else {
                    const ExprToken* top = *(const ExprToken* const*)vector_back(&st);
                    if (expr_is_bracket_matched(top, tok)) {
                        vector_pop_back(&st);
                    } else {
                        expr_push_error(errors, EXPR_ERROR_UNMATCHED_BRACKET, tok->start, tok->len);
                        ok = false;
                    }
                }

                break;
            default:
                assert(false);
                break;
        }
    }
    if (!vector_empty(&st)) {
        ok = false;
        while (!vector_empty(&st)) {
            const ExprToken* tok = *(const ExprToken* const*)vector_back(&st);
            expr_push_error(errors, EXPR_ERROR_UNMATCHED_BRACKET, tok->start, tok->len);
            vector_pop_back(&st);
        }
    }
    vector_destroy(&st);
    return ok;
}

#define EXPR_MAX_PARSE_DEPTH 256

typedef struct ExprParser {
    const List* tokens;
    ListNode* cur;
    List* out;
    List* errors;
    const ExprToken* prev;
    int depth;
} ExprParser;

static const ExprToken* expr_parser_peek(const ExprParser* p) {
    return p->cur != NULL ? (const ExprToken*)p->cur->val : NULL;
}

static const ExprToken* expr_parser_take(ExprParser* p) {
    assert(p->cur != NULL);
    const ExprToken* tok = (const ExprToken*)p->cur->val;
    p->cur = p->cur->next;
    p->prev = tok;
    return tok;
}

static void expr_parser_emit(ExprParser* p, ExprOpcode op, double value) {
    ExprInstruction ins = {
        .op = op,
        .value = value,
    };
    list_push_back(p->out, &ins);
}

static bool expr_parser_enter(ExprParser* p, const ExprToken* tok) {
    if (p->depth >= EXPR_MAX_PARSE_DEPTH) {
        expr_push_error(
            p->errors, EXPR_ERROR_TOO_DEEP, tok != NULL ? tok->start : 0, tok != NULL ? tok->len : 0);
        return false;
    }
    p->depth += 1;
    return true;
}

static void expr_parser_leave(ExprParser* p) {
    assert(p->depth > 0);
    p->depth -= 1;
}

static bool expr_parse_primary(ExprParser* p);

static bool expr_parse_postfix(ExprParser* p) {
    if (!expr_parse_primary(p)) {
        return false;
    }

    while (true) {
        const ExprToken* tok = expr_parser_peek(p);
        if (tok == NULL) break;
        if (tok->type != EXPR_TOKEN_OPERATOR || tok->op != EXPR_OP_FACT) {
            break;
        }

        expr_parser_take(p);
        expr_parser_emit(p, EXPR_OP_FACT, 0.0);
    }

    return true;
}

static bool expr_parse_unary(ExprParser* p);

static bool expr_parse_power(ExprParser* p) {
    if (!expr_parse_postfix(p)) {
        return false;
    }

    const ExprToken* tok = expr_parser_peek(p);
    if (tok != NULL && tok->type == EXPR_TOKEN_OPERATOR && tok->op == EXPR_OP_POW) {
        if (!expr_parser_enter(p, tok)) return false;
        expr_parser_take(p);
        bool ok = expr_parse_unary(p);
        if (ok) expr_parser_emit(p, EXPR_OP_POW, 0.0);
        expr_parser_leave(p);
        return ok;
    }
    return true;
}

static bool expr_parse_unary(ExprParser* p) {
    const ExprToken* tok = expr_parser_peek(p);
    if (tok != NULL && tok->type == EXPR_TOKEN_OPERATOR) {
        if (tok->op == EXPR_OP_ADD) {
            if (!expr_parser_enter(p, tok)) return false;
            expr_parser_take(p);
            bool ok = expr_parse_unary(p);
            if (ok) expr_parser_emit(p, EXPR_OP_POS, 0.0);
            expr_parser_leave(p);
            return ok;
        }
        if (tok->op == EXPR_OP_SUB) {
            if (!expr_parser_enter(p, tok)) return false;
            expr_parser_take(p);
            bool ok = expr_parse_unary(p);
            if (ok) expr_parser_emit(p, EXPR_OP_NEG, 0.0);
            expr_parser_leave(p);
            return ok;
        }
    }
    return expr_parse_power(p);
}

static bool expr_parse_multiplicative(ExprParser* p) {
    if (!expr_parse_unary(p)) return false;

    while (true) {
        const ExprToken* tok = expr_parser_peek(p);
        if (tok == NULL) break;
        if (tok->type == EXPR_TOKEN_OPERATOR &&
            (tok->op == EXPR_OP_MUL || tok->op == EXPR_OP_DIV || tok->op == EXPR_OP_MOD)) {
            expr_parser_take(p);
            if (!expr_parse_unary(p)) return false;
            expr_parser_emit(p, tok->op, 0.0);
            continue;
        }
        if (p->prev != NULL && p->prev->type == EXPR_TOKEN_NUM &&
            (tok->type == EXPR_TOKEN_FUNCTION || tok->type == EXPR_TOKEN_CONSTANT)) {
            if (!expr_parse_unary(p)) return false;
            expr_parser_emit(p, EXPR_OP_MUL, 0.0);
            continue;
        }
        break;
    }
    return true;
}

static bool expr_parse_additive(ExprParser* p) {
    if (!expr_parse_multiplicative(p)) return false;

    while (true) {
        const ExprToken* tok = expr_parser_peek(p);
        if (tok == NULL) break;
        if (tok->type == EXPR_TOKEN_OPERATOR && (tok->op == EXPR_OP_ADD || tok->op == EXPR_OP_SUB)) {
            expr_parser_take(p);
            if (!expr_parse_multiplicative(p)) return false;
            expr_parser_emit(p, tok->op, 0.0);
            continue;
        }
        break;
    }
    return true;
}

static bool expr_parse_comparison(ExprParser* p) {
    if (!expr_parse_additive(p)) return false;

    const ExprToken* tok = expr_parser_peek(p);
    if (tok != NULL && tok->type == EXPR_TOKEN_OPERATOR) {
        switch (tok->op) {
            case EXPR_OP_EQ:
            case EXPR_OP_LT:
            case EXPR_OP_GT:
            case EXPR_OP_NE:
            case EXPR_OP_LE:
            case EXPR_OP_GE:
                expr_parser_take(p);
                if (!expr_parse_additive(p)) return false;
                expr_parser_emit(p, tok->op, 0.0);
                break;
            default:
                break;
        }
    }
    return true;
}

static bool expr_parse_primary(ExprParser* p) {
    const ExprToken* tok = expr_parser_peek(p);
    if (tok == NULL) {
        int start = 0;
        if (p->prev != NULL) start = p->prev->start + p->prev->len;
        expr_push_error(p->errors, EXPR_ERROR_MISSING_OPERAND, start, 0);
        return false;
    }

    switch (tok->type) {
        case EXPR_TOKEN_NUM:
        case EXPR_TOKEN_CONSTANT:
            expr_parser_take(p);
            expr_parser_emit(p, EXPR_OP_PUSH, tok->value);
            return true;
        case EXPR_TOKEN_LPAREN:
        case EXPR_TOKEN_LBRACKET:
        case EXPR_TOKEN_LBRACE: {
            const ExprToken* open = tok;
            if (!expr_parser_enter(p, open)) {
                return false;
            }
            expr_parser_take(p);
            bool ok = expr_parse_comparison(p);
            if (ok) {
                const ExprToken* close = expr_parser_peek(p);
                if (close == NULL) {
                    expr_push_error(p->errors, EXPR_ERROR_UNMATCHED_BRACKET, open->start, open->len);
                    ok = false;
                } else if (!expr_is_bracket_matched(open, close)) {
                    expr_push_error(p->errors, EXPR_ERROR_UNMATCHED_BRACKET, close->start, close->len);
                    ok = false;
                } else {
                    expr_parser_take(p);
                }
            }
            expr_parser_leave(p);
            return ok;
        }
        case EXPR_TOKEN_FUNCTION: {
            if (!expr_parser_enter(p, tok)) {
                return false;
            }
            expr_parser_take(p);
            bool ok = expr_parse_primary(p);
            if (ok && tok->op == EXPR_OP_LOG) {
                ok = expr_parse_primary(p);
            }
            if (ok) expr_parser_emit(p, tok->op, 0.0);
            expr_parser_leave(p);
            return ok;
        }
        default:
            expr_push_error(p->errors, EXPR_ERROR_UNEXPECTED_TOKEN, tok->start, tok->len);
            return false;
    }
}

List expr_parse(const List* tokens, List* errors) {
    assert(tokens != NULL && errors != NULL);

    List out = list_create(sizeof(ExprInstruction));

    if (!expr_validate_brackets(tokens, errors)) {
        return out;
    }

    ExprParser p = {
        .tokens = tokens,
        .cur = tokens->head->next,
        .out = &out,
        .errors = errors,
        .prev = NULL,
        .depth = 0,
    };

    if (!expr_parse_comparison(&p)) {
        return out;
    }

    const ExprToken* leftover = expr_parser_peek(&p);
    if (leftover != NULL) {
        expr_push_error(errors, EXPR_ERROR_UNEXPECTED_TOKEN, leftover->start, leftover->len);
    }

    return out;
}
