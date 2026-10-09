/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: hashtable.c
 * Autor: Dominik Tatarko xtatard00
*/

#include "hashtable.h"
#include<stdlib.h>
#include<string.h>



typedef enum Item_State{
    EMPTY,
    TAKEN,
    DELETED
}Item_State;

typedef struct Table_Item{
    void *data;
    char *key;
    Item_State state;
}Table_Item;

struct Hash_Table{
    Table_Item *items;
    size_t numOfElements;
    size_t numOfPlaces;
};

void HT_Rehash(Hash_Table *table);

