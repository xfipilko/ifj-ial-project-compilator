/**
 * Projekt: Prekladač jazyka IFJ26
 * Súbor: expr_parser.h
 * Autor: Lupták Marek xluptam00
 */

#pragma once

#include "error.h"
#include "scanner.h"

/**
 * Spracuje matematický, relačný alebo logický výraz pomocou precedenčnej analýzy.
 *
 * @param current_token Ukazovateľ na token.
 *                      Vstup: Prvý token výrazu.
 *                      Výstup: Token, na ktorom sa výraz ukončil (napr. TOKEN_KW_THEN,
 *                              TOKEN_KW_DO, TOKEN_EOL), aby hlavný parser vedel pokračovať.
 * @return ERR_OK pri úspešnom spracovaní výrazu, alebo príslušný ErrorCode pri chybe.
 */
int parse_expression(Token *current_token);
