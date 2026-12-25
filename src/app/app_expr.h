#pragma once
#include "app_ui.h"

typedef struct AppExpression {
    AppLog log;
} AppExpression;

void app_expression_draw(
    const AppExpression* expression, TermSize size, TermInput* input);
void app_expression_submit(AppExpression* expression, TermInput* input);
