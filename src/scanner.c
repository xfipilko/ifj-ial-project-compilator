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

//====================================================================================================
// Deklaracia statickych premennych pre zdrojovy subor a aktualny riadok
//====================================================================================================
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
    STATE_AT,
    STATE_INT,
    STATE_INT_UNDERSCORE,
    STATE_DOUBLE_DOT,
    STATE_DOUBLE_FRAC,
    STATE_DOUBLE_FRAC_UNDERSCORE,
    STATE_DOUBLE_EXP,
    STATE_DOUBLE_EXP_SIGN,
    STATE_DOUBLE_EXP_DIGITS,
    STATE_DOUBLE_EXP_UNDERSCORE,
    STATE_STRING_START,
    STATE_STRING_SECOND_QUOTE,
    STATE_STRING_BODY,
    STATE_STRING_ESCAPE,
    STATE_MULTILINE_STRING,
    STATE_MULTILINE_QUOTE_1,
    STATE_MULTILINE_QUOTE_2,
    STATE_ASSIGN,       // '=' -> '='
    STATE_EXCLAMATION,  // '!' -> '='
    STATE_LESS_THAN,    // '<' -> '='
    STATE_GREATER_THAN, // '>' -> '='
    STATE_SLASH,        // '/' -> '/' / '*'
    STATE_LINE_COMMENT,
    STATE_BLOCK_COMMENT,
    STATE_BLOCK_COMMENT_END
} ScannerState;

//==================================================
// DynamicString str.h/c
//==================================================
static DynamicString token_buffer;
static bool buffer_initialized = false;

//====================================================================================================
// Funkcia na ziskanie dalsieho tokenu zo zdrojoveho suboru
//====================================================================================================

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

    //====================================================================================================
    // Skenerovy stavovy automat
    //====================================================================================================
    ScannerState state = STATE_START;
    int lexeme;

    while (1) {
        lexeme = fgetc(source_file);

        switch (state) {

        //====================================================================================================
        case STATE_START:
            //====================================================================================================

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
            //==================================================
            return 1; // Neocakavany znak, vrati chybu lex

        //==================================================
        case STATE_IDENTIFIER:
            //==================================================
            break;

        //==================================================
        case STATE_AT:
            //==================================================
            break;

        //====================================================================================================
        // Ciselne literaly (cele a desatinne, exponent a underscores)
        //====================================================================================================

        //==================================================
        case STATE_INT:
            //==================================================
            break;

        //==================================================
        case STATE_INT_UNDERSCORE:
            //==================================================
            break;

        //==================================================
        case STATE_DOUBLE_DOT:
            //==================================================
            break;

        //==================================================
        case STATE_DOUBLE_FRAC:
            //==================================================
            break;

        //==================================================
        case STATE_DOUBLE_FRAC_UNDERSCORE:
            //==================================================
            break;

        //==================================================
        case STATE_DOUBLE_EXP:
            //==================================================
            break;

        //==================================================
        case STATE_DOUBLE_EXP_SIGN:
            //==================================================
            break;

        //==================================================
        case STATE_DOUBLE_EXP_DIGITS:
            //==================================================
            break;

        //==================================================
        case STATE_DOUBLE_EXP_UNDERSCORE:
            //==================================================
            break;

        //====================================================================================================
        // Stringy a viacriadkove retazce
        //====================================================================================================

        //==================================================
        case STATE_STRING_START:
            //==================================================
            break;

        //==================================================
        case STATE_STRING_SECOND_QUOTE:
            //==================================================
            break;

        //==================================================
        case STATE_STRING_BODY:
            //==================================================
            break;

        //==================================================
        case STATE_STRING_ESCAPE:
            //==================================================
            break;

        //==================================================
        case STATE_MULTILINE_STRING:
            //==================================================
            break;

        //==================================================
        case STATE_MULTILINE_QUOTE_1:
            //==================================================
            break;

        //==================================================
        case STATE_MULTILINE_QUOTE_2:
            //==================================================
            break;

        //====================================================================================================
        // Stavy pre zlozene operatory (!=, ==, <=, >=)
        //====================================================================================================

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

        //====================================================================================================
        // Komentare riadkove a blokove
        //====================================================================================================

        //==================================================
        case STATE_SLASH:
            //==================================================
            if (lexeme == '/') {
                state = STATE_LINE_COMMENT;
                break;
            }
            if (lexeme == '*') {
                state = STATE_BLOCK_COMMENT;
                break;
            }
            ungetc(lexeme, source_file);
            token->type = TOKEN_DIV;
            return 0;

        //==================================================
        case STATE_LINE_COMMENT:
            //==================================================
            break;

        //==================================================
        case STATE_BLOCK_COMMENT:
            //==================================================
            break;

        //==================================================
        case STATE_BLOCK_COMMENT_END:
            //==================================================
            break;

        default:
            return 1; // Neznamy stav
        }
    }
}
