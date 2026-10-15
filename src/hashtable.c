/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: hashtable.c
 * Autor: Dominik Tatarko xtatard00
*/

#include "hashtable.h"
#include<stdlib.h>
#include<string.h>

#define INITIAL_TABLE_SIZE 101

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

Hash_Table *HT_Init(){
    Hash_Table *new_hashtable = malloc(sizeof(Hash_Table));
    if(new_hashtable == NULL){
        return NULL;
    }

    new_hashtable->numOfPlaces = INITIAL_TABLE_SIZE;
    new_hashtable->numOfElements = 0;

    new_hashtable->items = malloc(sizeof(Table_Item) * INITIAL_TABLE_SIZE);
    if(new_hashtable->items == NULL){
        return NULL;
    }

    for(int i = 0; i<INITIAL_TABLE_SIZE; i++){
        new_hashtable->items[i]->data = NULL;
        new_hashtable->items[i]->key = NULL;
        new_hashtable->items[i]->state = EMPTY;

    }

    return new_hashtable;

}

bool HT_InsertItem(Hash_Table *table,const char *key, void *data){
    
}

void * HT_FindItem(Hash_Table *table,const char *key);

bool HT_DeleteItem(Hash_Table *table,const char *key);

void HT_Dispose(Hash_Table *table);


static void HT_Rehash(Hash_Table *table){

}

int hash_function(unsigned char *str, size_t table_size){
    unsigned long hash = 5381;
    int c;

    while((c = *str++)){
        hash = ((hash << 5) + hash) + c;
    }

    return hash % table_size;
}

