/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: sematic.h
 * Autor: Dominik Tatarko xtatard00
*/
#pragma once

/* ----------- Libraries --------------*/
#include "ast.h"
#include "error.h"
#include "symtable.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* ----------- Functions --------------*/

/**
 * @brief Main function of the sematic analyzer
 * @param program pointer to the root of the abstract syntax tree (AST)
 * @param global_table pointer to the global symbol table
 * @return int returns 0, when everything is OK or returns 1, if the program ends with and error
 */
int semantic_analyze(AstProgram *program, SymTable *global_table);

/**
 * @brief Recursive dispatcher for individual nodes of the abstract syntax tree
 * @param stmt pointer to the current AST node to be processed
 * @param scope current scope (symbol table for the given block)
 * @param expected_return_type expected return type of the current function
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
 */
int semantic_check_node(AstStmt *stmt, SymTable *scope, AstType expected_return_type);

/**
 * @brief Checks the overall program structure and the presence of @main
 * @param program pointer to the program node
 * @param scopel global scope
 * @return int returns 0, when everything is OK or returns 1, if the program ends with and error
 */
int semantic_check_program(AstProgram *program, SymTable *scope);

/**
 * @brief Checks a function definition, its parameters, and its return type
 * @param function pointer to the function definition node
 * @param scope parent scope (global)
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
 */
int semantic_check_function(AstFunc *function, SymTable *scope);

/**
 * @brief Checks variable declaration and initialization (val / var)
 * @param stmt pointer to the function definition node
 * @param scope current local scope
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
 */
int semantic_check_var_decl(AstStmt *stmt, SymTable *scope);

/**
 * @brief Checks value assignment to an existing variable
 * @param stmt pointer to the assignment node
 * @param scope current local scope
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
 */
int semantic_check_assign(AstStmt *stmt, SymTable *scope);

/**
 * @brief Checks the condition and bodies in a conditional branch (if-else)
 * @param stmt pointer to the conditional node
 * @param scope current local scope
 * @param expected_return_type expected return type of the current function
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
 */
int semantic_check_if(AstStmt *stmt, SymTable *scope, AstType expected_return_type);

/**
 * @brief Checks the condition and body of a loop (while-do)
 * @param stmt Pointer to the loop node
 * @param scope current local scope
 * @param expected_return_type expected return type of the current function
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
 */
int semantic_check_while(AstStmt *stmt, SymTable *scope, AstType expected_return_type);

/**
 * @brief Checks the return statement and its return value against the function signature
 * @param stmt pointer on the return statement node
 * @param scopel current local scope
 * @param expected_return_type expected return type of the current function
 * @return int Returns 0, when everything is OK or returns 1, if the program ends with and error
 */
int semantic_check_return(AstStmt *stmt, SymTable *scope, AstType expected_return_type);

/**
 * @brief Checks operand types in an expression and evaluates its resulting type
 * @param expr Pointer to the expression node (from precedence analysis)
 * @param scope Current local scope
 * @return DataType returns the calculated data type of the expression (TYPE_INT, TYPE_DOUBLE, TYPE_STRING)
 */
AstType semantic_check_expr(AstExpr *expr, SymTable *scope);

/**
 * @brief Checks a function call (existence, number, and types of arguments)
 * @param call Pointer to the function call node
 * @param scope Current local scope
 * @return DataType Returns the return type of the called function
 */
AstType semantic_check_call(AstExpr *call, SymTable *scope);

int semantic_check_for(AstStmt *stmt, SymTable *scope, AstType expected_return_type);
AstType semantic_check_member(AstExpr *expr, SymTable *scope);

/**
 * @brief Skontroluje unarny vyraz (unarne + a -)
 * @param expr Vyraz s unarnym operatorom
 * @param scope Aktualny rozsah platnosti
 * @return Typ operandu (operator typ nemeni), alebo AST_TYPE_NONE pri chybe
 */
AstType semantic_check_unary(AstExpr *expr, SymTable *scope);