/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: str.h
 * Autor: Luptak Marek xluptam00
 * Popis: Rozhranie dynamickeho retazca (DynamicString) pre skener
 */

/*
 * Vyuzitie AI nastrojov:
 *
 * - Nastroj/modely: GitHub Copilot Pro (rozne modely)
 *   Ucel: predovsetkym In-line suggestions pri pisani kodu a pomoc s doplnenim/upravou komentarov
 *         (bez explicitnych promptov / rozne kratke prompty).
 *
 * - Nastroj/model: Gemini 3.8 Flash
 *   Ucel: debugging, kontrola okrajovych pripadov a konzultacia drobnych uprav (rozne prompty).
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>

// Struktura dynamickeho retazca
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

/**
 * Struct Dynamic string
 */
typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} DynamicString;
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Funkcie pre pracu s dynamickym retazcom
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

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
 * @param character Znak, ktory sa ma pridat.
 * @return true pri uspechu, false pri zlyhani realokacie.
 */
bool str_add_char(DynamicString *string, char character);

/**
 * Porovna obsah dynamickeho retazca s konstantnym retazcom (C-string).
 * Funguje obdobne ako standardny strcmp.
 * @param string Ukazovatel na dynamicky retazec.
 * @param keyword Klasicky nulou ukonceny retazec (napr. "while").
 * @return 0 ak su zhodne, zapornu alebo kladnu hodnotu podla lexikografickeho poradia.
 */
int str_cmp_kw(DynamicString *string, const char *keyword);

/**
 * Uplne uvolni alokovanu pamat retazca.
 * @param string Ukazovatel na retazec.
 */
void str_free(DynamicString *string);
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
