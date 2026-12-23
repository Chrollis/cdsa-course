#include "expr_solver.h"
#include <assert.h>
#include <math.h>
#include "vector.h"

static void expr_solver_push(Vector* stack, double value) {
    vector_push_back(stack, &value);
}

static double expr_solver_pop(Vector* stack) {
    assert(vector_size(stack) > 0);
    double value = *(const double*)vector_back(stack);
    vector_pop_back(stack);
    return value;
}

static double expr_apply_unary(ExprOpcode op, double a) {
    switch (op) {
        case EXPR_OP_POS:
            return a;
        case EXPR_OP_NEG:
            return -a;
        case EXPR_OP_FACT:
            return tgamma(a + 1.0);
        case EXPR_OP_SIN:
            return sin(a);
        case EXPR_OP_COS:
            return cos(a);
        case EXPR_OP_TAN:
            return tan(a);
        case EXPR_OP_COT:
            return 1.0 / tan(a);
        case EXPR_OP_SEC:
            return 1.0 / cos(a);
        case EXPR_OP_CSC:
            return 1.0 / sin(a);
        case EXPR_OP_ASIN:
            return asin(a);
        case EXPR_OP_ACOS:
            return acos(a);
        case EXPR_OP_ATAN:
            return atan(a);
        case EXPR_OP_ACOT:
            return atan(1.0 / a);
        case EXPR_OP_ASEC:
            return acos(1.0 / a);
        case EXPR_OP_ACSC:
            return asin(1.0 / a);
        case EXPR_OP_LN:
            return log(a);
        case EXPR_OP_EXP:
            return exp(a);
        case EXPR_OP_SQRT:
            return sqrt(a);
        case EXPR_OP_CBRT:
            return cbrt(a);
        case EXPR_OP_ABS:
            return fabs(a);
        case EXPR_OP_FLOOR:
            return floor(a);
        case EXPR_OP_CEIL:
            return ceil(a);
        default:
            assert(false);
            return 0.0;
    }
}

static double expr_apply_binary(ExprOpcode op, double a, double b) {
    switch (op) {
        case EXPR_OP_ADD:
            return a + b;
        case EXPR_OP_SUB:
            return a - b;
        case EXPR_OP_MUL:
            return a * b;
        case EXPR_OP_DIV:
            return a / b;
        case EXPR_OP_MOD:
            return fmod(a, b);
        case EXPR_OP_POW:
            return pow(a, b);
        case EXPR_OP_EQ:
            return a == b ? 1.0 : 0.0;
        case EXPR_OP_LT:
            return a < b ? 1.0 : 0.0;
        case EXPR_OP_GT:
            return a > b ? 1.0 : 0.0;
        case EXPR_OP_NE:
            return a != b ? 1.0 : 0.0;
        case EXPR_OP_LE:
            return a <= b ? 1.0 : 0.0;
        case EXPR_OP_GE:
            return a >= b ? 1.0 : 0.0;
        case EXPR_OP_LOG:
            return log(b) / log(a);
        default:
            assert(false);
            return 0.0;
    }
}

double expr_solve(const List* program) {
    assert(program != NULL && list_size(program) > 0);

    Vector stack = vector_create(sizeof(double));
    for (ListNode* node = program->head->next; node != NULL; node = node->next) {
        const ExprInstruction* ins = (const ExprInstruction*)node->val;
        if (ins->op == EXPR_OP_PUSH) {
            expr_solver_push(&stack, ins->value);
            continue;
        }

        double b = expr_solver_pop(&stack);
        switch (ins->op) {
            case EXPR_OP_POS:
            case EXPR_OP_NEG:
            case EXPR_OP_FACT:
            case EXPR_OP_SIN:
            case EXPR_OP_COS:
            case EXPR_OP_TAN:
            case EXPR_OP_COT:
            case EXPR_OP_SEC:
            case EXPR_OP_CSC:
            case EXPR_OP_ASIN:
            case EXPR_OP_ACOS:
            case EXPR_OP_ATAN:
            case EXPR_OP_ACOT:
            case EXPR_OP_ASEC:
            case EXPR_OP_ACSC:
            case EXPR_OP_LN:
            case EXPR_OP_EXP:
            case EXPR_OP_SQRT:
            case EXPR_OP_CBRT:
            case EXPR_OP_ABS:
            case EXPR_OP_FLOOR:
            case EXPR_OP_CEIL:
                expr_solver_push(&stack, expr_apply_unary(ins->op, b));
                break;
            default: {
                double a = expr_solver_pop(&stack);
                expr_solver_push(&stack, expr_apply_binary(ins->op, a, b));
                break;
            }
        }
    }

    assert(vector_size(&stack) == 1);
    double result = *(const double*)vector_back(&stack);
    vector_destroy(&stack);
    return result;
}
