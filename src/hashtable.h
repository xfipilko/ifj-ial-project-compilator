/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: hashtable.h
 * Autor: Dominik Tatarko xtatard00
*/

#ifndef HASHTABLE_H // include guard: zabrání dvojitému vloženiu
#define HASHTABLE_H

/* ----------- Libraries --------------*/
#include <stdbool.h>
#include <stddef.h>

/* ----------- Data Stractures ---------------*/

// Forward declaration of the hash table structure
typedef struct Hash_Table Hash_Table;

/* ----------- Functions --------------*/

/**
 * @brief Initializes a new hash table with a given capacity/size.
 * @param size Initial number of buckets/places in the table.
 * @return Hash_Table* Pointer to the newly created hash table, or NULL on failure.
 */
Hash_Table *HT_Init(void);

/**
 * @brief Inserts a key-data pair into the hash table.
 * @param table Pointer to the hash table.
 * @param key String key of the item which is inserted.
 * @param data Pointer to the data being stored.
 * @return true if successfully inserted, false on failure or duplicate key (depending on policy).
 */
bool HT_InsertItem(Hash_Table *table, const char *key, void *data);

/**
 * @brief Searches for a data item by its key in the hash table.
 * @param table Pointer to the hash table.
 * @param key String key to search for.
 * @return void* Pointer to the stored data, or NULL if the key is not found.
 */
void *HT_FindItem(Hash_Table *table, const char *key);

/**
 * @brief Removes an item from the hash table by its key.
 * @param table Pointer to the hash table.
 * @param key String key of the item to remove.
 * @return true if successfully removed, false if the key was not found.
 */
bool HT_DeleteItem(Hash_Table *table, const char *key);

/**
 * @brief Frees the hash table; keys are not owned or freed by the table.
 * @param table Pointer to the hash table to be freed. Key strings must remain
 *              valid for as long as they are stored in the table.
 */
void HT_Dispose(Hash_Table *table);

#endif