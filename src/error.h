/**
 * Projekt: Prekladač jazyka IFJ26
 * Súbor: error.h
 * Autor: Lupták Marek xluptam00
 */

#pragma once

// ErrorCode definicie
typedef enum {
    ERR_OK = 0,                  // Program bez chyby
    ERR_LEX = 1,                 // Lexikalna chyba
    ERR_SYNTAX = 2,              // Syntakticka chyba
    ERR_SEM_UNDEFINED = 3,       // Semanticka chyba (Nedefinovana funkcia, premenna,...)
    ERR_SEM_REDEFINED = 4,       // Semanticka chyba (Redefinovana funkcia, premenna,...)
    ERR_SEM_PRM_COUNT = 5,       // Semanticka chyba (Nespravny pocet parametrov)
    ERR_SEM_TYPE_COMPATIBLE = 6, // Semanticka chyba (Typova nekompatibilita)
    ERR_SEM_MUTABILITY = 7,      // Semanticka chyba (Zapis do nemodifikovatelnej premennej)
    ERR_SEM_ELSE = 10,           // Ostatne semanticke chyby
    ERR_INTERNAL = 99            // Interna chyba prekladace (Zlyhanie alokacie)
} ErrorCode;

/**
 * Vypise chybovu spravu na stderr a ukonci prekladac s navratovym kodom.
 * @param code chybovy navratovy kod zo specifikacie IFJ26.
 * @param message Textovy popis chyby (pri NULL bude unknown error).
 */
void error_exit(ErrorCode code, const char *message);
