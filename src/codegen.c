/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: codegen.c
 * Autor: Ales Gruber xgrubea00
 */

#include <stdio.h>
#include "codegen.h"

bool codegen(void)
{
    printf(".IFJcode26\n");
    return true;
}

void codegen_cleanup(void)
{
}