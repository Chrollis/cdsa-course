#include "expr_parser.h"
#include <assert.h>
#include <string.h>

static bool expr_is_bracket_matched(const ExprToken* a, const ExprToken* b) {
    return (a->type == EXPR_TOKEN_LPAREN && b->type == EXPR_TOKEN_RPAREN) ||
           (a->type == EXPR_TOKEN_LBRACKET && b->type == EXPR_TOKEN_RBRACKET) ||
           (a->type == EXPR_TOKEN_LBRACE && b->type == EXPR_TOKEN_RBRACE);
}

static bool expr_validate_brackets(const List* tokens, List* errors) {
    assert(tokens != NULL && errors != NULL);
    List st = list_create(sizeof(ExprToken));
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
                list_push_back(&st, tok);
                break;
            case EXPR_TOKEN_RPAREN:
            case EXPR_TOKEN_RBRACKET:
            case EXPR_TOKEN_RBRACE:
                if (list_empty(&st)) {
                    expr_push_error(errors, EXPR_ERROR_UNMATCHED_BRACKET, tok->start, tok->len);
                    ok = false;
                } else {
                    if (expr_is_bracket_matched(st.tail->val, tok)) {
                        list_pop_back(&st);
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
    if (!list_empty(&st)) {
        ok = false;
        for (ListNode* st_cur = st.head; st_cur->next != NULL; st_cur = st_cur->next) {
            const ExprToken* tok = (const ExprToken*)st_cur->next->val;
            expr_push_error(errors, EXPR_ERROR_UNMATCHED_BRACKET, tok->start, tok->len);
        }
    }
    list_destroy(&st);
    return ok;
}

typedef struct ExprParser {
    const List* tokens;
    ListNode* cur;
    List* out;
    List* errors;
    const ExprToken* prev;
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
        expr_parser_take(p);
        if (!expr_parse_unary(p)) return false;
        expr_parser_emit(p, EXPR_OP_POW, 0.0);
    }
    return true;
}

static bool expr_parse_unary(ExprParser* p) {
    const ExprToken* tok = expr_parser_peek(p);
    if (tok != NULL && tok->type == EXPR_TOKEN_OPERATOR) {
        if (tok->op == EXPR_OP_ADD) {
            expr_parser_take(p);
            if (!expr_parse_unary(p)) return false;
            expr_parser_emit(p, EXPR_OP_POS, 0.0);
            return true;
        }
        if (tok->op == EXPR_OP_SUB) {
            expr_parser_take(p);
            if (!expr_parse_unary(p)) return false;
            expr_parser_emit(p, EXPR_OP_NEG, 0.0);
            return true;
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
        expr_push_error(p->errors, EXPR_ERROR_MISSING_OPERAND, 0, 0);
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
            const ExprToken* open = expr_parser_take(p);
            if (!expr_parse_comparison(p)) {
                return false;
            }
            const ExprToken* close = expr_parser_peek(p);
            if (close == NULL) {
                expr_push_error(p->errors, EXPR_ERROR_UNMATCHED_BRACKET, open->start, open->len);
                return false;
            }
            if (!expr_is_bracket_matched(open, close)) {
                expr_push_error(p->errors, EXPR_ERROR_UNMATCHED_BRACKET, close->start, close->len);
                return false;
            }
            expr_parser_take(p);
            return true;
        }
        case EXPR_TOKEN_FUNCTION:
            expr_parser_take(p);
            if (!expr_parse_primary(p)) {
                return false;
            }
            if (tok->op == EXPR_OP_LOG) {
                if (!expr_parse_primary(p)) {
                    return false;
                }
            }
            expr_parser_emit(p, tok->op, 0.0);
            return true;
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
