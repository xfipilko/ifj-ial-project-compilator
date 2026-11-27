/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: scanner.h
 * Autor: Luptak Marek xluptam00
 * Popis: Rozhranie lexikalneho analyzatora (tokeny, struktura Token, funkcie skenera)
 *        s podporou rozsireni ++FUNEXP, ++BOOLTHEN, ++CONTROL, ++VALMEM, ++INTERPOLATEDS,
 *        ++EXTKW, ++PARAMLISTS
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

#include <stdbool.h>
#include <stdio.h>

// Token types
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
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

    // 3.1 Additional Keywords (rozsirenia)
    TOKEN_KW_BOOL,   // Boolean (++BOOLTHEN)
    TOKEN_KW_CASE,   // case
    TOKEN_KW_CLASS,  // class
    TOKEN_KW_EXTENS, // extension (++EXTKW)
    TOKEN_KW_FOR,    // for (++CONTROL)
    TOKEN_KW_LIST,   // List
    TOKEN_KW_MATCH,  // match
    TOKEN_KW_TYPE,   // type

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
    TOKEN_LPAREN,     // ( (++FUNEXP, ++PARAMLISTS, ++EXTKW)
    TOKEN_RPAREN,     // ) (++FUNEXP, ++PARAMLISTS, ++EXTKW)
    TOKEN_COLON,      // :
    TOKEN_COMMA,      // , (++FUNEXP, ++PARAMLISTS)
    TOKEN_SEMICOLON,  // ;
    TOKEN_DOT,        // . (prolog, ++VALMEM, ++EXTKW)
    TOKEN_AT_MAIN,    // @main
    TOKEN_UNDERSCORE, // _

    // 6. ++BOOLTHEN
    TOKEN_KW_TRUE,  // true (++BOOLTHEN)
    TOKEN_KW_FALSE, // false (++BOOLTHEN)
    TOKEN_NOT,      // ! (++BOOLTHEN)
    TOKEN_AND,      // && (++BOOLTHEN)
    TOKEN_OR,       // || (++BOOLTHEN)

    // 7. ++CONTROL
    TOKEN_LARROW // <- (++CONTROL)
} TokenType;
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Token structure
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

/**
 * Struktura udavajuca typ hodnoty long/double/char*.
 */
typedef union {
    long long_val;
    double double_val;
    char *str_val;
} TokenValue;

/**
 * Struktura tokenu obsahujuca typ, hodnotu, riadok a priznak EOL vnutri zatvoriek
 * (pouzite pre koncovu ciarku pri ++FUNEXP, ++PARAMLISTS, ++EXTKW).
 */
typedef struct {
    TokenType type;
    TokenValue value;
    int line;
    bool newline_before;
} Token;
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Token functions
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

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
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
