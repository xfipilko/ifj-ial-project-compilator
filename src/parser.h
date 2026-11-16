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
#include "scanner.h"

/**
 * Spracuje cely program nacitany scannerom a vytvori jeho syntakticky strom
 * Pred volanim musi byt scanner inicializovany (scanner_init)
 * Pri syntaktickej chybe sa prekladac ukonci cez error_exit (kod 2),
 * takze vrateny ukazovatel je vzdy platny strom
 * @return Koren syntaktickeho stromu (uvolni ho volajuci)
 */
AstProgram *parser_parse(void);

/**
 * @brief Spracuje if ako vyraz (if podmienka then vetva else vetva)
 * Vola ju expr_parser, ked na mieste operandu narazi na KW_IF
 * @param current_token Vstup: token KW_IF (zaciatok if-vyrazu)
 *                      Vystup: prvy token za if-vyrazom, patri volajucemu
 * @return Uzol AST_EXPR_IF (uvolni sa spolu s celym stromom programu)
 *         Pri syntaktickej chybe sa prekladac ukonci cez error_exit (kod 2)
 */
AstExpr *parse_if_expr(Token *current_token);