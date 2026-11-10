/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: sematic.h
 * Autor: Dominik Tatarko xtatard00
*/

#ifndef SYMTABLE_H
#define SYMTABLE_H

/* ----------- Libraries --------------*/
#include<string.h>
#include<stdlib.h>
#include<stdbool.h>
#include"hashtable.h"

/* ----------- Data Stractures ---------------*/

//Valid Data types in IFJ26
typedef enum{
    TYPE_UNKNOWN = 0,
    TYPE_INT, 
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_BOOL,
    TYPE_VOID,
    TYPE_FUNCTION
} DataType;


typedef struct{
    char *name;
    DataType type;
    bool is_const;
    bool is_initialized;
}SymbolData;

typedef struct SymTable SymTable;

/* ----------- Functions --------------*/

/**
 * @brief Initializes new symbol tabl (alebo globálny scope).
 * @param size Initial size (number of buckets) for the hashtable
 * @return SymTable* Pointer to the new symbol table, or NULL on failure.
 */
SymTable *symtable_init(int size);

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

#endif
