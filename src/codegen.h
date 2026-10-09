/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: codegen.h
 * Autor: Aleš Gruber xgrubea00
 */
#pragma once

#include <stdbool.h>
#include <stdio.h>

/**
 * @brief Inicializuje generator kodu a vypise hlavicku .IFJcode26 na stdout.
 * @return true pri uspechu, false pri chybe alokacii.
 */
bool codegen_init(void);