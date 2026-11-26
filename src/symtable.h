/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: symtable.h
 * Autor: Dominik Tatarko xtatard00
*/

#ifndef SYMTABLE_H
#define SYMTABLE_H

/* ----------- Kniznice --------------*/
#include "ast.h"
#include "hashtable.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/* ----------- Datove Struktury ---------------*/

// Struktura ktora reprezentuje data symbolu v tabulke symbolov
typedef struct {
    char *name;
    AstType type;
    bool is_const;
    bool is_initialized;
    bool is_function;
    bool any_param;
    bool body_checked;
    bool body_in_progress;
    int param_count;
    int param_list_count;
    AstParam *params;
    AstFunc *decl;
    const AstParam *receiver; // prijemca rozsirujucej metody, pri funkciach NULL
} SymbolData;

// Predcasna deklaracia struktury SymTable
typedef struct SymTable SymTable;


/* ----------- Funkcie --------------*/

/**
 * @brief Inicializuje novy symbol table
 * @return SymTable* ukazovatel na novy symbol table, alebo NULL pri chybe
 */
SymTable *symtable_init(void);

/**
 * @brief Uvolni celu symbol table a vsetku jej alokovanu pamat
 * @param table ukazovatel na symbol table
 */
void symtable_free(SymTable *table);

/**
 * @brief Vlozi novy symbol do symbol table
 * @param table ukazovatel na symbol table
 * @param name meno symbolu (kluč)
 * @param data atributy symbolu (typ, konštanta, atď.)
 * @return true ak bol symbol úspešne vložený, false ak symbol už v aktuálnom rozsahu existuje
 */
bool symtable_insert(SymTable *table, const char *name, SymbolData data);

/**
 * @brief vyhladava symbol v symbol table podla mena
 * @param table ukazovatel na symbol table
 * @param name meno symbolu na vyhladanie
 * @return SymbolData* ukazovatel na data symbolu, alebo NULL ak symbol neexistuje
 */
SymbolData *symtable_search(SymTable *table, const char *name);

/**
 * @brief vlozi novy symbol table ako vnorený rozsah platnosti
 * @param parent ukazovatel na nadradeny symbol table
 * @return SymTable* ukazovatel na novy vnoreny symbol table
 */
SymTable *symtable_enter_scope(SymTable *parent);

/**
 * @brief opustí aktuálny vnorený rozsah platnosti a vráti sa k nadradenému
 * @param current ukazovatel na aktualny vnoreny symbol table
 * @return SymTable* ukazovatel na nadradeny symbol table
 */
SymTable *symtable_exit_scope(SymTable *current);

/**
 * @brief najde globalny (najvyssi) rozsah platnosti
 * @param table lubovolny rozsah platnosti
 * @return globalna tabulka, alebo NULL ak je table NULL
 */
SymTable *symtable_get_global(SymTable *table);

#endif