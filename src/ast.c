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

/**
 * @brief Duplicates a string using heap allocation
 * @param text Source string to duplicate
 * @return Pointer to newly allocated string copy
 */
char *ast_strdup(const char *text) {
    if (text == NULL) {
        return NULL;
    }
    size_t len = strlen(text);
    char *copy = malloc(len + 1);
    if (copy == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    memcpy(copy, text, len + 1);
    return copy;
}

/**
 * @brief Allocates and initializes a new program node
 * @return Pointer to allocated AstProgram node
 */
AstProgram *ast_program_new(void) {
    AstProgram *program = calloc(1, sizeof(AstProgram));
    if (program == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    return program;
}

/**
 * @brief Allocates and initializes a new function node
 * @param name Function name
 * @param line Line number in source code
 * @return Pointer to allocated AstFunc node
 */
AstFunc *ast_func_new(const char *name, int line) {
    AstFunc *func = calloc(1, sizeof(AstFunc));
    if (func == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    func->name = ast_strdup(name);
    func->line = line;
    func->ret_type = AST_TYPE_NONE;
    return func;
}

/**
 * @brief Allocates and initializes a new parameter node
 * @param name Parameter name
 * @param type Parameter data type
 * @return Pointer to allocated AstParam node
 */
AstParam *ast_param_new(const char *name, AstType type) {
    AstParam *param = calloc(1, sizeof(AstParam));
    if (param == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    param->name = ast_strdup(name);
    param->type = type;
    return param;
}
