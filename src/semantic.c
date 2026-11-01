/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: sematic.c
 * Autor: Dominik Tatarko xtatard00
*/

#include "semantic.h"


int semantic_analyze(AstProgram *program, SymTable *global_table){
    if(program == NULL){
        return 0;
    }

    return semantic_check_program(program, global_table);
}

int semantic_check_program(AstProgram *program, SymTable *scope){
    AstFunc *currentFunc = program->functions;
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
    if(function == NULL){
        return 0;
    }

    AstStmt *currentStmt = function->body;
    AstType expected_return_type = function->ret_type;

    while(currentStmt != NULL){
        int nodeCheck = semantic_check_node(currentStmt, scope, expected_return_type);
        if(nodeCheck != 0){
            return nodeCheck;
        }
        currentStmt = currentStmt->next;
    }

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
        case AST_STMT_EXPR:
            semantic_check_expr(stmt->as.expr, scope);
            return 0;
        default:
            return 1;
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
    }

    SymbolData data;
    data.name = var_name;
    data.type = (declared_type != AST_TYPE_NONE) ? declared_type : expr_type;
    data.is_const = !is_var;
    data.is_initialized = (init_expr != NULL);

    bool insertedTrue = symtable_insert(scope, var_name, data);
    if(!insertedTrue){
        return 1;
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

    SymbolData *var_data = symtable_search(scope, var_name);
    if(var_data == NULL){
        return 1;
    }

    if(var_data->is_const){
        return 1;
    }

    if(var_data->type != expr_type){
        return 1;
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

    if(expr_type != AST_TYPE_BOOL){
        return 1;
    }

    if(stmt->as.if_stmt.then_block != NULL){
        AstStmt *then_scope = stmt->as.if_stmt.then_block;
        while(then_scope != NULL){
            int check_then = semantic_check_node(then_scope, scope, expected_return_type);
            if(check_then != 0){
                return check_then;
            }
            then_scope = then_scope->next;
        }
    }
    else{
        return 1;
    }

    if(stmt->as.if_stmt.else_block != NULL){
        AstStmt *else_scope = stmt->as.if_stmt.else_block;
        while(else_scope != NULL){
            int check_else = semantic_check_node(else_scope, scope, expected_return_type);
            if(check_else != 0){
                return check_else;
            }
            else_scope = else_scope->next;
        }
    }

    return 0;
}

int semantic_check_while(AstStmt *stmt, SymTable *scope, AstType expected_return_type){
    if(stmt == NULL){
        return 0;
    }

    AstExpr *cond = stmt->as.while_stmt.cond;
    AstType expr_type = semantic_check_expr(cond, scope);

    if(expr_type != AST_TYPE_BOOL){
        return 1;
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
        return 1;
    }

    return 0;
}

int semantic_check_return(AstStmt *stmt, SymTable *scope, AstType expected_return_type){
    if(stmt == NULL){
        return 0;
    }

    AstExpr *ret_value = stmt->as.ret.value;

    if(ret_value == NULL){
        if(expected_return_type != AST_TYPE_UNIT && expected_return_type != AST_TYPE_NONE){
            return 1;
        }
    }

    else{
        AstType expr_type = semantic_check_expr(ret_value, scope);

        if(expr_type != expected_return_type){
            return 1;
        }
    }

    return 0;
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
                return AST_TYPE_NONE;
            }
            return expr->type = var->type;
            break;
        }  
        case AST_EXPR_UNARY:
            return AST_TYPE_NONE;
        case AST_EXPR_BINARY:
            return AST_TYPE_NONE;
        case AST_EXPR_CALL:
            return semantic_check_call(expr, scope);
        default:
            return AST_TYPE_NONE;
    }
}

AstType semantic_check_call(AstExpr *call, SymTable *scope){
    if(call == NULL){
        return AST_TYPE_NONE;
    }

    SymbolData *func_name = symtable_search(scope, call->as.call.name);
    if(func_name != NULL){ 
        return call->type = func_name->type;
    }
    return AST_TYPE_NONE;
}