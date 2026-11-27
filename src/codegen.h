/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: codegen.h
 * Autor: Gruber Ales xgrubea00
 * Popis: Hlavickovy subor generatora cieloveho kodu IFJcode26
 */

#pragma once

#include "ast.h"
#include <stdbool.h>

/**
 * @brief Hlavna funkcia generatora: prejde cely AST strom a vygeneruje IFJcode26 na stdout.
 *
 * @param program Ukazovatel na koren AST stromu.
 * @return true pri uspechu, false pri chybe zapisu alebo neplatnom AST.
 */
bool codegen_generate(const AstProgram *program);
