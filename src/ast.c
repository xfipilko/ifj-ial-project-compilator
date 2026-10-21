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

/* ---------- Memory cleanup helpers ---------- */

static void free_expr(AstExpr *expr);
static void free_expr_list(AstExpr *expr);
static void free_stmt(AstStmt *stmt);
static void free_stmt_list(AstStmt *stmt);
static void free_params(AstParam *param);
static void free_func(AstFunc *func);

/**
 * @brief Frees a single expression node and its subtrees
 * @param expr Expression node to free
 */
static void free_expr(AstExpr *expr) {
    if (expr == NULL) {
        return;
    }
    switch (expr->kind) {
    case AST_EXPR_STRING:
        free(expr->as.str_val);
        break;
    case AST_EXPR_ID:
        free(expr->as.name);
        break;
    case AST_EXPR_UNARY:
        free_expr(expr->as.unary.operand);
        break;
    case AST_EXPR_BINARY:
        free_expr(expr->as.binary.left);
        free_expr(expr->as.binary.right);
        break;
    case AST_EXPR_CALL:
        free(expr->as.call.name);
        free_expr_list(expr->as.call.args);
        break;
    case AST_EXPR_INT:
    case AST_EXPR_DOUBLE:
    case AST_EXPR_UNIT:
        break;
    }
    free(expr);
}

/**
 * @brief Frees a linked list of expressions
 * @param expr First expression in list
 */
static void free_expr_list(AstExpr *expr) {
    while (expr != NULL) {
        AstExpr *next = expr->next;
        free_expr(expr);
        expr = next;
    }
}

/**
 * @brief Frees a single statement node and its nested components
 * @param stmt Statement node to free
 */
static void free_stmt(AstStmt *stmt) {
    if (stmt == NULL) {
        return;
    }
    switch (stmt->kind) {
    case AST_STMT_VARDEF:
        free(stmt->as.var_def.name);
        free_expr(stmt->as.var_def.init);
        break;
    case AST_STMT_ASSIGN:
        free(stmt->as.assign.name);
        free_expr(stmt->as.assign.value);
        break;
    case AST_STMT_RETURN:
        free_expr(stmt->as.ret.value);
        break;
    case AST_STMT_IF:
        free_expr(stmt->as.if_stmt.cond);
        free_stmt_list(stmt->as.if_stmt.then_block);
        free_stmt_list(stmt->as.if_stmt.else_block);
        break;
    case AST_STMT_WHILE:
        free_expr(stmt->as.while_stmt.cond);
        free_stmt_list(stmt->as.while_stmt.body);
        break;
    case AST_STMT_EXPR:
        free_expr(stmt->as.expr);
        break;
    }
    free(stmt);
}

/**
 * @brief Frees a linked list of statements
 * @param stmt First statement in list
 */
static void free_stmt_list(AstStmt *stmt) {
    while (stmt != NULL) {
        AstStmt *next = stmt->next;
        free_stmt(stmt);
        stmt = next;
    }
}

/**
 * @brief Frees a linked list of function parameters
 * @param param First parameter in list
 */
static void free_params(AstParam *param) {
    while (param != NULL) {
        AstParam *next = param->next;
        free(param->name);
        free(param);
        param = next;
    }
}

/**
 * @brief Frees a function node, its parameters, and body statements
 * @param func Function node to free
 */
static void free_func(AstFunc *func) {
    if (func == NULL) {
        return;
    }
    free(func->name);
    free_params(func->params);
    free_stmt_list(func->body);
    free(func);
}

/**
 * @brief Frees the whole syntax tree including all functions and statements
 * @param program Program root to free
 */
void ast_program_free(AstProgram *program) {
    if (program == NULL) {
        return;
    }
    AstFunc *func = program->functions;
    while (func != NULL) {
        AstFunc *next = func->next;
        free_func(func);
        func = next;
    }
    free(program);
}
