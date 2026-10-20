/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: ast.c
 * Autor: Bambura Filip xbambuf00
 */

#include "ast.h"
#include "error.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Allocates and initializes a new expression node
 * @param kind Kind of expression node to create
 * @param line Line number in source code
 * @return Pointer to allocated AstExpr node
 */
AstExpr *ast_expr_new(AstExprKind kind, int line) {
    AstExpr *expr = calloc(1, sizeof(AstExpr));
    if (expr == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    expr->kind = kind;
    expr->line = line;
    expr->type = AST_TYPE_NONE;
    return expr;
}

/**
 * @brief Allocates and initializes a new statement node
 * @param kind Kind of statement node to create
 * @param line Line number in source code
 * @return Pointer to allocated AstStmt node
 */
AstStmt *ast_stmt_new(AstStmtKind kind, int line) {
    AstStmt *stmt = calloc(1, sizeof(AstStmt));
    if (stmt == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    stmt->kind = kind;
    stmt->line = line;
    return stmt;
}
