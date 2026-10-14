/**
 * Projekt: Prekladač jazyka IFJ26
 * Súbor: str.h
 * Autor: Lupták Marek xluptam00
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>

/**
 * Struct defining Dynamic string
 */
typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} DynamicString;

/**
 * Inicializuje dynamicky retazec na pociatocnu kapacitu.
 * @param string Ukazovatel na retazec.
 * @return true pri uspechu, false pri zlyhani alokacie.
 */
bool str_init(DynamicString *string);

/**
 * Vyprazdni retazec (nastavi dlzku na 0), ale ponecha alokovanu pamat pre dalsie pouzitie.
 * @param string Ukazovatel na retazec.
 */
void str_clear(DynamicString *string);

/**
 * Prida jeden znak na koniec dynamickeho retazca.
 * Ak nestaci kapacita, automaticky ju zvacsi.
 * @param string Ukazovatel na retazec.
 * @param char Znak, ktorý sa má pridat.
 * @return true pri úspechu, false pri zlyhaní realokácie.
 */
bool str_add_char(DynamicString *string, char character);

/**
 * Porovná obsah dynamického reťazca s konštantným reťazcom (C-string).
 * Funguje obdobne ako standardny strcmp.
 * @param string Ukazovatel na dynamicky retazec.
 * @param text Klasicky nulou ukončený retazec (napr. "while").
 * @return 0 ak su zhodne, zápornu alebo kladnu hodnotu podľa lexikografickeho poradia.
 */
int str_cmp_kw(DynamicString *string, const char *keyword);


/**
 * Uplne uvolni alokovanu pamat retazca.
 * @param string Ukazovatel na retazec.
 */
void str_free(DynamicString *string);
