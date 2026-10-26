/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: codegen.c
 * Autor: Gruber Ales xgrubea00
 */

#include <stdbool.h>
#include <stdio.h>

bool codegen_init(void)
{
    if (fputs(".IFJcode26\n", stdout) == EOF)
    {
        return false;
    }
    return fflush(stdout) != EOF;
}

static bool codegen_is_numeric_type(AstExprType type)
{
    return type == AST_EXPR_INT || type == AST_EXPR_FLOAT;
}
