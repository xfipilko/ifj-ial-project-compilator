/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: hashtable.h
 * Autor: Dominik Tatarko xtatard00
*/

#ifndef HASHTABLE_H //include guard: zabrání dvojitému vloženiu
#define HASHTABLE_H

/* ----------- Libraries --------------*/
#include<stddef.h>
#include<stdbool.h>

/* ----------- Data Stractures ---------------*/

typedef struct Hash_Table Hash_Table;

/* ----------- Functions --------------*/

Hash_Table *HT_Init(int size);

bool HT_InsertItem(Hash_Table *table,const char *key, void *data);

void * HT_FindItem(Hash_Table *table,const char *key);

bool HT_DeleteItem(Hash_Table *table,const char *key);

void HT_Dispose(Hash_Table *table);

#endif
