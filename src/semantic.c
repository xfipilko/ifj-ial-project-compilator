/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: semantic.c
 * Autor: Dominik Tatarko xtatard00
*/

#include "semantic.h"
#include "error.h"

static int g_sem_err = 0;

static AstType sem_fail(ErrorCode code){
    if(g_sem_err == 0){
        g_sem_err = code;
    }
    return AST_TYPE_NONE;
}

typedef struct {
    const char *name;
    AstType ret_type;
    int param_count;   
} Builtin;

static const Builtin builtins[] = {
    { "print",      AST_TYPE_UNIT,   1 },
    { "readLine",   AST_TYPE_STRING, 0 },
    { "readInt",    AST_TYPE_INT,    0 },
    { "readDouble", AST_TYPE_DOUBLE, 0 },
    { "toStr",      AST_TYPE_STRING, 1 },
    { "toInt",      AST_TYPE_INT,    1 },
    { "strLength",  AST_TYPE_INT,    1 },
    { "subStr",     AST_TYPE_STRING, 3 },
    { "ord",        AST_TYPE_INT,    2 },
    { "chr",        AST_TYPE_STRING, 1 },
};

static int semantic_register_functions(AstProgram *program, SymTable *global_table){
    
    for(size_t i=0; i<sizeof(builtins) / sizeof(builtins[0]); i++){
        SymbolData data = {0};
        data.name = (char *)builtins[i].name;
        data.type = builtins[i].ret_type;
        data.is_const = true;
        data.is_initialized = true;
        data.is_function = true;
        data.param_count = builtins[i].param_count;

        if(!symtable_insert(global_table, builtins[i].name, data)){
            return ERR_SEM_REDEFINED; 
        }
    }

    AstFunc *f = program->functions;
    int main_count = 0;
    while(f != NULL){
        SymbolData data = {0};
        data.name = f->name;
        data.type = f->ret_type;
        data.is_const = true;
        data.is_initialized = true;
        data.is_function = true;
        int count = 0;
        AstParam *param = f->params;

        while(param != NULL){
            count++;
            param = param->next;
        }

        if(f->is_main){
            main_count++;

            if(f->ret_type != AST_TYPE_UNIT){
                return ERR_SEM_TYPE_COMPATIBLE; 
            }

            if(f->params != NULL){
                return ERR_SEM_PRM_COUNT;
            }
        }
        
        data.param_count = count;

        if(!symtable_insert(global_table, f->name, data)){
                return ERR_SEM_REDEFINED;
        }
        
        f = f->next;
    }

    if(main_count == 0){
        return ERR_SEM_UNDEFINED;
    }

    

    return 0;
}


int semantic_analyze(AstProgram *program, SymTable *global_table){
    g_sem_err = 0;

    if(program == NULL){
        return 0;
    }

    return semantic_check_program(program, global_table);
}

int semantic_check_program(AstProgram *program, SymTable *scope){
    AstFunc *currentFunc = program->functions;

    int reg = semantic_register_functions(program, scope);
    if(reg != 0){
        return reg;
    }

    while(currentFunc != NULL){
        int funcCheck = semantic_check_function(currentFunc, scope);
        if(funcCheck != 0){
            return funcCheck;
        }
        currentFunc = currentFunc->next;
    }

    return 0;
}

int semantic_check_function(AstFunc *function, SymTable *scope){
    if(function == NULL || scope == NULL){
        return 0;
    }

    SymTable *local_scope = symtable_enter_scope(scope);
    if(local_scope == NULL){
        return ERR_INTERNAL;
    }

    AstParam *param = function->params;
    while(param != NULL){
        SymbolData pdata = {0};
        pdata.name = param->name;
        pdata.type = param->type;
        pdata.is_const = true;
        pdata.is_initialized = true;

        if(!symtable_insert(local_scope, param->name, pdata)){
            symtable_exit_scope(local_scope);
            return ERR_SEM_REDEFINED;
        }
        param = param->next;
    }


    AstStmt *currentStmt = function->body;
    AstType expected_return_type = function->ret_type;
    AstStmt *last = NULL;

    while(currentStmt != NULL){
        int nodeCheck = semantic_check_node(currentStmt, local_scope, expected_return_type);
        if(nodeCheck != 0){
            symtable_exit_scope(local_scope);
            return nodeCheck;
        }
        last = currentStmt;
        currentStmt = currentStmt->next;
    }

    if(last != NULL && last->kind == AST_STMT_EXPR && expected_return_type != AST_TYPE_UNIT
        && last->as.expr != NULL && last->as.expr->type != AST_TYPE_NONE && last->as.expr->type != expected_return_type){
            symtable_exit_scope(local_scope);
            return ERR_SEM_TYPE_COMPATIBLE;
        }

    symtable_exit_scope(local_scope);
    return 0;
}

int semantic_check_node(AstStmt *stmt, SymTable *scope, AstType expected_return_type){
    if(stmt == NULL){
        return 0;
    }

    switch (stmt->kind){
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


int semantic_check_var_decl(AstStmt *stmt, SymTable *scope){
    if(stmt == NULL){
        return 0;
    }

    char *var_name = stmt->as.var_def.name;
    bool is_var = stmt->as.var_def.is_var;
    AstType declared_type = stmt->as.var_def.type;
    AstExpr *init_expr = stmt->as.var_def.init;

    AstType expr_type = AST_TYPE_NONE;

    if(init_expr != NULL){
        expr_type = semantic_check_expr(init_expr, scope);
        if(g_sem_err != 0){
            return g_sem_err;
        }
    }

    if(declared_type != AST_TYPE_NONE && init_expr != NULL && expr_type != AST_TYPE_NONE){
        if((declared_type != expr_type) && !(declared_type == AST_TYPE_DOUBLE && expr_type == AST_TYPE_INT)){
            return ERR_SEM_TYPE_COMPATIBLE;
        }
    }

    SymbolData data = {0};
    data.name = var_name;
    data.type = (declared_type != AST_TYPE_NONE) ? declared_type : expr_type;
    data.is_const = !is_var;
    data.is_initialized = (init_expr != NULL);

    bool insertedTrue = symtable_insert(scope, var_name, data);
    if(!insertedTrue){
        return ERR_SEM_REDEFINED;
    }

    return 0;
}

int semantic_check_assign(AstStmt *stmt, SymTable *scope){
    if(stmt == NULL){
        return 0;
    }

    char *var_name = stmt->as.assign.name;
    AstExpr *expr = stmt->as.assign.value;
    AstType expr_type = semantic_check_expr(expr, scope);
    if(g_sem_err != 0){
        return g_sem_err;
    }

    SymbolData *var_data = symtable_search(scope, var_name);
    if(var_data == NULL){
        return ERR_SEM_UNDEFINED;
    }

    if(var_data->is_const){
        return ERR_SEM_MUTABILITY;
    }

    if(var_data->type != expr_type){
        return ERR_SEM_TYPE_COMPATIBLE;
    }

    var_data->is_initialized = true;
    return 0;
}

int semantic_check_if(AstStmt *stmt, SymTable *scope, AstType expected_return_type){
    if(stmt == NULL){
        return 0;
    }

    AstExpr *cond = stmt->as.if_stmt.cond;
    AstType expr_type = semantic_check_expr(cond, scope);

    if(g_sem_err != 0){
        return g_sem_err;
    }

    if(expr_type != AST_TYPE_BOOL){
        return ERR_SEM_TYPE_COMPATIBLE;
    }

    if(stmt->as.if_stmt.then_block != NULL){
        SymTable *then_table = symtable_enter_scope(scope);
        if(then_table == NULL){
            return ERR_INTERNAL;
        }

        AstStmt *then_scope = stmt->as.if_stmt.then_block;
        while(then_scope != NULL){
            int check_then = semantic_check_node(then_scope, then_table, expected_return_type);
            if(check_then != 0){
                symtable_exit_scope(then_table);
                return check_then;
            }
            then_scope = then_scope->next;
        }
        symtable_exit_scope(then_table);
    }
    else{
        return ERR_SEM_ELSE;
    }

    if(stmt->as.if_stmt.else_block != NULL){
        SymTable *else_table = symtable_enter_scope(scope);
        if(else_table == NULL){
            return ERR_INTERNAL;
        }

        AstStmt *else_scope = stmt->as.if_stmt.else_block;
        while(else_scope != NULL){
            int check_else = semantic_check_node(else_scope, else_table, expected_return_type);
            if(check_else != 0){
                symtable_exit_scope(else_table);
                return check_else;
            }
            else_scope = else_scope->next;
        }
        symtable_exit_scope(else_table);
    }

    return 0;
}

int semantic_check_while(AstStmt *stmt, SymTable *scope, AstType expected_return_type){
    if(stmt == NULL){
        return 0;
    }

    AstExpr *cond = stmt->as.while_stmt.cond;
    AstType expr_type = semantic_check_expr(cond, scope);

    if(g_sem_err != 0){
        return g_sem_err;
    }

    if(expr_type != AST_TYPE_BOOL){
        return ERR_SEM_TYPE_COMPATIBLE;
    }

    if(stmt->as.while_stmt.body != NULL){
        AstStmt *body_scope = stmt->as.while_stmt.body;
        while(body_scope != NULL){
            int check_then = semantic_check_node(body_scope, scope, expected_return_type);
            if(check_then != 0){
                return check_then;
            }
            body_scope = body_scope->next;
        }
    }
    else{
        return ERR_SEM_ELSE;
    }

    return 0;
}

int semantic_check_for(AstStmt *stmt, SymTable *scope, AstType expected_return_type){
    if(stmt == NULL){
        return 0;
    }

    if(stmt->as.for_stmt.start_expr != NULL){
        AstExpr *start_val = stmt->as.for_stmt.start_expr;
        AstType start_type = semantic_check_expr(start_val, scope);

        if(g_sem_err != 0){
            return g_sem_err;
        }

        if(start_type == AST_TYPE_NONE){
            return ERR_SEM_TYPE_COMPATIBLE;
        }
    }

    SymTable *for_scope = symtable_init();

    SymbolData var_data = {0};
    var_data.name = stmt->as.for_stmt.var_name;
    var_data.type = AST_TYPE_INT;
    var_data.is_const = false;
    var_data.is_initialized = true;

    bool inserted = symtable_insert(for_scope, stmt->as.for_stmt.var_name, var_data);
    if(!inserted){
        symtable_free(for_scope);
        return ERR_SEM_REDEFINED;
    }

    AstStmt *current_body = stmt->as.for_stmt.body;
    while(current_body != NULL){
        int check_res = semantic_check_node(current_body, for_scope, expected_return_type);
        if(check_res != 0){
            symtable_free(for_scope);
            return check_res;
        }
        current_body = current_body->next;
    }

    symtable_free(for_scope);
    
    return 0;
}

int semantic_check_return(AstStmt *stmt, SymTable *scope, AstType expected_return_type){
    if(stmt == NULL){
        return 0;
    }

    AstExpr *ret_value = stmt->as.ret.value;

    if(ret_value == NULL){
        if(expected_return_type != AST_TYPE_UNIT && expected_return_type != AST_TYPE_NONE){
            return ERR_SEM_ELSE;
        }
    }

    else{
        AstType expr_type = semantic_check_expr(ret_value, scope);
        if(g_sem_err != 0){
            return g_sem_err;
        }

        if(expected_return_type != AST_TYPE_UNIT && expr_type != expected_return_type){
            return ERR_SEM_TYPE_COMPATIBLE;
        }
    }

    return 0;
}

AstType semantic_check_binary(AstExpr *expr, SymTable *scope){
    if(expr == NULL){
        return AST_TYPE_NONE;
    }

    AstType left_type = semantic_check_expr(expr->as.binary.left, scope);
    AstType right_type = semantic_check_expr(expr->as.binary.right, scope);

    if(g_sem_err != 0){
        return AST_TYPE_NONE;
    }

    if(left_type == AST_TYPE_NONE || right_type == AST_TYPE_NONE){
        return AST_TYPE_NONE;
    }

    //semantic error
    if(left_type != right_type){
        bool numeric_mix = (left_type == AST_TYPE_INT && right_type == AST_TYPE_DOUBLE)
                        || (left_type == AST_TYPE_DOUBLE && right_type == AST_TYPE_INT);
        if(!numeric_mix){
            return sem_fail(ERR_SEM_TYPE_COMPATIBLE);
        }
        left_type = AST_TYPE_DOUBLE;
    }

    if((expr->as.binary.op ==  AST_OP_SUB || expr->as.binary.op == AST_OP_MUL || expr->as.binary.op == AST_OP_DIV) && !(left_type == AST_TYPE_DOUBLE || left_type == AST_TYPE_INT)){
        return sem_fail(ERR_SEM_TYPE_COMPATIBLE);
    }

    switch (expr->as.binary.op){
        //comparable operations (returns BOOLEAN)
        case AST_OP_LT:
        case AST_OP_LTE:
        case AST_OP_GT:
        case AST_OP_GTE:
        case AST_OP_EQ:
        case AST_OP_NEQ:
            return expr->type = AST_TYPE_BOOL;
        
        //aritmetic operations (returns Type(INT, DOUBLE ...))
        case AST_OP_ADD:
        case AST_OP_SUB:
        case AST_OP_MUL:
        case AST_OP_DIV:
            return expr->type = left_type;

        default: 
            return AST_TYPE_NONE;
    }
}

AstType semantic_check_expr(AstExpr *expr, SymTable *scope){
    if(expr == NULL){
        return AST_TYPE_NONE;
    }
    switch(expr->kind){
        case AST_EXPR_INT:
            return expr->type = AST_TYPE_INT;
        case AST_EXPR_DOUBLE:
            return expr->type = AST_TYPE_DOUBLE;
        case AST_EXPR_STRING: 
            return expr->type = AST_TYPE_STRING;
        case AST_EXPR_UNIT:
            return expr->type = AST_TYPE_UNIT;
        case AST_EXPR_ID:{
            SymbolData *var = symtable_search(scope, expr->as.name);
            if(var == NULL) {
                return sem_fail(ERR_SEM_UNDEFINED);
            }
            return expr->type = var->type;
            break;
        }  
        case AST_EXPR_UNARY:
            return AST_TYPE_NONE;
        case AST_EXPR_BINARY:
            return semantic_check_binary(expr, scope);
        case AST_EXPR_CALL:
            return semantic_check_call(expr, scope);
        case AST_EXPR_MEMBER:
            return semantic_check_member(expr, scope);
        default:
            return AST_TYPE_NONE;
    }
}

AstType semantic_check_call(AstExpr *call, SymTable *scope){
    if(call == NULL){
        return AST_TYPE_NONE;
    }

    SymbolData *func_name = symtable_search(scope, call->as.call.name);

    if(func_name == NULL){ 
        return sem_fail(ERR_SEM_UNDEFINED);
    }

    int count = 0;
    AstExpr *arg = call->as.call.args;
    while(arg != NULL){
        count++;
        arg = arg->next;
    }

    if(count != func_name->param_count){
        return sem_fail(ERR_SEM_PRM_COUNT); 
    }

    
    return call->type = func_name->type;
}

AstType semantic_check_member(AstExpr *expr, SymTable *scope){
    if(expr == NULL){
        return AST_TYPE_NONE;
    }

    AstType obj_type = semantic_check_expr(expr->as.member.object, scope);
    if(obj_type == AST_TYPE_NONE){
        return AST_TYPE_NONE;
    }

    return expr->type = AST_TYPE_NONE;
}