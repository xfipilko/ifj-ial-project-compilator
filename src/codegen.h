/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: codegen.h
 * Autor: Ales Gruber xgrubea00
 */

#pragma once

#include <stdbool.h>
#include <stdio.h>

/**
 * @brief Inicializuje generator kodu a vypise hlavicku .IFJcode26 na stdout.
 * @return true pri uspechu, false pri chybe alokacii.
 */
bool codegen_init(void);

/**
 * @brief Vygeneruje kod pre vstavane funkcie IFJ26 (print, readInt, ...)
 */
void codegen_gen_builtin_functions(void);

/**
 * @brief uvolni pamat a ukoncenie prace generatora kodu.
 */
void codegen_cleanup(void);