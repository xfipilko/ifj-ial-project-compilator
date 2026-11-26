/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: symtable.h
 * Autor: Dominik Tatarko xtatard00
*/

#ifndef SYMTABLE_H
#define SYMTABLE_H

/* ----------- Libraries --------------*/
#include "ast.h"
#include "hashtable.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/* ----------- Data Stractures ---------------*/

typedef struct {
    char *name;
    AstType type;
    bool is_const;
    bool is_initialized;
    bool is_function;
    int param_count;
    AstParam *params;
    bool any_param;
    AstFunc *decl;
    bool body_checked;
    bool body_in_progress;
    int param_list_count;
} SymbolData;

typedef struct SymTable SymTable;

/* ----------- Functions --------------*/

/**
 * @brief Initializes new symbol table (or globyl scopes).
 * @return SymTable* Pointer to the new symbol table, or NULL on failure.
 */
SymTable *symtable_init(void);

/**
 * @brief Frees the entire symbol table and all its stored memory
 * @param table Pointer to the symbol table
 */
void symtable_free(SymTable *table);

/**
 * @brief Inserts a new symbol in the symbol table
 * @param table Pointer to the symbol table
 * @param name Symbol name (key)
 * @param data Symbol attributes (type, constance, etc.)
 * @return true if successfully inserted, false if the symbol already exists in the current scope
 */
bool symtable_insert(SymTable *table, const char *name, SymbolData data);

/**
 * @brief Searches for a symbol in the symbol table
 * @param table Pointer to the symbol table
 * @param name Symbol name to search for
 * @return SymTable* Pointer to the symbol data, or NULL if the symbol doesnt exist.
 */
SymbolData *symtable_search(SymTable *table, const char *name);

/**
 * @brief Enters a new nested block scope (enetering a function body or if/while block).
 * @param parent Pointer to the parent symbol table
 * @return SymTable* Pointer to the new neested symbol table.
 */
SymTable *symtable_enter_scope(SymTable *parent);

/**
 * @brief Exits the current nested block scope and returns to the parent scope
 * @param current Pointer to the current nested symbol table
 * @return SymTable* Pointer to the parent symbol tablenie .
 */
SymTable *symtable_exit_scope(SymTable *current);

/**
 * @brief Najde globalny (najvyssi) rozsah platnosti
 * @param table Lubovolny rozsah platnosti
 * @return Globalna tabulka, alebo NULL ak je table NULL
 */
SymTable *symtable_get_global(SymTable *table);

#endif