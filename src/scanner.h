/**
 * Projekt: IFJ26
 * Subor:   scanner.h
 * Autor:   Marek Luptak xluptam00
 */

#pragma once

#include <stdbool.h>
#include <stdio.h>

// ====================================================================================================
// Token types
// ====================================================================================================

typedef enum {
    // 1. Special types
    TOKEN_EOF,       // End of File
    TOKEN_EOL,       // End of logic line
    TOKEN_BLOCK_BEG, // Beginning of block
    TOKEN_BLOCK_END, // Ending of block

    // 2. Literals
    TOKEN_IDENTIFIER, // Identifikator premennej
    TOKEN_INT_LIT,
    TOKEN_DOUBLE_LIT,
    TOKEN_STRING_LIT,

    // 3. Keywords
    TOKEN_KW_DEF,    // def
    TOKEN_KW_DO,     // do
    TOKEN_KW_DOUBLE, // Double
    TOKEN_KW_ELSE,   // else
    TOKEN_KW_IF,     // if
    TOKEN_KW_IMPORT, // import
    TOKEN_KW_INT,    // Int
    TOKEN_KW_RETURN, // return
    TOKEN_KW_STRING, // String
    TOKEN_KW_THEN,   // then
    TOKEN_KW_UNIT,   // Unit
    TOKEN_KW_VAL,    // val
    TOKEN_KW_VAR,    // var
    TOKEN_KW_WHILE,  // while

    // 3.1 Additional Keywords
    TOKEN_KW_BOOL,   // Boolean
    TOKEN_KW_CASE,   // Case
    TOKEN_KW_CLASS,  // Class
    TOKEN_KW_EXTENS, // Extension
    TOKEN_KW_FOR,    // For
    TOKEN_KW_LIST,   // List
    TOKEN_KW_MATCH,  // Match
    TOKEN_KW_TYPE,   // Type

    // 4. Operators
    TOKEN_PLUS,   // +
    TOKEN_MINUS,  // -
    TOKEN_MUL,    // *
    TOKEN_DIV,    // /
    TOKEN_ASSIGN, // =
    TOKEN_EQ,     // ==
    TOKEN_NEQ,    // !=
    TOKEN_LT,     // <
    TOKEN_LTE,    // <=
    TOKEN_GT,     // >
    TOKEN_GTE,    // >=

    // 5. Other
    TOKEN_LPAREN,     // (
    TOKEN_RPAREN,     // )
    TOKEN_COLON,      // :
    TOKEN_COMMA,      // ,
    TOKEN_SEMICOLON,  // ;
    TOKEN_DOT,        // .
    TOKEN_AT_MAIN,    // @main
    TOKEN_UNDERSCORE, // _

    // 6. BOOLTHEN
    TOKEN_KW_TRUE,
    TOKEN_KW_FALSE,
    TOKEN_NOT,
    TOKEN_AND,
    TOKEN_OR,
    TOKEN_LARROW // <-
} TokenType;

// ====================================================================================================
// Token structure
// ====================================================================================================

/**
 * Struktura udavajuca typ hodnoty long/double/char*.
 */
typedef union {
    long long_val;
    double double_val;
    char *str_val;
} TokenValue;

/**
 * Struktura tokenu obsahujuca typ, hodnotu, riadok a informaciu o tom, ci pred nim bol EOL.
 */
typedef struct {
    TokenType type;
    TokenValue value;
    int line;
    bool newline_before;
} Token;

// ====================================================================================================
// Token functions
// ====================================================================================================

/**
 * Inicializuje skener na citanie zo zdrojoveho suboru.
 * @param source Ukazovatel na vstupny subor (napr. stdin).
 */
void scanner_init(FILE *source);

/**
 * Zavola dalsi token od scannera.
 * @param token Ukazovatel na strukturu 'token'.
 * @return ERR_OK (0) pri uspechu, ERR_LEX (1) pri lexikalnej chybe, ERR_SYNTAX (2) pri chybe odsadenia v
 * zatvorkach, ERR_INTERNAL (99) pri internej chybe (pravdepodobne alokacia).
 */
int scanner_get_next_token(Token *token);

/**
 * Nahliadne na dalsi token bez jeho spotrebovania.
 * @param token Ukazovatel na strukturu 'token'.
 * @return ERR_OK (0) pri uspechu, ERR_LEX (1), ERR_SYNTAX (2) alebo ERR_INTERNAL (99) pri chybe.
 */
int scanner_peek_token(Token *token);

/**
 * Uvolni dynamicku pamat alokovanu pre token.
 * @param token Ukazovatel na strukturu 'token'.
 */
void token_free(Token *token);

/**
 * Uvolni interne buffery skenera (napr. pri ukonceni prekladu).
 */
void scanner_free(void);
// ====================================================================================================
