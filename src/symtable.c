/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: symtable.c
 * Autor: Dominik Tatarko xtatard00
 * Popis: Sprava tabulky symbolov a vnorenej hierarchie rozsahov platnosti.
 */

#include "symtable.h"
#include "hashtable.h"

#include <stdlib.h>
#include <string.h>

// ----------- Datove Struktury ---------------

// Definicia struktury SymTable
struct SymTable {
    Hash_Table *hashT;
    SymTable *parentT;
};

SymTable *symtable_init(void) {
    SymTable *table = malloc(sizeof(SymTable));
    if (table == NULL) {
        return NULL;
    }

    table->hashT = HT_Init();
    // overenie, ci sa podarilo inicializovat hash tabulku
    if (table->hashT == NULL) {
        free(table);
        return NULL;
    }

    table->parentT = NULL;
    return table;
}

void symtable_free(SymTable *table) {
    if (table == NULL) {
        return;
    }

    HT_Dispose(table->hashT);
    table->parentT = NULL;
    free(table);
}

bool symtable_insert(SymTable *table, const char *name, SymbolData data) {
    if (table == NULL || name == NULL) {
        return false;
    }

    // overienie, ci uz symbol s danym menom existuje v aktualnom rozsahu platnosti
    if (HT_FindItem(table->hashT, name) != NULL) {
        return false;
    }

    SymbolData *new_data = (SymbolData *)malloc(sizeof(SymbolData));
    if (new_data == NULL) {
        return false;
    }

    *new_data = data;
    // vlozenie noveho symbolu do hash tabulky
    if (!HT_InsertItem(table->hashT, name, new_data)) {
        free(new_data);
        return false;
    }
    return true;
}

SymbolData *symtable_search(SymTable *table, const char *name) {
    if (table == NULL) {
        return NULL;
    }

    SymTable *current = table;

    // hlada od aktualneho rozsahu smerom k nadradenym az po globalny (vratane),
    // prvy najdeny symbol vyhrava, takze vnutorna definicia prekryva vonkajsiu
    while (current != NULL) {
        SymbolData *data = (SymbolData *)HT_FindItem(current->hashT, name);

        if (data != NULL) {
            return data;
        }
        current = current->parentT;
    }

    return NULL;
}

SymTable *symtable_enter_scope(SymTable *parentT) {
    SymTable *new_scope = malloc(sizeof(SymTable));
    if (new_scope == NULL) {
        return NULL;
    }

    // ku kazdemu rozsahu sa prideli nova hash tabulka
    new_scope->hashT = HT_Init();
    if (new_scope->hashT == NULL) {
        free(new_scope);
        return NULL;
    }

    // rodic sa pouziva pri hladani, symboly sa z neho nekopiruju
    new_scope->parentT = parentT;
    return new_scope;
}

SymTable *symtable_exit_scope(SymTable *current) {
    if (current == NULL) {
        return NULL;
    }

    SymTable *parentT = current->parentT;

    // uvolnenie hash tabulky a pamate pre aktualny rozsah
    HT_Dispose(current->hashT);
    free(current);

    return parentT;
}

SymTable *symtable_get_global(SymTable *table) {
    if (table == NULL) {
        return NULL;
    }
    while (table->parentT != NULL) {
        table = table->parentT;
    }
    return table;
}