/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: codegen.h
 * Autor: Gruber Ales xgrubea00
 */

#pragma once

#include "ast.h"
#include <stdbool.h>

/**
 * @brief Inicializuje generator kodu a vypise hlavicku .IFJcode26 na stdout.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
bool codegen_init(const char *main_function_name);

/**
 *
 */
bool codegen_end(void);

/**
 * @brief Vygeneruje podporovany ciselny vyraz a porovnanie cisel na datovy zasobnik.
 * @param expr Korenny uzol vyrazu.
 * @return true pri uspechu, false pri nepodporovanom vyraze alebo chybe zapisu.
 */
bool codegen_generate_expression(const AstExpr *expr);

/**
 * @brief Hlavna funkcia generatora: prejde cely AST strom a vygeneruje IFJcode26 na stdout.
 * @param program Ukazovatel na koren AST stromu.
 */
void codegen_generate(const AstProgram *program);

/**
 * @brief Vygeneruje kod pre vstavane funkcie IFJ26 (print, readInt, ...)
 */
void codegen_gen_builtin_functions(void);

/**
 * @brief uvolni pamat a ukoncenie prace generatora kodu.
 */
void codegen_cleanup(void);