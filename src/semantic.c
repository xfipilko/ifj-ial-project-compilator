/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: semantic.c
 * Autor: Dominik Tatarko xtatard00
 * Popis: Semanticka analyza nad AST: registracia funkcii, kontrola prikazov, vyrazov a typov
 */

#include "semantic.h"
#include "error.h"
#include <string.h>

static int g_sem_err = 0;
static AstType g_fn_ret = AST_TYPE_NONE;

static AstType sem_fail(ErrorCode code) {
    if (g_sem_err == 0) {
        g_sem_err = code;
    }
    return AST_TYPE_NONE;
}

typedef struct {
    const char *name;
    AstType ret_type;
    AstParam *params;
    bool any_param;
} Builtin;

static AstParam prm_double = {.name = "value", .type = AST_TYPE_DOUBLE};
static AstParam prm_string = {.name = "value", .type = AST_TYPE_STRING};
static AstParam prm_int = {.name = "code", .type = AST_TYPE_INT};
static AstParam prm_substr[3] = {{.name = "value", .type = AST_TYPE_STRING, .next = &prm_substr[1]},
                                 {.name = "start", .type = AST_TYPE_INT, .next = &prm_substr[2]},
                                 {.name = "end", .type = AST_TYPE_INT}};
static AstParam prm_ord[2] = {{.name = "value", .type = AST_TYPE_STRING, .next = &prm_ord[1]},
                              {.name = "index", .type = AST_TYPE_INT}};

static const Builtin builtins[] = {
    {"print", AST_TYPE_UNIT, NULL, true},
    {"readLine", AST_TYPE_STRING, NULL, false},
    {"readInt", AST_TYPE_INT, NULL, false},
    {"readDouble", AST_TYPE_DOUBLE, NULL, false},
    {"toStr", AST_TYPE_STRING, NULL, true},
    {"readBoolean", AST_TYPE_BOOL, NULL, false},
    {"toInt", AST_TYPE_INT, &prm_double, false},
    {"strLength", AST_TYPE_INT, &prm_string, false},
    {"subStr", AST_TYPE_STRING, &prm_substr[0], false},
    {"ord", AST_TYPE_INT, &prm_ord[0], false},
    {"chr", AST_TYPE_STRING, &prm_int, false},
};

static bool sem_compatible(AstType to, AstType from) {
    return to == from || (to == AST_TYPE_DOUBLE && from == AST_TYPE_INT);
}

static bool sem_is_numeric(AstType t) { return t == AST_TYPE_INT || t == AST_TYPE_DOUBLE; }

/**
 * @brief Vrati posledny prikaz bloku
 * @param block Prvy prikaz bloku (nesmie byt NULL)
 * @return Posledny prikaz zapisany priamo v bloku
 */
static const AstStmt *sem_last_stmt(const AstStmt *block) {
    while (block->next != NULL) {
        block = block->next;
    }
    return block;
}

static AstType sem_builtin_member_type(AstType obj_type, const char *member_name) {
    if (member_name == NULL || obj_type == AST_TYPE_NONE) {
        return AST_TYPE_NONE;
    }

    if (strcmp(member_name, "toString") == 0) {
        return AST_TYPE_STRING;
    }

    if (strcmp(member_name, "floor") == 0) {
        return (obj_type == AST_TYPE_DOUBLE) ? AST_TYPE_DOUBLE : AST_TYPE_NONE;
    }

    if (strcmp(member_name, "toInt") == 0) {
        return (obj_type == AST_TYPE_DOUBLE) ? AST_TYPE_INT : AST_TYPE_NONE;
    }

    if (strcmp(member_name, "length") == 0) {
        return (obj_type == AST_TYPE_STRING) ? AST_TYPE_INT : AST_TYPE_NONE;
    }

    return AST_TYPE_NONE;
}

static AstType sem_ext_member_type(AstType obj_type, const char *member_name, SymTable *scope) {
    (void)obj_type;
    (void)member_name;
    (void)scope;

    return AST_TYPE_NONE;
}

/**
 * @brief Zisti, ci blok vzdy konci prikazom return
 * @param block Prvy prikaz bloku, NULL je chybajuca vetva (spravia sa ako ())
 * @return true ak kazda cesta cez posledne prikazy konci prikazom return
 */
static bool sem_block_returns(const AstStmt *block) {
    if (block == NULL) {
        return false;
    }
    const AstStmt *last = sem_last_stmt(block);
    if (last->kind == AST_STMT_RETURN) {
        return true;
    }
    if (last->kind == AST_STMT_IF) {
        return sem_block_returns(last->as.if_stmt.then_block) &&
               sem_block_returns(last->as.if_stmt.else_block);
    }
    return false;
}

static bool sem_is_zero_literal(const AstExpr *expr) {
    if (expr == NULL) {
        return false;
    }
    if (expr->kind == AST_EXPR_INT && expr->as.int_val == 0) {
        return true;
    }
    if (expr->kind == AST_EXPR_UNARY &&
        (expr->as.unary.op == AST_OP_NEG || expr->as.unary.op == AST_OP_POS)) {
        return sem_is_zero_literal(expr->as.unary.operand);
    }
    return false;
}

static int sem_check_block(AstStmt *block, SymTable *scope, AstType expected_return_type) {
    SymTable *inner = symtable_enter_scope(scope);
    if (inner == NULL) {
        return ERR_INTERNAL;
    }

    for (AstStmt *stmt = block; stmt != NULL; stmt = stmt->next) {
        int check = semantic_check_node(stmt, inner, expected_return_type);
        if (check != 0) {
            symtable_exit_scope(inner);
            return check;
        }
    }

    symtable_exit_scope(inner);
    return 0;
}

static AstType sem_block_result_type(const AstStmt *block, AstType expected_return_type);
static bool sem_if_stmt_result_type(const AstStmt *if_stmt, AstType expected_ret, AstType *out_type);

static bool sem_if_stmt_result_type(const AstStmt *if_stmt, AstType expected_ret, AstType *out_type) {
    if (if_stmt == NULL || if_stmt->kind != AST_STMT_IF || if_stmt->as.if_stmt.then_block == NULL ||
        if_stmt->as.if_stmt.else_block == NULL) {
        return false;
    }

    AstType then_t = sem_block_result_type(if_stmt->as.if_stmt.then_block, expected_ret);
    AstType else_t = sem_block_result_type(if_stmt->as.if_stmt.else_block, expected_ret);

    if (then_t == AST_TYPE_NONE || else_t == AST_TYPE_NONE) {
        return false;
    }

    if (then_t == else_t || sem_compatible(then_t, else_t)) {
        *out_type = then_t;
        return true;
    }
    if (sem_compatible(else_t, then_t)) {
        *out_type = else_t;
        return true;
    }

    return false;
}

static AstType sem_block_result_type(const AstStmt *block, AstType expected_return_type) {
    if (block == NULL) {
        return AST_TYPE_UNIT;
    }
    const AstStmt *last = sem_last_stmt(block);
    if (last->kind == AST_STMT_EXPR) {
        return (last->as.expr != NULL) ? last->as.expr->type : AST_TYPE_UNIT;
    }
    if (sem_block_returns(last)) {
        return (expected_return_type != AST_TYPE_NONE) ? expected_return_type : AST_TYPE_UNIT;
    }
    if (last->kind == AST_STMT_IF) {
        AstType nested = AST_TYPE_NONE;
        if (sem_if_stmt_result_type(last, expected_return_type, &nested)) {
            return nested;
        }
    }
    return AST_TYPE_UNIT;
}

static AstType semantic_check_if_expr(AstExpr *expr, SymTable *scope) {
    if (expr == NULL) {
        return AST_TYPE_NONE;
    }

    AstType cond_type = semantic_check_expr(expr->as.if_expr.cond, scope);
    if (g_sem_err != 0) {
        return AST_TYPE_NONE;
    }
    if (cond_type != AST_TYPE_BOOL) {
        return sem_fail(ERR_SEM_TYPE_COMPATIBLE);
    }

    if (expr->as.if_expr.else_block == NULL) {
        return sem_fail(ERR_SEM_TYPE_COMPATIBLE);
    }
    if (expr->as.if_expr.then_block == NULL) {
        return sem_fail(ERR_SEM_TYPE_COMPATIBLE);
    }

    int then_err = sem_check_block(expr->as.if_expr.then_block, scope, g_fn_ret);
    if (then_err != 0) {
        return sem_fail((ErrorCode)then_err);
    }

    int else_err = sem_check_block(expr->as.if_expr.else_block, scope, g_fn_ret);
    if (else_err != 0) {
        return sem_fail((ErrorCode)else_err);
    }

    AstType then_type = sem_block_result_type(expr->as.if_expr.then_block, g_fn_ret);
    AstType else_type = sem_block_result_type(expr->as.if_expr.else_block, g_fn_ret);

    if (then_type == else_type) {
        return expr->type = then_type;
    }
    if (sem_compatible(then_type, else_type)) {
        return expr->type = then_type;
    }
    if (sem_compatible(else_type, then_type)) {
        return expr->type = else_type;
    }

    return sem_fail(ERR_SEM_TYPE_COMPATIBLE);
}

/**
 * @brief Zisti, ci ma blok vysledok typu Unit
 * @param block Prvy prikaz bloku, NULL je chybajuca vetva s ()
 * @return true ak je vysledok bloku ()
 */
static bool sem_block_is_unit(const AstStmt *block) {
    if (block == NULL) {
        return true;
    }
    const AstStmt *last = sem_last_stmt(block);
    switch (last->kind) {
    case AST_STMT_EXPR:
        return last->as.expr->type == AST_TYPE_UNIT;
    case AST_STMT_IF:
        return sem_block_is_unit(last->as.if_stmt.then_block) &&
               sem_block_is_unit(last->as.if_stmt.else_block);
    case AST_STMT_RETURN:
        return false;
    default:

        return true;
    }
}

/**
 * @brief Overi vysledok tela funkcie (specifikacia 2.3, pravidla 2 az 4) a urci navratovy typ
 * @param declared Navratovy typ z hlavicky, AST_TYPE_NONE ak nebol uvedeny
 * @param body Prvy prikaz tela funkcie
 * @param result Sem sa zapise typ vysledku tela
 * @return 0 alebo kod chyby
 */
static int sem_check_body_result(AstType declared, const AstStmt *body, AstType *result) {
    if (body == NULL || declared == AST_TYPE_UNIT) {

        *result = AST_TYPE_UNIT;
        return 0;
    }
    const AstStmt *last = sem_last_stmt(body);

    AstType res = AST_TYPE_UNIT;
    if (last->kind == AST_STMT_EXPR) {
        res = last->as.expr->type;
    } else if (sem_block_returns(last)) {
        *result = declared;
        return 0;
    } else if (last->kind == AST_STMT_IF) {
        AstType if_res = AST_TYPE_NONE;
        if (sem_if_stmt_result_type(last, declared, &if_res)) {
            res = if_res;
        } else if (declared == AST_TYPE_NONE && sem_block_is_unit(last)) {
            res = AST_TYPE_UNIT;
        } else {
            return ERR_SEM_TYPE_COMPATIBLE;
        }
    }

    if (declared == AST_TYPE_NONE) {
        *result = res;
        return (res == AST_TYPE_NONE) ? ERR_SEM_TYPE_COMPATIBLE : 0;
    }

    *result = declared;
    return sem_compatible(declared, res) ? 0 : ERR_SEM_TYPE_COMPATIBLE;
}

static int semantic_register_functions(AstProgram *program, SymTable *global_table) {

    for (size_t i = 0; i < sizeof(builtins) / sizeof(builtins[0]); i++) {
        int count = 0;
        for (AstParam *p = builtins[i].params; p != NULL; p = p->next) {
            count++;
        }
        if (builtins[i].any_param) {
            count = 1;
        }

        SymbolData data = {0};
        data.name = (char *)builtins[i].name;
        data.type = builtins[i].ret_type;
        data.is_const = true;
        data.is_initialized = true;
        data.is_function = true;
        data.params = builtins[i].params;
        data.any_param = builtins[i].any_param;
        data.param_count = count;
        data.param_list_count = 1;

        if (!symtable_insert(global_table, builtins[i].name, data)) {
            return ERR_SEM_REDEFINED;
        }
    }

    AstFunc *f = program->functions;
    int main_count = 0;
    while (f != NULL) {
        SymbolData data = {0};
        data.name = f->name;
        data.type = f->ret_type;
        data.is_const = true;
        data.is_initialized = true;
        data.is_function = true;
        int count = 0;
        data.params = f->params;
        data.decl = f;
        data.param_count = count;
        AstParam *param = f->params;
        data.param_list_count = f->param_list_count;

        while (param != NULL) {
            count++;
            param = param->next;
        }

        if (f->is_main) {
            main_count++;
            if (main_count > 1) {
                return ERR_SEM_REDEFINED;
            }

            if (f->ret_type != AST_TYPE_NONE && f->ret_type != AST_TYPE_UNIT) {
                return ERR_SEM_TYPE_COMPATIBLE;
            }

            if (f->params != NULL) {
                return ERR_SEM_PRM_COUNT;
            }
        }

        data.param_count = count;

        if (!symtable_insert(global_table, f->name, data)) {
            return ERR_SEM_REDEFINED;
        }

        f = f->next;
    }

    if (main_count == 0) {
        return ERR_SEM_UNDEFINED;
    }

    return 0;
}

int semantic_analyze(AstProgram *program, SymTable *global_table) {
    g_sem_err = 0;
    g_fn_ret = AST_TYPE_NONE;

    if (program == NULL) {
        return 0;
    }

    return semantic_check_program(program, global_table);
}

int semantic_check_program(AstProgram *program, SymTable *scope) {
    AstFunc *currentFunc = program->functions;

    int reg = semantic_register_functions(program, scope);
    if (reg != 0) {
        return reg;
    }

    while (currentFunc != NULL) {
        int funcCheck = semantic_check_function(currentFunc, scope);
        if (funcCheck != 0) {
            return funcCheck;
        }
        currentFunc = currentFunc->next;
    }

    return 0;
}

int semantic_check_function(AstFunc *function, SymTable *scope) {
    if (function == NULL || scope == NULL) {
        return 0;
    }

    SymbolData *sym = symtable_search(scope, function->name);
    if (sym != NULL && sym->body_checked) {
        return 0;
    }
    if (sym != NULL) {
        sym->body_in_progress = true;
    }

    SymTable *local_scope = symtable_enter_scope(scope);
    if (local_scope == NULL) {
        if (sym != NULL) {
            sym->body_in_progress = false;
        }
        return ERR_INTERNAL;
    }

    AstParam *param = function->params;
    while (param != NULL) {
        SymbolData pdata = {0};
        pdata.name = param->name;
        pdata.type = param->type;
        pdata.is_const = true;
        pdata.is_initialized = true;

        if (!symtable_insert(local_scope, param->name, pdata)) {
            if (sym != NULL) {
                sym->body_in_progress = false;
            }
            symtable_exit_scope(local_scope);
            return ERR_SEM_REDEFINED;
        }
        param = param->next;
    }

    AstStmt *currentStmt = function->body;
    AstType expected_return_type = function->ret_type;

    AstType saved_ret = g_fn_ret;
    g_fn_ret = expected_return_type;

    while (currentStmt != NULL) {
        int nodeCheck = semantic_check_node(currentStmt, local_scope, expected_return_type);
        if (nodeCheck != 0) {
            g_fn_ret = saved_ret;
            if (sym != NULL) {
                sym->body_in_progress = false;
            }
            symtable_exit_scope(local_scope);
            return nodeCheck;
        }
        currentStmt = currentStmt->next;
    }
    g_fn_ret = saved_ret;

    AstType result = AST_TYPE_NONE;
    int body_check = sem_check_body_result(expected_return_type, function->body, &result);
    if (body_check != 0) {
        if (sym != NULL) {
            sym->body_in_progress = false;
        }
        symtable_exit_scope(local_scope);
        return body_check;
    }

    if (function->is_main && result != AST_TYPE_UNIT) {
        if (sym != NULL) {
            sym->body_in_progress = false;
        }
        symtable_exit_scope(local_scope);
        return ERR_SEM_TYPE_COMPATIBLE;
    }

    if (sym != NULL) {
        sym->type = result;
        sym->body_in_progress = false;
        sym->body_checked = true;
    }

    symtable_exit_scope(local_scope);
    return 0;
}

int semantic_check_node(AstStmt *stmt, SymTable *scope, AstType expected_return_type) {
    if (stmt == NULL) {
        return 0;
    }

    switch (stmt->kind) {
    case AST_STMT_VARDEF:
        return semantic_check_var_decl(stmt, scope);
    case AST_STMT_ASSIGN:
        return semantic_check_assign(stmt, scope);
    case AST_STMT_RETURN:
        return semantic_check_return(stmt, scope, expected_return_type);
    case AST_STMT_IF:
        return semantic_check_if(stmt, scope, expected_return_type);
    case AST_STMT_WHILE:
        return semantic_check_while(stmt, scope, expected_return_type);
    case AST_STMT_FOR:
        return semantic_check_for(stmt, scope, expected_return_type);
    case AST_STMT_EXPR:
        semantic_check_expr(stmt->as.expr, scope);
        return g_sem_err;
    default:
        return ERR_SEM_ELSE;
    }
}

int semantic_check_var_decl(AstStmt *stmt, SymTable *scope) {
    if (stmt == NULL) {
        return 0;
    }

    char *var_name = stmt->as.var_def.name;
    bool is_var = stmt->as.var_def.is_var;
    AstType declared_type = stmt->as.var_def.type;
    AstExpr *init_expr = stmt->as.var_def.init;

    AstType expr_type = AST_TYPE_NONE;

    if (init_expr != NULL) {
        expr_type = semantic_check_expr(init_expr, scope);
        if (g_sem_err != 0) {
            return g_sem_err;
        }

        if (declared_type == AST_TYPE_NONE) {
            if (expr_type == AST_TYPE_NONE) {
                return ERR_SEM_TYPE_COMPATIBLE;
            }
        } else if (!sem_compatible(declared_type, expr_type)) {
            return ERR_SEM_TYPE_COMPATIBLE;
        }
    }

    SymbolData data = {0};
    data.name = var_name;
    data.type = (declared_type != AST_TYPE_NONE) ? declared_type : expr_type;
    data.is_const = !is_var;
    data.is_initialized = (init_expr != NULL);

    bool insertedTrue = symtable_insert(scope, var_name, data);
    if (!insertedTrue) {
        return ERR_SEM_REDEFINED;
    }

    return 0;
}

int semantic_check_assign(AstStmt *stmt, SymTable *scope) {
    if (stmt == NULL) {
        return 0;
    }

    char *var_name = stmt->as.assign.name;
    AstExpr *expr = stmt->as.assign.value;
    AstType expr_type = semantic_check_expr(expr, scope);
    if (g_sem_err != 0) {
        return g_sem_err;
    }

    SymbolData *var_data = symtable_search(scope, var_name);
    if (var_data == NULL) {
        return ERR_SEM_UNDEFINED;
    }

    if (var_data->is_const) {
        return ERR_SEM_MUTABILITY;
    }

    if (!sem_compatible(var_data->type, expr_type)) {
        return ERR_SEM_TYPE_COMPATIBLE;
    }

    var_data->is_initialized = true;
    return 0;
}

int semantic_check_if(AstStmt *stmt, SymTable *scope, AstType expected_return_type) {
    if (stmt == NULL) {
        return 0;
    }

    AstExpr *cond = stmt->as.if_stmt.cond;
    AstType expr_type = semantic_check_expr(cond, scope);

    if (g_sem_err != 0) {
        return g_sem_err;
    }

    if (expr_type != AST_TYPE_BOOL) {
        return ERR_SEM_TYPE_COMPATIBLE;
    }

    if (stmt->as.if_stmt.then_block != NULL) {
        SymTable *then_table = symtable_enter_scope(scope);
        if (then_table == NULL) {
            return ERR_INTERNAL;
        }

        AstStmt *then_scope = stmt->as.if_stmt.then_block;
        while (then_scope != NULL) {
            int check_then = semantic_check_node(then_scope, then_table, expected_return_type);
            if (check_then != 0) {
                symtable_exit_scope(then_table);
                return check_then;
            }
            then_scope = then_scope->next;
        }
        symtable_exit_scope(then_table);
    } else {
        return ERR_SEM_ELSE;
    }

    if (stmt->as.if_stmt.else_block != NULL) {
        SymTable *else_table = symtable_enter_scope(scope);
        if (else_table == NULL) {
            return ERR_INTERNAL;
        }

        AstStmt *else_scope = stmt->as.if_stmt.else_block;
        while (else_scope != NULL) {
            int check_else = semantic_check_node(else_scope, else_table, expected_return_type);
            if (check_else != 0) {
                symtable_exit_scope(else_table);
                return check_else;
            }
            else_scope = else_scope->next;
        }
        symtable_exit_scope(else_table);
    }

    return 0;
}

int semantic_check_while(AstStmt *stmt, SymTable *scope, AstType expected_return_type) {
    if (stmt == NULL) {
        return 0;
    }

    AstExpr *cond = stmt->as.while_stmt.cond;
    AstType expr_type = semantic_check_expr(cond, scope);
    if (g_sem_err != 0) {
        return g_sem_err;
    }

    if (expr_type != AST_TYPE_BOOL) {
        return ERR_SEM_TYPE_COMPATIBLE;
    }

    return sem_check_block(stmt->as.while_stmt.body, scope, expected_return_type);
}

int semantic_check_for(AstStmt *stmt, SymTable *scope, AstType expected_return_type) {
    if (stmt == NULL) {
        return 0;
    }

    AstType start_type = semantic_check_expr(stmt->as.for_stmt.start_expr, scope);
    if (g_sem_err != 0) {
        return g_sem_err;
    }
    if (start_type != AST_TYPE_INT) {
        return ERR_SEM_TYPE_COMPATIBLE;
    }

    if (stmt->as.for_stmt.end_expr != NULL) {
        AstType end_type = semantic_check_expr(stmt->as.for_stmt.end_expr, scope);
        if (g_sem_err != 0) {
            return g_sem_err;
        }
        if (end_type != AST_TYPE_INT) {
            return ERR_SEM_TYPE_COMPATIBLE;
        }
    }

    if (stmt->as.for_stmt.step_expr != NULL) {
        AstExpr *step = stmt->as.for_stmt.step_expr;
        if (sem_is_zero_literal(step)) {
            return ERR_SEM_ELSE;
        }
        AstType step_type = semantic_check_expr(step, scope);
        if (g_sem_err != 0) {
            return g_sem_err;
        }
        if (step_type != AST_TYPE_INT) {
            return ERR_SEM_TYPE_COMPATIBLE;
        }
    }

    SymTable *for_scope = symtable_enter_scope(scope);
    if (for_scope == NULL) {
        return ERR_INTERNAL;
    }

    SymbolData var_data = {0};
    var_data.name = stmt->as.for_stmt.var_name;
    var_data.type = AST_TYPE_INT;
    var_data.is_const = true;
    var_data.is_initialized = true;

    if (!symtable_insert(for_scope, stmt->as.for_stmt.var_name, var_data)) {
        symtable_exit_scope(for_scope);
        return ERR_INTERNAL;
    }

    for (AstExpr *guard = stmt->as.for_stmt.guards; guard != NULL; guard = guard->next) {
        AstType guard_type = semantic_check_expr(guard, for_scope);
        if (g_sem_err != 0) {
            symtable_exit_scope(for_scope);
            return g_sem_err;
        }
        if (guard_type != AST_TYPE_BOOL) {
            symtable_exit_scope(for_scope);
            return ERR_SEM_TYPE_COMPATIBLE;
        }
    }

    int body_res = sem_check_block(stmt->as.for_stmt.body, for_scope, expected_return_type);
    symtable_exit_scope(for_scope);
    return body_res;
}

int semantic_check_return(AstStmt *stmt, SymTable *scope, AstType expected_return_type) {
    if (stmt == NULL) {
        return 0;
    }

    if (expected_return_type == AST_TYPE_NONE) {
        return ERR_SEM_TYPE_COMPATIBLE;
    }

    AstExpr *ret_value = stmt->as.ret.value;

    if (ret_value == NULL) {
        if (expected_return_type != AST_TYPE_UNIT && expected_return_type != AST_TYPE_NONE) {
            return ERR_SEM_ELSE;
        }
    } else {
        AstType expr_type = semantic_check_expr(ret_value, scope);
        if (g_sem_err != 0) {
            return g_sem_err;
        }

        if (expected_return_type != AST_TYPE_UNIT && !sem_compatible(expected_return_type, expr_type)) {
            return ERR_SEM_TYPE_COMPATIBLE;
        }
    }

    return 0;
}

AstType semantic_check_binary(AstExpr *expr, SymTable *scope) {
    if (expr == NULL) {
        return AST_TYPE_NONE;
    }

    AstType left_type = semantic_check_expr(expr->as.binary.left, scope);
    AstType right_type = semantic_check_expr(expr->as.binary.right, scope);

    if (g_sem_err != 0) {
        return AST_TYPE_NONE;
    }

    if (left_type == AST_TYPE_NONE || right_type == AST_TYPE_NONE) {
        return AST_TYPE_NONE;
    }

    if (left_type != right_type) {
        bool numeric_mix = (left_type == AST_TYPE_INT && right_type == AST_TYPE_DOUBLE) ||
                           (left_type == AST_TYPE_DOUBLE && right_type == AST_TYPE_INT);
        if (!numeric_mix) {
            return sem_fail(ERR_SEM_TYPE_COMPATIBLE);
        }
        left_type = AST_TYPE_DOUBLE;
    }

    bool numeric = sem_is_numeric(left_type);
    bool is_string = (left_type == AST_TYPE_STRING);

    switch (expr->as.binary.op) {
    case AST_OP_ADD:
        if (numeric || is_string) {
            return expr->type = left_type;
        }
        return sem_fail(ERR_SEM_TYPE_COMPATIBLE);

    case AST_OP_SUB:
    case AST_OP_MUL:
    case AST_OP_DIV:
        if (numeric) {
            return expr->type = left_type;
        }
        return sem_fail(ERR_SEM_TYPE_COMPATIBLE);

    case AST_OP_AND:
    case AST_OP_OR:
        if (left_type == AST_TYPE_BOOL) {
            return expr->type = AST_TYPE_BOOL;
        }
        return sem_fail(ERR_SEM_TYPE_COMPATIBLE);

    case AST_OP_LT:
    case AST_OP_LTE:
    case AST_OP_GT:
    case AST_OP_GTE:
        if (numeric || is_string) {
            return expr->type = AST_TYPE_BOOL;
        }
        return sem_fail(ERR_SEM_TYPE_COMPATIBLE);

    case AST_OP_EQ:
    case AST_OP_NEQ:
        return expr->type = AST_TYPE_BOOL;

    default:
        return AST_TYPE_NONE;
    }
}

AstType semantic_check_expr(AstExpr *expr, SymTable *scope) {
    if (expr == NULL) {
        return AST_TYPE_NONE;
    }
    switch (expr->kind) {
    case AST_EXPR_INT:
        return expr->type = AST_TYPE_INT;
    case AST_EXPR_DOUBLE:
        return expr->type = AST_TYPE_DOUBLE;
    case AST_EXPR_STRING:
        return expr->type = AST_TYPE_STRING;
    case AST_EXPR_UNIT:
        return expr->type = AST_TYPE_UNIT;
    case AST_EXPR_BOOL:
        return expr->type = AST_TYPE_BOOL;
    case AST_EXPR_ID: {
        SymbolData *var = symtable_search(scope, expr->as.name);
        if (var == NULL) {
            return sem_fail(ERR_SEM_UNDEFINED);
        }
        if (var->is_function) {
            if (var->param_list_count != 0) {
                return sem_fail(ERR_SEM_PRM_COUNT);
            }
            char *name = expr->as.name;
            expr->kind = AST_EXPR_CALL;
            expr->as.call.name = name;
            expr->as.call.args = NULL;
            expr->as.call.arg_list_count = 0;
            return semantic_check_call(expr, scope);
        }
        return expr->type = var->type;
    }
    case AST_EXPR_UNARY:
        return semantic_check_unary(expr, scope);
    case AST_EXPR_BINARY:
        return semantic_check_binary(expr, scope);
    case AST_EXPR_CALL:
        return semantic_check_call(expr, scope);
    case AST_EXPR_MEMBER:
        return semantic_check_member(expr, scope);
    case AST_EXPR_IF:
        return semantic_check_if_expr(expr, scope);
    default:
        return AST_TYPE_NONE;
    }
}

AstType semantic_check_call(AstExpr *call, SymTable *scope) {
    if (call == NULL) {
        return AST_TYPE_NONE;
    }

    SymbolData *callee = symtable_search(scope, call->as.call.name);
    if (callee == NULL || !callee->is_function) {
        return sem_fail(ERR_SEM_UNDEFINED);
    }

    if (call->as.call.arg_list_count != callee->param_list_count) {
        return sem_fail(ERR_SEM_PRM_COUNT);
    }

    int count = 0;
    const AstParam *param = callee->params;
    for (AstExpr *arg = call->as.call.args; arg != NULL; arg = arg->next) {
        AstType arg_type = semantic_check_expr(arg, scope);
        if (g_sem_err != 0) {
            return AST_TYPE_NONE;
        }

        count++;
        if (!callee->any_param && param != NULL) {
            if (arg->list_index != param->list_index) {
                return sem_fail(ERR_SEM_PRM_COUNT);
            }
            if (!sem_compatible(param->type, arg_type)) {
                return sem_fail(ERR_SEM_PRM_COUNT);
            }
            param = param->next;
        }
    }
    if (count != callee->param_count) {
        return sem_fail(ERR_SEM_PRM_COUNT);
    }

    if (callee->type == AST_TYPE_NONE) {
        if (callee->body_in_progress) {
            return sem_fail(ERR_SEM_TYPE_COMPATIBLE);
        }
        int infer = semantic_check_function(callee->decl, symtable_get_global(scope));
        if (infer != 0) {
            return sem_fail((ErrorCode)infer);
        }
    }
    return call->type = callee->type;
}

AstType semantic_check_member(AstExpr *expr, SymTable *scope) {
    if (expr == NULL) {
        return AST_TYPE_NONE;
    }

    AstType obj_type = semantic_check_expr(expr->as.member.object, scope);
    if (g_sem_err != 0) {
        return AST_TYPE_NONE;
    }
    if (obj_type == AST_TYPE_NONE) {
        return AST_TYPE_NONE;
    }

    const char *member_name = expr->as.member.member_name;
    if (member_name == NULL) {
        return sem_fail(ERR_SEM_TYPE_COMPATIBLE);
    }

    AstType builtin_type = sem_builtin_member_type(obj_type, member_name);
    if (builtin_type != AST_TYPE_NONE) {
        return expr->type = builtin_type;
    }

    AstType ext_type = sem_ext_member_type(obj_type, member_name, scope);
    if (ext_type != AST_TYPE_NONE) {
        return expr->type = ext_type;
    }

    return sem_fail(ERR_SEM_TYPE_COMPATIBLE);
}

AstType semantic_check_unary(AstExpr *expr, SymTable *scope) {
    if (expr == NULL) {
        return AST_TYPE_NONE;
    }

    AstType operand_type = semantic_check_expr(expr->as.unary.operand, scope);
    if (g_sem_err != 0) {
        return AST_TYPE_NONE;
    }

    // kontrola typu operandu pre unarny operator NOT
    if (expr->as.unary.op == AST_OP_NOT) {
        if (operand_type != AST_TYPE_BOOL) {
            return sem_fail(ERR_SEM_TYPE_COMPATIBLE);
        }
        return expr->type = AST_TYPE_BOOL;
    }

    if (!sem_is_numeric(operand_type)) {
        return sem_fail(ERR_SEM_TYPE_COMPATIBLE);
    }

    return expr->type = operand_type;
}