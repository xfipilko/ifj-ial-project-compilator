/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: parser.h
 * Autor: Bambura Filip xbambuf00
 */

/**
 * AI pomoc: Preklad komentarov v subore
 * Nastroj/Model: Claude Sonnet 5
 * Prompt: "Preloz vsetky komentare v ast a parser do slovenciny"
 */

#pragma once

#include "ast.h"

/**
 * Spracuje cely program nacitany scannerom a vytvori jeho syntakticky strom
 * Pred volanim musi byt scanner inicializovany (scanner_init)
 * Pri syntaktickej chybe sa prekladac ukonci cez error_exit (kod 2),
 * takze vrateny ukazovatel je vzdy platny strom
 * @return Koren syntaktickeho stromu (uvolni ho volajuci)
 */
AstProgram *parser_parse(void);