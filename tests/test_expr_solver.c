#include "expr_solver.h"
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

static int check_solve(const char* input, double expected) {
    const int size = (int)strlen(input);
    List errors = list_create(sizeof(ExprError));
    List tokens = expr_tokenize(input, size, &errors);
    CHECK(list_size(&errors) == 0);

    List program = expr_parse(&tokens, &errors);
    CHECK(list_size(&errors) == 0);
    CHECK(list_size(&program) > 0);

    double result = expr_solve(&program);
    if (isnan(expected)) {
        CHECK(isnan(result));
    } else if (isinf(expected)) {
        CHECK(isinf(result) && (result > 0) == (expected > 0));
    } else {
        CHECK(fabs(result - expected) <= 1e-12);
    }

    list_destroy(&program);
    list_destroy(&tokens);
    list_destroy(&errors);
    return 0;
}

int main(void) {
    {
        CHECK(check_solve("2+3*4", 14.0) == 0);
        CHECK(check_solve("(2+3)*4", 20.0) == 0);
        CHECK(check_solve("-2^2", -4.0) == 0);
        CHECK(check_solve("2^-3", 0.125) == 0);
        CHECK(check_solve("2^3^2", 512.0) == 0);
    }

    {
        CHECK(check_solve("3!", 6.0) == 0);
        CHECK(check_solve("3!!", 720.0) == 0);
        CHECK(check_solve("5%2", 1.0) == 0);
    }

    {
        CHECK(check_solve("2PI", 2.0 * 3.1415926535898) == 0);
        CHECK(check_solve("2sin0", 0.0) == 0);
        CHECK(check_solve("sin(cos0)", sin(cos(0.0))) == 0);
        CHECK(check_solve("sin cos0", sin(cos(0.0))) == 0);
        CHECK(check_solve("sin2^2", sin(2.0) * sin(2.0)) == 0);
    }

    {
        CHECK(check_solve("log2(8)", 3.0) == 0);
        CHECK(check_solve("log(2)(8)", 3.0) == 0);
        CHECK(check_solve("log2 8", 3.0) == 0);
        CHECK(check_solve("log(10)(100)", 2.0) == 0);
        CHECK(check_solve("ln(E)", 1.0) == 0);
        CHECK(check_solve("exp(0)", 1.0) == 0);
        CHECK(check_solve("sqrt(9)", 3.0) == 0);
        CHECK(check_solve("cbrt(8)", 2.0) == 0);
        CHECK(check_solve("abs(-3)", 3.0) == 0);
        CHECK(check_solve("floor(1.9)", 1.0) == 0);
        CHECK(check_solve("ceil(1.1)", 2.0) == 0);
    }

    {
        CHECK(check_solve("sin0", 0.0) == 0);
        CHECK(check_solve("cos0", 1.0) == 0);
        CHECK(check_solve("tan0", 0.0) == 0);
        CHECK(check_solve("cot(PI/4)", 1.0) == 0);
        CHECK(check_solve("sec(0)", 1.0) == 0);
        CHECK(check_solve("csc(PI/2)", 1.0) == 0);
        CHECK(check_solve("asin(0)", 0.0) == 0);
        CHECK(check_solve("acos(1)", 0.0) == 0);
        CHECK(check_solve("atan(1)", 3.1415926535898 / 4.0) == 0);
        CHECK(check_solve("acot(1)", 3.1415926535898 / 4.0) == 0);
        CHECK(check_solve("asec(1)", 0.0) == 0);
        CHECK(check_solve("acsc(1)", 3.1415926535898 / 2.0) == 0);
    }

    {
        CHECK(check_solve("2<3", 1.0) == 0);
        CHECK(check_solve("2>3", 0.0) == 0);
        CHECK(check_solve("2=2", 1.0) == 0);
        CHECK(check_solve("2==3", 0.0) == 0);
        CHECK(check_solve("2!=3", 1.0) == 0);
        CHECK(check_solve("2<=2", 1.0) == 0);
        CHECK(check_solve("3>=4", 0.0) == 0);
    }

    return 0;
}
