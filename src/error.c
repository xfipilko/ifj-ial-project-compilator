/**
 * Projekt: Prekladač jazyka IFJ26
 * Súbor: error.c
 * Autor: Lupták Marek xluptam00
 */

#include "error.h"
#include <stdio.h>
#include <stdlib.h>

//===================================================================================================
// Funkcia na vypis chybovej spravy a ukoncenie programu s danym navratovym kodom
//===================================================================================================
void error_exit(ErrorCode code, const char *message) {
    fprintf(stderr, "Error (%d): %s\n", code, message != NULL ? message : "Unknown error");
    exit(code);
}
