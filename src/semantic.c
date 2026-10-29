/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: sematic.c
 * Autor: Dominik Tatarko xtatard00
*/

#include "semantic.h"


int semantic_analyze(ASTNode *program, SymTable global_table){
    if(program == NULL){
        return 0;
    }

    return semantic_check_program(program, gloabal_table);
}

int semantic_check_program(AstProgram *program, SymTable scope){
    ASTFunc *currentFunc = program->functions;
    while(currentFunc != NULL){
        int funcCheck = semantic_check_function(currentFunc, scope);
        if(funcCheck != 0){
            return funcCheck;
        }
        currentFunc = currentFunc->next;
    }

    return 0;
}

int semantic_check_function(AstFunc *function, SymTable scope){
    ASTFunc *currentStmt = function->body;
    while(currentStmt != NULL){
        int nodeCheck = semantic_check_node(currentNode, scope)
        if(nodeCheck != 0){
            return nodCheck;
        }
        currentNode = currentNode->next;
    }

    return 0;
}

int semantic_check_node(AstStmt *stmt, SymTable scope){
    if(stmt == NULL){
        return 0;
    }

    switch (stmt->kind){
        case AST_STMT_VARDEF:
            return semantic_check_var_decl(stmt, scope);
        case AST_STMT_ASSIGN: 
            return semantic_check_assign(stmt, scope);
        case AST_STMT_RETURN:
            return semantic_check_return(stmt, scope);
        case AST_STMT_IF:
            return semantic_check_if(stmt, scope);
        case AST_STMT_WHILE: 
            return semantic_check_while(stmt, scope);
        case AST_STMT_EXPR:
            semantic_check_expr(stmt->as.exp, scope);
            return 0;
        default:
            return 1;
    }
}


int semantic_check_var_decl(AstStmt *stmt, SymTable scope){
    if(stmt == NULL){
        return 0;
    }

    char *var_name = stmt->as.var_def.name;
    bool is_var = stmt->as.var_def.is_var;
    AstType declared_type = stmt->as.var_def.type;
    AstType *init_expr = stmt->as.var_def.init;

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

int semantic_check_assign(AstStmt *stmt, SymTable scope){
    if(stmt == NULL){
        return 0;
    }

    char *var_name = stmt->as.assign.name;
    AstExpr *expr = stmt->as.assing.value;
    AstType expr_type = semantic_check_expr(expr, scope);

    SymbolData *var_data = symtable_search(scope, var_name);
    if(var_data == NULL){
        return 1;
    }

    if(!var_data.is_var){
        return 1;
    }

    if(var_data.type != expr_type){
        return 1;
    }

    var_data.is_initialized = true;
    return 0;
}

int semantic_check_if(AstStmt *stmt, SymTable scope){
    return 0;
}

int semantic_check_while(AstStmt *stmt, SymTable scope){
    return 0;
}

int semantic_check_return(AstStmt *stmt, SymTable scope){
    return 0;
}

AstType semantic_check_expr(ExprNode *expr, SymTable scope){
    return AST_TYPE_NONE;
}

AstType semantic_check_call(CallNode *call, SymTable scope){
    return AST_TYPE_NONE;
}