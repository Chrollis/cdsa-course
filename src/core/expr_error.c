#include "expr_error.h"
#include <assert.h>
#include <stdlib.h>

void expr_push_error(List* errors, ExprErrorCode code, int start, int len) {
    assert(errors != NULL && errors->elem_size == sizeof(ExprError));
    ExprError error = {
        .code = code,
        .start = start,
        .len = len,
    };
    list_push_back(errors, &error);
}