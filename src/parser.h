/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: parser.h
 * Autor: Bambura Filip xbambuf00
 * Popis: Hlavickovy subor pre syntakticku analyzu, obsahuje deklaraciu funkcie parser_parse
 */

/**
 * AI pomoc: Preklad komentarov v subore
 * Nastroj/Model: Claude Sonnet 5
 * Prompt: "Preloz vsetky komentare v ast a parser do slovenciny"
 */

/**
 * AI pomoc: Doplnanie a oprava komentarov v subore
 * Nastroj/Model: Github Copilot Inline Suggestions
 * Prompt: *bez promptu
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