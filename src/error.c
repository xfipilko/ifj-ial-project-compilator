/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: error.c
 * Autor: Luptak Marek xluptam00
 * Popis: Implementacia centralneho vypisu chyb na stderr a ukoncenia prekladaca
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

#include "error.h"
#include <stdio.h>
#include <stdlib.h>

// Vypis chybovej spravy na stderr a ukoncenie programu s danym navratovym kodom
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
void error_exit(ErrorCode code, const char *message) {
    fprintf(stderr, "Error (%d): %s\n", code, message != NULL ? message : "Unknown error");
    exit(code);
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
