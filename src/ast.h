/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: ast.h
 * Autor: Bambura Filip xbambuf00
 */

#pragma once

#include <stdbool.h>

/* ---------- Types ---------- */

/** Data types. AST_TYPE_NONE means "not written in the source / not known yet". */
typedef enum {
    AST_TYPE_NONE,
    AST_TYPE_INT,
    AST_TYPE_DOUBLE,
    AST_TYPE_STRING,
    AST_TYPE_UNIT,
    AST_TYPE_BOOL /* result of a comparison, not a declarable type in the base assignment */
} AstType;

/* ---------- Expressions ---------- */

typedef enum {
    AST_OP_ADD,
    AST_OP_SUB,
    AST_OP_MUL,
    AST_OP_DIV,
    AST_OP_LT,
    AST_OP_LTE,
    AST_OP_GT,
    AST_OP_GTE,
    AST_OP_EQ,
    AST_OP_NEQ,
    AST_OP_NEG, /* unary minus */
    AST_OP_POS  /* unary plus */
} AstOp;

typedef enum {
    AST_EXPR_INT,    /* Int literal */
    AST_EXPR_DOUBLE, /* Double literal */
    AST_EXPR_STRING, /* String literal */
    AST_EXPR_UNIT,   /* the literal () */
    AST_EXPR_ID,     /* variable name */
    AST_EXPR_UNARY,  /* -a, +a */
    AST_EXPR_BINARY, /* a + b, a < b, ... */
    AST_EXPR_CALL    /* f(arg1, arg2) */
} AstExprKind;

typedef struct AstExpr AstExpr;

struct AstExpr {
    AstExprKind kind;
    int line;     /* source line, used in error messages */
    AstType type; /* filled in by semantic analysis, AST_TYPE_NONE until then */
    union {
        int int_val;
        double double_val;
        char *str_val; /* AST_EXPR_STRING */
        char *name;    /* AST_EXPR_ID */
        struct {
            AstOp op;
            AstExpr *operand;
        } unary;
        struct {
            AstOp op;
            AstExpr *left;
            AstExpr *right;
        } binary;
        struct {
            char *name;
            AstExpr *args;
        } call; /* args: first argument, others via next */
    } as;
    AstExpr *next; /* next argument in a call, NULL otherwise */
};

/* ---------- Statements ---------- */

typedef enum {
    AST_STMT_VARDEF, /* val / var */
    AST_STMT_ASSIGN, /* x = expr */
    AST_STMT_RETURN,
    AST_STMT_IF,
    AST_STMT_WHILE,
    AST_STMT_EXPR /* expression or call used as a statement */
} AstStmtKind;

typedef struct AstStmt AstStmt;

struct AstStmt {
    AstStmtKind kind;
    int line;
    union {
        struct {
            char *name;
            bool is_var;
            AstType type;
            AstExpr *init;
        } var_def; /* is_var: var / val */
        struct {
            char *name;
            AstExpr *value;
        } assign;
        struct {
            AstExpr *value;
        } ret; /* value is NULL for a bare "return" */
        struct {
            AstExpr *cond;
            AstStmt *then_block;
            AstStmt *else_block;
        } if_stmt;
        struct {
            AstExpr *cond;
            AstStmt *body;
        } while_stmt;
        AstExpr *expr;
    } as;
    AstStmt *next; /* next statement in the same block, NULL for the last one */
};

/* ---------- Functions and program ---------- */

typedef struct AstParam {
    char *name;
    AstType type;
    struct AstParam *next;
} AstParam;

typedef struct AstFunc {
    char *name;
    AstParam *params; /* NULL for () */
    AstType ret_type; /* AST_TYPE_NONE if not written in the header */
    bool is_main;     /* annotated with @main */
    AstStmt *body;    /* first statement, never NULL */
    int line;
    struct AstFunc *next;
} AstFunc;

typedef struct {
    AstFunc *functions; /* first function, others via next */
} AstProgram;

/* ---------- Functions ---------- */

/** Allocates a zeroed expression node. Terminates through error_exit (99) when malloc fails. */
AstExpr *ast_expr_new(AstExprKind kind, int line);

/** Allocates a zeroed statement node. Terminates through error_exit (99) when malloc fails. */
AstStmt *ast_stmt_new(AstStmtKind kind, int line);

/** Frees the whole tree including all strings. */
void ast_program_free(AstProgram *program);

/** Prints the tree to stderr in a readable form (for debugging). */
void ast_print(const AstProgram *program);

/**
 * @brief Duplicates a string using heap allocation
 * @param text Source string to duplicate
 * @return Pointer to newly allocated string copy
 */
char *ast_strdup(const char *text);

/**
 * @brief Allocates and initializes a new program node
 * @return Pointer to allocated AstProgram node
 */
AstProgram *ast_program_new(void);

/**
 * @brief Allocates and initializes a new function node
 * @param name Function name
 * @param line Line number in source code
 * @return Pointer to allocated AstFunc node
 */
AstFunc *ast_func_new(const char *name, int line);

/**
 * @brief Allocates and initializes a new parameter node
 * @param name Parameter name
 * @param type Parameter data type
 * @return Pointer to allocated AstParam node
 */
AstParam *ast_param_new(const char *name, AstType type);
