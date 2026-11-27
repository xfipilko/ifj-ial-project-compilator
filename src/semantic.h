/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: sematic.h
 * Autor: Dominik Tatarko xtatard00
 */
#pragma once

/* ----------- Kniznice --------------*/
#include "ast.h"
#include "error.h"
#include "symtable.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* ----------- Funkcie --------------*/

/**
 * @brief Hlavna funkcia pre semanticku analyzu programu
 * @param program ukazovatel na koren AST programu
 * @param global_table ukazovatel na globalnu tabulku symbolov
 * @return int returns 0, when everything is OK or returns 1, if the program ends with and error
 */
int semantic_analyze(AstProgram *program, SymTable *global_table);

/**
 * @brief rekurzivni dispetcher pre individualne uzly z AST stromu
 * @param stmt ukazovatel na aktualny uzol AST, ktory bude kontrolovany
 * @param scope actualany rozsah platnosti (tabulka symbolov)
 * @param expected_return_type ocakvany vrateny typ z aktualnej funkcie
 * @return int vrati 0, ked vsetko je ok alebo returns 1, ak program konci s chybou
 */
int semantic_check_node(AstStmt *stmt, SymTable *scope, AstType expected_return_type);

/**
 * @brief Skontoroluje celu strukturu programu a pritomnost funkcie @main
 * @param program ukazovatel na koren AST programu
 * @param scope globalny rozsah platnosti (tabulka symbolov)
 * @return int vrati 0, ked vsetko je ok alebo returns 1, ak program konci s chybou
 */
int semantic_check_program(AstProgram *program, SymTable *scope);

/**
 * @brief Skontoroluje definiciu funkcie, jej parametre a navratovy typ
 * @param function ukazovatel na uzol definicie funkcie
 * @param scope nadradeny rozsah (global)
 * @return int vrati 0, ked vsetko je ok alebo returns 1, ak program konci s chybou
 */
int semantic_check_function(AstFunc *function, SymTable *scope);

/**
 * @brief Skontoroluje deklaraciu a inicializaciu premennej (val / var)
 * @param stmt ukazovatel na uzol definicie funkcie
 * @param scope aktualny lokalny rozsah
 * @return int vrati 0, ked vsetko je ok alebo returns 1, ak program konci s chybou
 */
int semantic_check_var_decl(AstStmt *stmt, SymTable *scope);

/**
 * @brief Skontroluje priradenie hodnoty k existujucej premennej
 * @param stmt ukazovatel na uzol priradenia
 * @param scope aktualny lokalny rozsah
 * @return int vrati 0, ked vsetko je ok alebo returns 1, ak program konci s chybou
 */
int semantic_check_assign(AstStmt *stmt, SymTable *scope);

/**
 * @brief Skontoroluje podmienku a tela v podmienkovej vetve (if-else)
 * @param stmt ukazovatel na uzol podmienky
 * @param scope aktualny lokalny rozsah
 * @param expected_return_type ocakavany navratovy typ aktualnej funkcie
 * @return int vrati 0, ked vsetko je ok alebo returns 1, ak program konci s chybou
 */
int semantic_check_if(AstStmt *stmt, SymTable *scope, AstType expected_return_type);

/**
 * @brief Skontoroluje podmienku a tela v cyklovej vetve (while-do)
 * @param stmt ukazovatel na uzol cyklicky
 * @param scope aktualny lokalny rozsah
 * @param expected_return_type ocakavany navratovy typ aktualnej funkcie
 * @return int vrati 0, ked vsetko je ok alebo returns 1, ak program konci s chybou
 */
int semantic_check_while(AstStmt *stmt, SymTable *scope, AstType expected_return_type);

/**
 * @brief Skontroluje return statement a jeho vracany hodnotu proti podpisu funkcie
 * @param stmt ukazovatel na uzol return statement
 * @param scope aktualny lokalny rozsah
 * @param expected_return_type ocakavany navratovy typ aktualnej funkcie
 * @return int vrati 0, ked vsetko je ok alebo returns 1, ak program konci s chybou
 */
int semantic_check_return(AstStmt *stmt, SymTable *scope, AstType expected_return_type);

/**
 * @brief Skontoroluje typy operandov v vyraze a vyhodnoti jeho vysledny typ
 * @param expr Ukazovatel na uzol vyrazu (z prednosti analyzy)
 * @param scope Aktualny lokalny rozsah
 * @return AstType vrati vypocitany datovy typ vyrazu (TYPE_INT, TYPE_DOUBLE, TYPE_STRING)
 */
AstType semantic_check_expr(AstExpr *expr, SymTable *scope);

/**
 * @brief Skontroluje volanie funkcii (deklarovane , cislo, a typy argumentov)
 * @param call ukazovatel na uzol volania funkcie
 * @param scope aktualny lokalny rozsah
 * @return AstType vrati typ volanej funkcie
 */
AstType semantic_check_call(AstExpr *call, SymTable *scope);

/**
 * @brief Skontroluje cyklus for: typy hranic, kroku a straze a telo cyklu v novom rozsahu
 * @param stmt prikaz for (zaciatok, koniec, krok, straze a telo)
 * @param scope aktualny lokalny rozsah
 * @param expected_return_type navratovy typ funkcie, v ktorej cyklus lezi
 * @return 0 ak je cyklus v poriadku, inak kod semantickej chyby
 */
int semantic_check_for(AstStmt *stmt, SymTable *scope, AstType expected_return_type);

/**
 * @brief Skontroluje pristup k clenu vyrazu
 * @param expr vyraz typu clen
 * @param scope aktualny lokalny rozsah
 * @return AstType typ clena, pri chybe AST_TYPE_NONE (kod chyby je zapisany interne)
 */
AstType semantic_check_member(AstExpr *expr, SymTable *scope);

/**
 * @brief Skontroluje unarny vyraz (unarne + a -)
 * @param expr Vyraz s unarnym operatorom
 * @param scope Aktualny lokalny rozsah
 * @return Typ operandu (operator typ nemeni), alebo AST_TYPE_NONE pri chybe
 */
AstType semantic_check_unary(AstExpr *expr, SymTable *scope);

/**
 * @brief Skontroluje binarny vyraz a typy jeho operandov
 * @param expr Binarny vyraz
 * @param scope Aktualny lokalny rozsah
 * @return Typ vysledku binarneho vyrazu
 */
AstType semantic_check_binary(AstExpr *expr, SymTable *scope);