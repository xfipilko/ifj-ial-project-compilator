/**
 * Projekt: Prekladač jazyka IFJ26
 * Súbor: error.c
 * Autor: Lupták Marek xluptam00
 */

#include "error.h"
#include <stdio.h>
#include <stdlib.h>

void error_exit(ErrorCode code, const char *message) {
  fprintf(stderr, "Error (%d): %s\n", code, message);
  exit(code);
}
