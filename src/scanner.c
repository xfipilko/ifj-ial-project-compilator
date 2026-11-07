/*
 * Projekt: IFJ26
 * Subor:   scanner.c
 * Autor:   Marek Luptak xluptam00
 */

#include "scanner.h"
#include "str.h"
// #include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>

//==================================================
// Deklaracia statickych premennych pre zdrojovy subor a aktualny riadok
//==================================================
static FILE *source_file;
static int current_line = 1;

//====================================================================================================
// Inicializacna funkcia skenera, ktora nastavi zdrojovy subor a riadok na 1
//====================================================================================================
void scanner_init(FILE *source) {
    source_file = source;
    current_line = 1;
}

//====================================================================================================
// Funkcia na uvolnenie dynamickej pamate alokovanej pre token
//====================================================================================================
void token_free(Token *token) {
    if (token == NULL) {
        return;
    }
    if ((token->type == TOKEN_IDENTIFIER || token->type == TOKEN_STRING_LIT) &&
        token->value.str_val != NULL) {
        free(token->value.str_val);
        token->value.str_val = NULL;
    }
}

typedef enum {
    STATE_START,
    STATE_IDENTIFIER,
    STATE_INT,
    STATE_ASSIGN,       // '=' -> '='
    STATE_EXCLAMATION,  // '!' -> '='
    STATE_LESS_THAN,    // '<' -> '='
    STATE_GREATER_THAN, // '>' -> '='
    STATE_SLASH,        // '/' -> '/' / '*'
    // TODO: Dalsie stavy (stringy, cisla, komentare) dopln postupne
} ScannerState;

//==================================================
// DynamicString str.h/c
//==================================================
static DynamicString token_buffer;
static bool buffer_initialized = false;

int scanner_get_next_token(Token *token) {
    if (source_file == NULL || token == NULL) {
        return 99; // Interna chyba
    }

    // Inicializuje pomocny buffer pri prvom volani
    if (!buffer_initialized) {
        if (!str_init(&token_buffer)) {
            return 99; // Interna chyba (zlyhanie alokacie)
        }
        buffer_initialized = true;
    }

    // Vycisti buffer a inicializuje token na prvy riadok
    str_clear(&token_buffer);
    token->value.str_val = NULL;
    token->line = current_line;

    ScannerState state = STATE_START;
    int lexeme;

    while (1) {
        lexeme = fgetc(source_file);

        switch (state) {
        //====================================================================================================
        // Startovny stav
        //====================================================================================================

        //==================================================
        case STATE_START:
            //==================================================

            //==================================================
            // 1. Preskakovanie medzier
            if (lexeme == ' ') {
                continue;
            }

            //==================================================
            // 2. Koniec suboru EOF
            if (lexeme == EOF) {
                token->type = TOKEN_EOF;
                return 0;
            }

            //==================================================
            // 3. Jednoznakove operatory a interpunkcia (+ - * ( ) : , ; .)
            if (lexeme == '+') {
                token->type = TOKEN_PLUS;
                return 0;
            }
            if (lexeme == '-') {
                token->type = TOKEN_MINUS;
                return 0;
            }
            if (lexeme == '*') {
                token->type = TOKEN_MUL;
                return 0;
            }
            if (lexeme == '(') {
                token->type = TOKEN_LPAREN;
                return 0;
            }
            if (lexeme == ')') {
                token->type = TOKEN_RPAREN;
                return 0;
            }
            if (lexeme == ':') {
                token->type = TOKEN_COLON;
                return 0;
            }
            if (lexeme == ',') {
                token->type = TOKEN_COMMA;
                return 0;
            }
            if (lexeme == ';') {
                token->type = TOKEN_SEMICOLON;
                return 0;
            }
            if (lexeme == '.') {
                token->type = TOKEN_DOT;
                return 0;
            }

            //==================================================
            // 4. Prechody do stavov zlozenych operatorov (!=, ==, <=, >=)
            if (lexeme == '=') {
                state = STATE_ASSIGN;
                break;
            }
            if (lexeme == '!') {
                state = STATE_EXCLAMATION;
                break;
            }
            if (lexeme == '<') {
                state = STATE_LESS_THAN;
                break;
            }
            if (lexeme == '>') {
                state = STATE_GREATER_THAN;
                break;
            }
            if (lexeme == '/') {
                state = STATE_SLASH;
                break;
            }
            return 1; // Neocakavany znak, vrati chybu lex

        //====================================================================================================
        // Stavy pre zlozene operatory (!=, ==, <=, >=)
        //====================================================================================================

        //==================================================
        case STATE_IDENTIFIER:
            //==================================================
            break;

        //==================================================
        case STATE_INT:
            //==================================================
            break;

        //==================================================
        case STATE_ASSIGN:
            //==================================================
            if (lexeme == '=') {
                token->type = TOKEN_EQ;
                return 0;
            }
            ungetc(lexeme, source_file);
            token->type = TOKEN_ASSIGN;
            return 0;

        //==================================================
        case STATE_EXCLAMATION:
            //==================================================
            if (lexeme == '=') {
                token->type = TOKEN_NEQ;
                return 0;
            }
            return 1; // ! bez = je lex chyba

        //==================================================
        case STATE_LESS_THAN:
            //==================================================
            if (lexeme == '=') {
                token->type = TOKEN_LTE;
                return 0;
            }
            ungetc(lexeme, source_file);
            token->type = TOKEN_LT;
            return 0;

        //==================================================
        case STATE_GREATER_THAN:
            //==================================================
            if (lexeme == '=') {
                token->type = TOKEN_GTE;
                return 0;
            }
            ungetc(lexeme, source_file);
            token->type = TOKEN_GT;
            return 0;

        //==================================================
        case STATE_SLASH:
            //==================================================
            break;
        }
    }
}
