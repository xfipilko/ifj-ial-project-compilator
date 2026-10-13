/**
 * Projekt: Prekladač jazyka IFJ26
 * Súbor: expr_parser.h
 * Autor: Lupták Marek xluptam00
 */

#pragma once

#include "ast.h"
#include "error.h"
#include "scanner.h"

/**
 * Spracuje matematický, relačný alebo logický výraz pomocou precedenčnej analýzy
 * a vytvorí jeho syntaktický strom.
 *
 * @param current_token Ukazovateľ na token.
 *                      Vstup: Prvý token výrazu.
 *                      Výstup: Token, na ktorom sa výraz ukončil (napr. TOKEN_KW_THEN,
 *                              TOKEN_KW_DO, TOKEN_EOL), aby hlavný parser vedel pokračovať.
 * @return Koreň stromu výrazu (uvoľňuje sa spolu s celým stromom programu).
 *         Pri chybe sa prekladač ukončí cez error_exit, takže vrátený ukazovateľ je vždy platný.
 */
AstExpr *parse_expression(Token *current_token);
