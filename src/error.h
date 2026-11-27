/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: error.h
 * Autor: Luptak Marek xluptam00
 * Popis: Definicia chybovych navratovych kodov a rozhranie funkcie error_exit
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

// Definicia chybovych navratovych kodov prekladaca
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
typedef enum {
    ERR_OK = 0,                  // Program bez chyby
    ERR_LEX = 1,                 // Lexikalna chyba
    ERR_SYNTAX = 2,              // Syntakticka chyba
    ERR_SEM_UNDEFINED = 3,       // Semanticka chyba (nedefinovana funkcia, premenna, ...)
    ERR_SEM_REDEFINED = 4,       // Semanticka chyba (redefinovana funkcia, premenna, ...)
    ERR_SEM_PRM_COUNT = 5,       // Semanticka chyba (nespravny pocet parametrov)
    ERR_SEM_TYPE_COMPATIBLE = 6, // Semanticka chyba (typova nekompatibilita)
    ERR_SEM_MUTABILITY = 7,      // Semanticka chyba (zapis do nemodifikovatelnej premennej)
    ERR_SEM_ELSE = 10,           // Ostatne semanticke chyby
    ERR_INTERNAL = 99            // Interna chyba prekladaca (zlyhanie alokacie)
} ErrorCode;
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Funkcie pre hlasenie chyb
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

/**
 * Vypise chybovu spravu na stderr a ukonci prekladac s navratovym kodom.
 * @param code Chybovy navratovy kod zo specifikacie IFJ26.
 * @param message Textovy popis chyby (pri NULL vypise "Unknown error").
 */
void error_exit(ErrorCode code, const char *message);
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
