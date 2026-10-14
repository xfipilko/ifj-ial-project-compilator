/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: sematic.h
 * Autor: Dominik Tatarko xtatard00
*/
#pragma once

/* ----------- Libraries --------------*/
#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include "error.h"
#include "symtable.h"
#include "ast.h"



/* ----------- Functions --------------*/

/**
 * @brief Main function of the sematic analyzer
 * @param root pointer to the root of the abstract syntax tree (AST)
 * @param global_teble pointer to the global symbol table
 * @return int returns 0, when everything is OK or returns 1, if the program ends with and error
*/
int semantic_analyze(AstProgam *program, SymTable *global_table);

/**
 * @brief Recursive dispatcher for individual nodes of the abstract syntax tree
 * @param node pointer to the current AST node to be processed
 * @param scope current scope (symbol table for the given block)
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
*/
int semantic_check_node(AstStmt *stmt, SymTable *scope);

/**
 * @brief Checks the overall program structure and the presence of @main
 * @param node pointer to the program node
 * @param scopel global scope
 * @return int returns 0, when everything is OK or returns 1, if the program ends with and error
*/
int semantic_check_program(AstProgram *program, SymTable *scope);

/**
 * @brief Checks a function definition, its parameters, and its return type
 * @param node pointer to the function definition node
 * @param scope parent scope (global)
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
*/
int semantic_check_function(AstFunc *func, SymTable *scope);

/**
 * @brief Checks variable declaration and initialization (val / var)
 * @param node pointer to the function definition node
 * @param scope current local scope
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
*/
int semantic_check_var_decl(AstStmt *stmt, SymTable *scope);

/**
 * @brief Checks value assignment to an existing variable
 * @param node pointer to the assignment node
 * @param scope current local scope
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
*/
int semantic_check_assign(AstStmt *stmt, SymTable *scope);

/**
 * @brief Checks the condition and bodies in a conditional branch (if-else)
 * @param node pointer to the conditional node
 * @param scope current local scope
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
*/
int semantic_check_if(AstStmt *stmt, SymTable *scope);

/**
 * @brief Checks the condition and body of a loop (while-do)
 * @param node Pointer to the loop node
 * @param scope current local scope
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
*/
int semantic_check_while(AstStmt *stmt, SymTable *scope);

/**
 * @brief Checks the return statement and its return value against the function signature
 * @param node pointer on the return statement node
 * @param scopel current local scope
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
*/
int semantic_check_return(AstStmt *stmt, SymTable *scope);

/**
 * @brief Checks operand types in an expression and evaluates its resulting type
 * @param expr Pointer to the expression node (from precedence analysis)
 * @param scope Current local scope
 * @return DataType returns the calculated data type of the expression (TYPE_INT, TYPE_DOUBLE, TYPE_STRING)
*/
DataType semantic_check_expr(AstExpr *expr, SymTable *scope);

/**
 * @brief Checks a function call (existence, number, and types of arguments)
 * @param call Pointer to the function call node
 * @param scope Current local scope
 * @return DataType Returne the return type of the called function
*/
DataType semantic_check_call(AstExpr, SymTable *scope);


#endif // SEMANTIC_H
