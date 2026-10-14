/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: hashtable.c
 * Autor: Dominik Tatarko xtatard00
*/

#include "hashtable.h"
#include<stdlib.h>
#include<string.h>


/**
 * @brief State of the hash table item (used for open addressing or tracking).
 */
typedef enum Item_State{
    EMPTY,
    TAKEN,
    DELETED
}Item_State;

/**
 * @brief Structure representing a single item stored in the hash table.
 */
typedef struct Table_Item{
    void *data; // Pointer to the stored data/symbol
    char *key; // String key 
    Item_State state; // Cuerent state of the item
}Table_Item;

/**
 * @brief Main hash table structure.
 */
struct Hash_Table{
    Table_Item *items; // Array of pointers to table items
    size_t numOfElements; // Current number of active elements
    size_t numOfPlaces; // Total capacity/size of the table
};

static void HT_Rehash(Hash_Table *table);

int hash_function(unsigned char *str, size_t table_size){
    unsigned long hash = 5381;
    int c;

    while((c = *str++)){
        hash = ((hash << 5) + hash) + c;
    }

    return hash % table_size;
}

