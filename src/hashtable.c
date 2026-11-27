/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: hashtable.c
 * Autor: Dominik Tatarko xtatard00
 * Popis: Implementacia hasovacej tabulky s otvorenym adresovanim.
 */

#include "hashtable.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/// ----------- Konstanty --------------
#define INITIAL_TABLE_SIZE 101

static const size_t prime_sizes[] = {101, 211, 433, 887, 1753, 3511, 7057, 14081, 28163, 56347, 112703};

/// ----------- Interne Funkcie --------------

/**
 * @brief hashovacia funkcia pre stringovy kluc
 * @param str pointer na stringovy kluc
 * @param table_size velkost hash tabulky
 * @return vrati index v hash tabulke, kam sa ma item vlozit
 */
static int hash_function(const unsigned char *str, size_t table_size);

/**
 * @brief rehashuje hash tabulku na vacsiu velkost
 * @param table pointer na hash tabulku
 */
static void HT_Rehash(Hash_Table *table);

/**
 * @brief vymaze item z hash tabulky na danom index
 * @param table pointer na hash tabulku
 * @param index index itemu, ktory sa ma vymazat
 */
static void HT_DeleteAt(Hash_Table *table, size_t index);

/**
 * @brief Stavy itemov v hash tabulke
 */
typedef enum Item_State { EMPTY, TAKEN, DELETED } Item_State;

/**
 * @brief Vrati informaciu o vysledku operacie nad hash tabulkou
 */
typedef enum { HT_OK = 0, HT_ERR_NULL, HT_ERR_ALLOC, HT_ERR_EXISTS, HT_ERR_FULL } HT_Result;

/**
 * @brief Struktura ktora reprezentuje jeden item v hash tabulke
 */
typedef struct Table_Item {
    void *data;       // ukazovatel na ulozene data
    char *key;        // retazecovy kluc itemu
    Item_State state; // stav itemu (EMPTY, TAKEN, DELETED)
} Table_Item;

/**
 * @brief struktura hash tabulky
 */
struct Hash_Table {
    Table_Item *items;    // retazec itemov v hash tabulke
    size_t numOfElements; // pocet aktualne ulozenych itemov v tabulke
    size_t numOfPlaces;   // kapacita hash tabulky (pocet miest)
    size_t primeIndex;    // index aktualneho prvocisla v poli prime_sizes, ktore urcuje velkost tabulky
};

Hash_Table *HT_Init(void) {
    Hash_Table *new_hashtable = malloc(sizeof(Hash_Table));
    if (new_hashtable == NULL) {
        return NULL;
    }

    new_hashtable->numOfPlaces = INITIAL_TABLE_SIZE;
    new_hashtable->numOfElements = 0;
    new_hashtable->primeIndex = 0;

    new_hashtable->items = malloc(sizeof(Table_Item) * INITIAL_TABLE_SIZE);
    if (new_hashtable->items == NULL) {
        free(new_hashtable);
        return NULL;
    }

    for (int i = 0; i < INITIAL_TABLE_SIZE; i++) {
        new_hashtable->items[i].data = NULL;
        new_hashtable->items[i].key = NULL;
        new_hashtable->items[i].state = EMPTY;
    }

    return new_hashtable;
}

bool HT_InsertItem(Hash_Table *table, const char *key, void *data) {
    if (table == NULL || key == NULL) {
        return false;
    }

    // kontrola, ci je potrebne rehashovanie
    if (table->numOfElements >= table->numOfPlaces * 0.7) {
        HT_Rehash(table);
    }

    // kontrola, ci je hash tabulka plna
    if (table->numOfElements + 1 >= table->numOfPlaces) {
        return false;
    }

    int position = hash_function((const unsigned char *)key, table->numOfPlaces);

    while (table->items[position].state == TAKEN) {
        // kontrola, ci uz item s danym klucom existuje
        if (strcmp(table->items[position].key, key) == 0) {
            return false;
        }

        position = (position + 1) % table->numOfPlaces;
    }

    char *key_copy = malloc(strlen(key) + 1);
    if (key_copy == NULL) {
        return false;
    }
    strcpy(key_copy, key);

    table->items[position].key = key_copy;
    table->items[position].data = data;
    table->items[position].state = TAKEN;
    table->numOfElements++;
    return true;
}

void *HT_FindItem(Hash_Table *table, const char *key) {
    if (table == NULL || key == NULL) {
        return NULL;
    }

    int position = hash_function((const unsigned char *)key, table->numOfPlaces);

    int start_position = position;

    // bude prechadzovat cez tabulku, kym nenajde prazdny slot alebo nenajde item s danym klucom
    while (table->items[position].state != EMPTY) {
        if (table->items[position].state == TAKEN && strcmp(table->items[position].key, key) == 0) {
            return table->items[position].data;
        }
        position = (position + 1) % table->numOfPlaces;

        if (start_position == position) {
            break;
        }
    }

    return NULL;
}

static void HT_DeleteAt(Hash_Table *table, size_t index) {
    free(table->items[index].key);
    free(table->items[index].data);
    table->items[index].key = NULL;
    table->items[index].data = NULL;
    table->items[index].state = DELETED;
    table->numOfElements--;
}

bool HT_DeleteItem(Hash_Table *table, const char *key) {
    if (table == NULL || key == NULL) {
        return false;
    }

    int position = hash_function((const unsigned char *)key, table->numOfPlaces);
    int start_position = position;

    // prechadza cez tabulku, kym nenajde prazdny slot alebo nenajde item s danym klucom
    while (table->items[position].state != EMPTY) {
        if (table->items[position].state == TAKEN && table->items[position].key != NULL &&
            strcmp(table->items[position].key, key) == 0) {
            HT_DeleteAt(table, position);
            return true;
        }

        position = (position + 1) % table->numOfPlaces;

        if (position == start_position) {
            break;
        }
    }

    return false;
}

void HT_Dispose(Hash_Table *table) {
    if (table == NULL) {
        return;
    }

    // prejde cez vsetky itemy a uvolni ich pamat
    for (size_t i = 0; i < table->numOfPlaces; i++) {
        if (table->items[i].state == TAKEN) {
            HT_DeleteAt(table, i);
        }
    }

    free(table->items);

    free(table);
}

static void HT_Rehash(Hash_Table *table) {
    // vacsie prvocislo uz v poli nie je, tabulka ostava v povodnom stave
    size_t max_prime_index = sizeof(prime_sizes) / sizeof(prime_sizes[0]) - 1;
    if (table->primeIndex >= max_prime_index) {
        return;
    }

    // ulozenie starej tabulky a vytvorenie novej tabulky s vacsou velkostou
    size_t old_size = table->numOfPlaces;
    Table_Item *old_items = table->items;
    size_t new_size = prime_sizes[table->primeIndex + 1];

    Table_Item *new_items = malloc(sizeof(Table_Item) * new_size);
    if (new_items == NULL) {
        return;
    }

    for (size_t i = 0; i < new_size; i++) {
        new_items[i].data = NULL;
        new_items[i].key = NULL;
        new_items[i].state = EMPTY;
    }

    // prehashovanie: prenasaju sa len platne polozky, DELETED sa zahadzuju
    for (size_t i = 0; i < old_size; i++) {
        if (old_items[i].state != TAKEN) {
            continue;
        }
        size_t pos = (size_t)hash_function((const unsigned char *)old_items[i].key, new_size);
        while (new_items[pos].state == TAKEN) {
            pos = (pos + 1) % new_size;
        }
        // prenesenie ukazovatelov
        new_items[pos] = old_items[i];
    }

    table->items = new_items;
    table->numOfPlaces = new_size;
    table->primeIndex++;

    // uvolnenie starej tabulky, ale nie dat, ktore sa preniesli do novej tabulky
    free(old_items);
}

// hashovacia funkcia djb2 (Dan Bernstein)
// hash funkciu som prevzal z
// https://www.reddit.com/r/C_Programming/comments/2syijd/understanding_this_hash_function/
static int hash_function(const unsigned char *str, size_t table_size) {
    unsigned long hash = 5381;
    int c;

    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }

    return hash % table_size;
}
