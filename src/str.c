/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: str.c
 * Autor: Luptak Marek xluptam00
 * Popis: Implementacia dynamickeho retazca pre bufferovanie lexemov v skeneri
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

#include "str.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// Konstanty pre dynamicky retazec
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
#define STR_INIT_CAPACITY 8
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Inicializuje dynamicky string
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
bool str_init(DynamicString *string) {
    if (string == NULL) {
        return false;
    }

    string->data = (char *)malloc(STR_INIT_CAPACITY * sizeof(char));

    if (string->data == NULL) {
        return false;
    }

    string->capacity = STR_INIT_CAPACITY;
    string->data[0] = '\0';
    string->length = 0;

    return true;
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Uplne uvolni string aj alokovane miesto
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
void str_free(DynamicString *string) {
    if (string == NULL) {
        return;
    }

    if (string->data != NULL) {
        free(string->data);
        string->data = NULL;
    }

    string->length = 0;
    string->capacity = 0;

    return;
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Uvolni string ale ponecha alokaciu miesta v pamati
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
void str_clear(DynamicString *string) {
    if (string == NULL || string->data == NULL) {
        return;
    }

    string->length = 0;
    string->data[0] = '\0';
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Pridava jeden char do string, ak pretecie zdvojnasobi svoj rozmer (aj alokuje)
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
bool str_add_char(DynamicString *string, char character) {
    if (string == NULL || string->data == NULL) {
        return false;
    }

    if (string->length + 1 >= string->capacity) {
        size_t new_capacity = (string->capacity == 0) ? STR_INIT_CAPACITY : string->capacity * 2;
        char *new_data = (char *)realloc(string->data, new_capacity * sizeof(char));
        if (new_data == NULL) {
            return false;
        }

        string->data = new_data;
        string->capacity = new_capacity;
    }

    string->data[string->length] = character;
    string->length++;
    string->data[string->length] = '\0';
    return true;
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Porovna obsah dynamickeho retazca s konstantnym retazcom pomocou strcmp zo string.h
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
int str_cmp_kw(DynamicString *string, const char *keyword) {
    if (string == NULL || string->data == NULL || keyword == NULL) {
        return -1;
    }
    return strcmp(string->data, keyword);
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
