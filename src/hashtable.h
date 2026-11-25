/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: hashtable.h
 * Autor: Dominik Tatarko xtatard00
*/

#ifndef HASHTABLE_H 
#define HASHTABLE_H

/* ----------- Kniznice --------------*/
#include <stdbool.h>
#include <stddef.h>

/* ----------- Datove Struktury ---------------*/

// predcasna deklaracia struktury Hash_Table
typedef struct Hash_Table Hash_Table;

/* ----------- Functions --------------*/

/**
 * @brief inicializuje novy hash table
 * @return vrati pointer na novy hash table, alebo NULL pri chybe
 */
Hash_Table *HT_Init(void);

/**
 * @brief vlozi novy item do hash table
 * @param table pointer to the hash table.
 * @param key stringovy kluc itemu, ktory sa ma vlozit
 * @param data pointer na data, ktore sa ukladaju do tabulky
 * @return true ak sa podarilo vlozit, false ak uz item s danym klucom existuje
 */
bool HT_InsertItem(Hash_Table *table, const char *key, void *data);

/**
 * @brief vyhlada item v hash tabulke podla kluca
 * @param table pointer na hash tabulku.
 * @param key stringovy kluc itemu, ktory sa ma vyhladat
 * @return void* pointer na data, alebo NULL ak kluc nebol najdeny
 */
void *HT_FindItem(Hash_Table *table, const char *key);

/**
 * @brief odstrani item z hash tabulky podla kluca
 * @param table pointer na hash tabulku.
 * @param key stringovy kluc itemu, ktory sa ma odstranit
 * @return true ak sa podarilo odstranit, false ak kluc nebol najdeny
 */
bool HT_DeleteItem(Hash_Table *table, const char *key);

/**
 * @brief uvolni celu hash tabulku a vsetku jej alokovanu pamat
 * @param table pointer na hash tabulku
 */
void HT_Dispose(Hash_Table *table);

#endif