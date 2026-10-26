/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: codegen.c
 * Autor: Gruber Ales xgrubea00
 */

#include <stdbool.h>
#include <stdio.h>
#include "ast.h"

bool codegen_init(void)
{
    if (fputs(".IFJcode26\n", stdout) == EOF)
    {
        return false;
    }
    return fflush(stdout) != EOF;
}

/**
 * @brief Kontroluje, ci je dany typ vyrazu ciselny (int alebo float).
 * @param type Typ vyrazu.
 * @return true, ak je typ ciselny, false inak.
 */
static bool codegen_is_numeric_type(AstExprType type)
{
    return type == AST_EXPR_INT || type == AST_EXPR_FLOAT;
}

/**
 * @brief Kontroluje, ci je dany vyraz podporovany generatorom kodu.
 * @param expr Ukazovatel na vyraz.
 * @return true, ak je vyraz podporovany, false inak.
 */
static bool codegen_expression_is_supported(const AstExpr *expr)
{
    if (expr == NULL)
    {
        return false;
    }

    switch (expr->kind)
    {
    case AST_EXPR_INT:
    case AST_EXPR_DOUBLE:
    case AST_EXPR_STRING:
    case AST_EXPR_UNIT:
    case AST_EXPR_ID:
        return true;
    case AST_EXPR_UNARY:
        return (expr->as.unary.op == AST_OP_NEG || expr->as.unary.op == AST_OP_POS) && codegen_expression_is_supported(expr->as.unary.operand);
    case AST_EXPR_BINARY:
        switch (expr->as.binary.op)
        {
        case AST_OP_ADD:
        case AST_OP_SUB:
        case AST_OP_MUL:
        case AST_OP_DIV:
        case AST_OP_LT:
        case AST_OP_LTE:
        case AST_OP_GT:
        case AST_OP_GTE:
        case AST_OP_EQ:
        case AST_OP_NEQ:
            return codegen_expression_is_supported(expr->as.binary.left) && codegen_expression_is_supported(expr->as.binary.right);

        default:
            return false;
        }
    case AST_EXPR_CALL:
        if (expr->as.call.name == NULL)
        {
            return false;
        }
        for (const AstExpr *arg = expr->as.call.args; arg != NULL; arg = arg->next)
        {
            if (!codegen_expression_is_supported(arg))
            {
                return false;
            }
        }
        return true;

    default:
        return false;
    }
}