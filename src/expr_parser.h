/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: expr_parser.h
 * Autor: Luptak Marek xluptam00
 * Popis: Rozhranie precedencneho parsera vyrazov (PSA) a stavba AST podstromov vyrazov
 */

/*
 * Vyuzitie AI nastrojov:
 *
 * - Nastroj/modely: GitHub Copilot Pro (rozne modely)
 *   Ucel: predovsetkym In-line suggestions pri pisani kodu a pomoc s doplnenim/upravou komentarov
 *         (bez explicitnych promptov / rozne kratke prompty).
 *
 * - Nastroj/model: Gemini 3.8 Flash
 *   Ucel: debugging, kontrola okrajovych pripadov a konzultacia drobnych uprav (rozne prompty).
 */

#pragma once

#include "ast.h"
#include "error.h"
#include "scanner.h"

// Funkcie precedencneho parsera vyrazov
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

/**
 * @brief Spracuje vyraz pomocou precedencnej syntaktickej analyzy a vytvori jeho AST podstrom.
 *
 * Podporovane rozsirenia:
 * - ++FUNEXP: volania funkcii f(a, b) v ramci vyrazu
 * - ++PARAMLISTS: viacnasobne zoznamy argumentov f(a)(b) (0-zoznamove volania riesi AST_EXPR_ID v semantike)
 * - ++VALMEM: pristup k clenom hodnot vyraz.id s najvyssou prioritou a lavou asociativitou
 * - ++EXTKW: volania rozsirujucich metod obj.metoda(a)(b)
 * - ++BOOLTHEN: literaly true/false, unarne ! a logicke binarne &&, ||
 * - ++CONTROL: if-vyrazy rekurzivne cez parse_if_expr a ukoncenie na to/until/by/if ci za BLOCK_END
 * - ++INTERPOLATEDS: interpolovane retazce s"..." rozklada uz scanner na '+' a volania toStr(...)
 *
 * @param current_token Ukazovatel na aktualny token.
 *                      Vstup: prvy token vyrazu.
 *                      Vystup: ukoncovaci token vyrazu (napr. TOKEN_KW_THEN, TOKEN_KW_DO,
 *                              TOKEN_EOL, to/until/by, if alebo zaciatok dalsieho prikazu za BLOCK_END).
 * @return Koren podstromu vyrazu (uvolnuje sa spolu s AST programu). Pri chybe ukonci preklad cez error_exit.
 */
AstExpr *parse_expression(Token *current_token);
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
