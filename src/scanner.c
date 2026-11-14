/*
 * Projekt: IFJ26
 * Subor:   scanner.c
 * Autor:   Marek Luptak xluptam00
 */

#include "scanner.h"
#include "str.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//====================================================================================================
// Deklaracia statickych premennych pre zdrojovy subor a aktualny riadok
//====================================================================================================
// Premenne pre citanie zdrojoveho suboru a aktualny riadok
static FILE *source_file;
static int current_line = 1;

// Premenne pre peekovanie tokenu (lookahead)
static Token peeked_token;
static bool has_peeked_token = false;

// Indentovanie a dedentovanie pre bloky
#define MAX_INDENT_LEVELS 128

static int indent_stack[MAX_INDENT_LEVELS];
static int indent_top = 0;
static int dedent_count = 0;
static int paren_level = 0;
static bool indent_await = true;
static bool need_eol = false;
//====================================================================================================
// Inicializacna funkcia skenera, ktora nastavi zdrojovy subor a riadok na 1
//====================================================================================================
void scanner_init(FILE *source) {
    source_file = source;
    current_line = 1;

    if (has_peeked_token) {
        token_free(&peeked_token);
        has_peeked_token = false;
    }

    // Vynulovane pre indentovanie a dedentovanie
    indent_stack[0] = 0;
    indent_top = 0;
    dedent_count = 0;
    paren_level = 0;
    indent_await = true;
    need_eol = false;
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
    STATE_INDENT,
    STATE_IDENTIFIER,
    STATE_AT,
    STATE_INT,
    STATE_INT_UNDERSCORE,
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
// Pomocna funkcia na zistenie ci retazec zodpoveda klucovemu slovu
//====================================================================================================
static TokenType get_keyword_type(DynamicString *str) {
    if (str_cmp_kw(str, "def") == 0)
        return TOKEN_KW_DEF;
    if (str_cmp_kw(str, "do") == 0)
        return TOKEN_KW_DO;
    if (str_cmp_kw(str, "Double") == 0)
        return TOKEN_KW_DOUBLE;
    if (str_cmp_kw(str, "else") == 0)
        return TOKEN_KW_ELSE;
    if (str_cmp_kw(str, "if") == 0)
        return TOKEN_KW_IF;
    if (str_cmp_kw(str, "import") == 0)
        return TOKEN_KW_IMPORT;
    if (str_cmp_kw(str, "Int") == 0)
        return TOKEN_KW_INT;
    if (str_cmp_kw(str, "return") == 0)
        return TOKEN_KW_RETURN;
    if (str_cmp_kw(str, "String") == 0)
        return TOKEN_KW_STRING;
    if (str_cmp_kw(str, "then") == 0)
        return TOKEN_KW_THEN;
    if (str_cmp_kw(str, "Unit") == 0)
        return TOKEN_KW_UNIT;
    if (str_cmp_kw(str, "val") == 0)
        return TOKEN_KW_VAL;
    if (str_cmp_kw(str, "var") == 0)
        return TOKEN_KW_VAR;
    if (str_cmp_kw(str, "while") == 0)
        return TOKEN_KW_WHILE;

    // Mozne rozsirenia
    if (str_cmp_kw(str, "Boolean") == 0)
        return TOKEN_KW_BOOL;
    if (str_cmp_kw(str, "case") == 0)
        return TOKEN_KW_CASE;
    if (str_cmp_kw(str, "class") == 0)
        return TOKEN_KW_CLASS;
    if (str_cmp_kw(str, "extension") == 0)
        return TOKEN_KW_EXTENS;
    if (str_cmp_kw(str, "for") == 0)
        return TOKEN_KW_FOR;
    if (str_cmp_kw(str, "List") == 0)
        return TOKEN_KW_LIST;
    if (str_cmp_kw(str, "match") == 0)
        return TOKEN_KW_MATCH;
    if (str_cmp_kw(str, "type") == 0)
        return TOKEN_KW_TYPE;

    return TOKEN_IDENTIFIER;
}

//====================================================================================================
// Funkcia na ziskanie dalsieho tokenu zo zdrojoveho suboru
//====================================================================================================

int scanner_get_next_token(Token *token) {
    // Kontrola vstupnych parametrov
    if (source_file == NULL || token == NULL) {
        return 99;
    }

    // Ak je peeked_token uz vytvoreny, tak ho vrati a nastavi has_peeked_token na false
    if (has_peeked_token) {
        *token = peeked_token;
        has_peeked_token = false;
        peeked_token.value.str_val = NULL;
        return 0;
    }

    // Ak este ostal TOKEN_BLOCK_END z viacnasobneho vynorenia
    if (dedent_count > 0) {
        token->type = TOKEN_BLOCK_END;
        token->line = current_line;
        token->value.str_val = NULL;
        dedent_count--;
        return 0;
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

    //====================================================================================================
    // Skenerovy stavovy automat
    //====================================================================================================

    ScannerState state = (indent_await && paren_level == 0) ? STATE_INDENT : STATE_START;
    int lexeme;
    int comment_level = 0;      // Pocitadlo pre vnorenie blokovych komentarov
    int spaces = 0;             // Pocitadlo medzier na zaciatku riadku pre indentovanie
    bool has_tab = false;       // Flag pre kontrolu tabulatorov na zaciatku riadku
    bool spaces_locked = false; // Pocitadlo uzamknutych medzier na zaciatku riadku (po zistení tabulatoru)

    token->line = current_line;

    while (1) {
        lexeme = fgetc(source_file);

        switch (state) {

            //====================================================================================================
        case STATE_INDENT:
            //====================================================================================================
            // Prida medzeru ak je na zaciatku riadku a nie je zablokovana
            if (lexeme == ' ') {
                if (!spaces_locked) {
                    spaces++;
                }
                break;
            }
            // Prida tabulator ak je na zaciatku riadku a nie je zablokovany
            if (lexeme == '\t') {
                if (!spaces_locked) {
                    has_tab = true;
                }
                break;
            }

            if (lexeme == '\r') {
                break;
            }
            // Pri konci riadku vynuluje spaces a spaces_locked a inkrementuje current_line
            if (lexeme == '\n') {
                current_line++;
                spaces = 0;
                has_tab = false;
                spaces_locked = false;
                token->line = current_line;
                break;
            }
            // Pri / prejde na stavy pre riadkove a blokove komentare
            if (lexeme == '/') {
                int next = fgetc(source_file);
                if (next == '/') {
                    state = STATE_LINE_COMMENT;
                    break;
                }
                if (next == '*') {
                    spaces_locked = true;
                    state = STATE_BLOCK_COMMENT;
                    break;
                }
                ungetc(next, source_file);
            }
            // Koniec subory EOF (EOF je interny priznak, nie symbol, nevracia sa cez ungetc)
            if (lexeme == EOF) {
                indent_await = false;
                token->line = current_line;
                // Ak ostali odsadenia vratime prvy TOKEN_BLOCK_END a ostatok pri kontrole dedent_count
                if (indent_top > 0) {
                    dedent_count = indent_top - 1;
                    indent_top = 0;
                    token->type = TOKEN_BLOCK_END;
                    return 0;
                }
                token->type = TOKEN_EOF;
                return 0;
            }
            // Prisiel prvy realny znak na riadku: TAB + neprazdny riadok je chyba
            if (has_tab) {
                return 1;
            }

            ungetc(lexeme, source_file);
            indent_await = false;
            token->line = current_line;

            // 1. Väčšie odsadenie -> novy blok
            if (spaces > indent_stack[indent_top]) {
                if (indent_top + 1 >= MAX_INDENT_LEVELS) {
                    return 99;
                }
                indent_stack[++indent_top] = spaces;
                token->type = TOKEN_BLOCK_BEG;
                return 0;
            }
            // 2. Menšie odsadenie -> koniec jedneho alebo viacerych blokov
            else if (spaces < indent_stack[indent_top]) {
                int closed = 0;
                // Porovnava aktualnu uroven odsadenia s medzerami a pocita kolko blokov sa zatvori
                while (indent_top > 0 && indent_stack[indent_top] > spaces) {
                    indent_top--;
                    closed++;
                }
                // Zachyti chybu neplatneho odsadenia
                if (indent_stack[indent_top] != spaces) {
                    return 1;
                }
                // Ukonci uroven odsadenia a nastavi dedent_count pre ukoncenie dalsich moznych odsadeni
                dedent_count = closed - 1;
                token->type = TOKEN_BLOCK_END;
                return 0;
            }
            // 3. Rovnake odsadenie -> pokracujeme do STATE_START po prvy token
            else {
                state = STATE_START;
                break;
            }

            //====================================================================================================
        case STATE_START:
            //====================================================================================================

            //==================================================
            // 1. Preskakovanie medzier a CR
            if (lexeme == ' ' || lexeme == '\r' || lexeme == '\t') {
                continue;
            }

            // 1.1 Koniec riadku LF
            if (lexeme == '\n') {
                current_line++;
                // Ak je v zatvorkach pokracuje, ak nie prepne na STATE_INDENT
                if (paren_level > 0) {
                    continue;
                }
                indent_await = true; // Prepnutie na STATE_INDENT v dalsom volani

                // Ak predosly riadok obsahoval nejake tokeny vrati EOL
                if (need_eol) {
                    need_eol = false;
                    token->type = TOKEN_EOL;
                    return 0;
                }
                // Prazdny riadok, parser nesmie dostat dva EOL po sebe, preto iba vynuluje
                spaces = 0;
                has_tab = false;
                spaces_locked = false;
                token->line = current_line;
                state = STATE_INDENT;
                break;
            }

            //==================================================
            // 2. Koniec suboru EOF
            if (lexeme == EOF) {
                // Predosly riadok mal tokeny -> EOL
                if (need_eol) {
                    need_eol = false;
                    token->type = TOKEN_EOL;
                    return 0;
                }
                // Je v zanoreni -> vynorenie vsetkych blokov
                if (indent_top > 0) {
                    dedent_count = indent_top - 1;
                    indent_top = 0;
                    token->type = TOKEN_BLOCK_END;
                    return 0;
                }
                // Inak iba EOF
                token->type = TOKEN_EOF;
                return 0;
            }

            // Kazdy znak okrem '/' (moze to byt komentar) znamena, ze riadok obsahuje token
            if (lexeme != '/') {
                need_eol = true;
            }

            //=================================================
            // 2.1. @main
            if (lexeme == '@') {
                state = STATE_AT;
                break;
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
                // Pocitadlo zanorenie zatvorkami
                paren_level++;
                token->type = TOKEN_LPAREN;
                return 0;
            }
            if (lexeme == ')') {
                // Pocitadlo vynorenia zatvorkami
                if (paren_level > 0) {
                    paren_level--;
                }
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
            // 5 Identifikatory a klucove slova (pismeno alebo podtrzitko)
            if ((lexeme >= 'a' && lexeme <= 'z') || (lexeme >= 'A' && lexeme <= 'Z') || lexeme == '_') {
                str_add_char(&token_buffer, lexeme);
                state = STATE_IDENTIFIER;
                break;
            }

            //==================================================
            // 6 Ciselne literaly (cele a desatinne)
            if (lexeme >= '1' && lexeme <= '9') {
                str_add_char(&token_buffer, lexeme);
                state = STATE_INT;
                break;
            }

            //==================================================
            // 6.1 Ciselny literal zacina nulou (0)
            if (lexeme == '0') {
                str_add_char(&token_buffer, lexeme);
                state = STATE_INT;
                break;
            }
            //==================================================
            // 6.2 Ciselny literal zacina bodkou (.) - desatinne cislo
            if (lexeme == '.') {
                int next = fgetc(source_file);
                if (isdigit(next)) {
                    str_add_char(&token_buffer, (char)lexeme);
                    str_add_char(&token_buffer, (char)next);
                    state = STATE_DOUBLE_FRAC;
                    break;
                }
                ungetc(next, source_file);
                token->type = TOKEN_DOT;
                return 0;
            }
            //==================================================
            // 7 Retazce a viacriadkove retazce
            if (lexeme == '"') {
                state = STATE_STRING_START;
                break;
            }

            //==================================================
            return 1; // Neocakavany znak, vrati chybu lex

            //====================================================================================================
            // Stavy pre identifikatory a klucove slova
            //====================================================================================================

            //==================================================
        case STATE_IDENTIFIER:
            //==================================================

            // Zapis (pismena, cislice, podtrzitko)
            if (isalnum(lexeme) || lexeme == '_') {
                str_add_char(&token_buffer, lexeme);
                break;
            }
            // Ak je iba samotne "_"
            if (token_buffer.length == 1 && token_buffer.data[0] == '_') {
                return 1;
            }
            // Keywords podla funkcie get_keyword_type
            ungetc(lexeme, source_file);
            TokenType keyword_type = get_keyword_type(&token_buffer);
            if (keyword_type != TOKEN_IDENTIFIER) {
                token->type = keyword_type;
                return 0;
            }

            // Ak nie je klucove slovo, ide o identifikator
            token->type = TOKEN_IDENTIFIER;
            // Malloc pre parserov lookahead, aby sa token->value.str_val neprepisoval pri dalsom volani
            // skenera
            token->value.str_val = (char *)malloc((token_buffer.length + 1) * sizeof(char));
            if (token->value.str_val == NULL) {
                return 99; // Interna chyba (zlyhanie alokacie)
            }
            strcpy(token->value.str_val, token_buffer.data);
            return 0;

        //==================================================
        case STATE_AT: {
            //==================================================
            // Kontrola, ci po znaku '@' nasleduje "main"
            char expected_str[] = "main";
            for (int lex = 0; lex < 4; lex++) {
                if (lexeme != expected_str[lex]) {
                    return 1;
                }
                lexeme = fgetc(source_file);
            }
            // Kontrola 5teho znaku po "@main" (musí byť EOF, whitespace alebo interpunkcia)
            if (isalnum(lexeme) || lexeme == '_') {
                return 1;
            }
            token->type = TOKEN_AT_MAIN;
            ungetc(lexeme, source_file);
            return 0;
        }
        //====================================================================================================
        // Ciselne literaly (cele a desatinne, exponent a underscores)
        //====================================================================================================

        //==================================================
        case STATE_INT:
            //==================================================
            // Cele cislo nesmie zacinat nulou (01)
            if (token_buffer.length == 1 && token_buffer.data[0] == '0' && isdigit(lexeme)) {
                return 1;
            }
            // Cele cislo (12)
            if (isdigit(lexeme)) {
                str_add_char(&token_buffer, (char)lexeme);
                break;
            }
            // Underscore (nemoze nasledovat po nule 0_)
            if (lexeme == '_') {
                if (token_buffer.length == 1 && token_buffer.data[0] == '0') {
                    return 1;
                }
                state = STATE_INT_UNDERSCORE;
                break;
            }

            // Desatinne cislo (12.34)
            if (lexeme == '.') {

                int next = fgetc(source_file);
                if (isdigit(next)) {
                    str_add_char(&token_buffer, (char)lexeme);
                    str_add_char(&token_buffer, (char)next);
                    state = STATE_DOUBLE_FRAC;
                    break;
                }
                ungetc(next, source_file);
                ungetc(lexeme, source_file);
                token->type = TOKEN_INT_LIT;
                // Opravena syntax, prevod string to long
                token->value.long_val = strtol(token_buffer.data, NULL, 10);
                return 0;
            }
            // Exponent (12e3)
            if (lexeme == 'e' || lexeme == 'E') {
                str_add_char(&token_buffer, (char)lexeme);
                state = STATE_DOUBLE_EXP;
                break;
            }
            if (isalpha(lexeme)) {
                return 1;
            }

            // Cokolvek ine znamena koniec
            ungetc(lexeme, source_file);
            token->type = TOKEN_INT_LIT;
            // Opravena syntax, prevod string to long
            token->value.long_val = strtol(token_buffer.data, NULL, 10);
            return 0;

        //==================================================
        case STATE_INT_UNDERSCORE:
            //==================================================
            if (isdigit(lexeme)) {
                str_add_char(&token_buffer, (char)lexeme);
                state = STATE_INT;
                break;
            }
            return 1; // Underscore musi nasledovat cislica

        //==================================================
        case STATE_DOUBLE_FRAC:
            //==================================================

            // Desatinne cislo (12.34)
            if (isdigit(lexeme)) {
                str_add_char(&token_buffer, (char)lexeme);
                break;
            }
            // _ (underscore) moze oddelovat cislice (12.34_56)
            if (lexeme == '_') {
                state = STATE_DOUBLE_FRAC_UNDERSCORE;
                break;
            }
            // exponent (12.34e5)
            if (lexeme == 'e' || lexeme == 'E') {
                str_add_char(&token_buffer, (char)lexeme);
                state = STATE_DOUBLE_EXP;
                break;
            }
            // d/D unkocuje desatinne cislo ale NEMUSI (12.34d)
            if (lexeme == 'd' || lexeme == 'D') {
                token->type = TOKEN_DOUBLE_LIT;
                token->value.double_val = strtod(token_buffer.data, NULL);
                return 0;
            }
            // Akekolvek ine alpha je neplatne (12.34a)
            if (isalpha(lexeme)) {
                return 1;
            }
            // Medzera, interpunkcia alebo EOF ukoncuje desatinne cislo (12.34)
            ungetc(lexeme, source_file);
            token->type = TOKEN_DOUBLE_LIT;
            token->value.double_val = strtod(token_buffer.data, NULL);
            return 0;

        //==================================================
        case STATE_DOUBLE_FRAC_UNDERSCORE:
            //==================================================
            // Musi nasledovat cislica, inak je to lexikalna chyba (12.34_)
            if (isdigit(lexeme)) {
                str_add_char(&token_buffer, (char)lexeme);
                state = STATE_DOUBLE_FRAC;
                break;
            }
            return 1;

        //==================================================
        case STATE_DOUBLE_EXP:
            //==================================================
            //+/- oznacuju *10^x a *10^-x, musia nasledovat cislice (12.34e+ alebo 12.34e-)
            if (lexeme == '+' || lexeme == '-') {
                str_add_char(&token_buffer, (char)lexeme);
                state = STATE_DOUBLE_EXP_SIGN;
                break;
            }
            // Obycajny cislicovy exponent (12.34e5)
            if (isdigit(lexeme)) {
                str_add_char(&token_buffer, (char)lexeme);
                state = STATE_DOUBLE_EXP_DIGITS;
                break;
            }
            return 1;

        //==================================================
        case STATE_DOUBLE_EXP_SIGN:
            //==================================================
            //+/- musi nasledovat cislica, inak je to lexikalna chyba (12.34e+ alebo 12.34e-)
            if (isdigit(lexeme)) {
                str_add_char(&token_buffer, (char)lexeme);
                state = STATE_DOUBLE_EXP_DIGITS;
                break;
            }
            return 1;

        //==================================================
        case STATE_DOUBLE_EXP_DIGITS:
            //==================================================
            // Cislica za exponentom (12.34e5)
            if (isdigit(lexeme)) {
                str_add_char(&token_buffer, (char)lexeme);
                break;
            }
            // Underscore moze oddelovat cislice (12.34e5_6)
            if (lexeme == '_') {
                state = STATE_DOUBLE_EXP_UNDERSCORE;
                break;
            }
            // Ukoncenie desatinneho cisla (12.34e5d)
            if (lexeme == 'd' || lexeme == 'D') {
                token->type = TOKEN_DOUBLE_LIT;
                token->value.double_val = strtod(token_buffer.data, NULL);
                return 0;
            }
            // Akekolvek ine alpha je neplatne (12.34e5a)
            if (isalpha(lexeme)) {
                return 1;
            }
            // Medzera, interpunkcia alebo EOF ukoncuje desatinne cislo (12.34e5)
            ungetc(lexeme, source_file);
            token->type = TOKEN_DOUBLE_LIT;
            token->value.double_val = strtod(token_buffer.data, NULL);
            return 0;

        //==================================================
        case STATE_DOUBLE_EXP_UNDERSCORE:
            //==================================================
            // Underscore moze oddelovat cislice (12.34e5_6), musi nasledovat cislica
            if (isdigit(lexeme)) {
                str_add_char(&token_buffer, (char)lexeme);
                state = STATE_DOUBLE_EXP_DIGITS;
                break;
            }
            return 1;

        //====================================================================================================
        // Stringy a viacriadkove retazce
        //====================================================================================================

        //==================================================
        case STATE_STRING_START:
            //==================================================
            if (lexeme == '"') {
                state = STATE_STRING_SECOND_QUOTE; // Druha vstupna uvodzovka
                break;
            }
            if (lexeme == '\\') {
                state = STATE_STRING_ESCAPE; // escape
                break;
            }
            // /\n alebo /EOF lex chyba
            if (lexeme == '\n' || lexeme == EOF) {
                return 1;
            }
            // "string
            str_add_char(&token_buffer, (char)lexeme);
            state = STATE_STRING_BODY;
            break;

        //==================================================
        case STATE_STRING_SECOND_QUOTE:
            //==================================================

            if (lexeme == '"') {
                state = STATE_MULTILINE_STRING; // Tretia vstupna uvodzovka
                break;
            }
            ungetc(lexeme, source_file);
            token->type = TOKEN_STRING_LIT;
            token->value.str_val = (char *)malloc((token_buffer.length + 1) * sizeof(char));
            if (token->value.str_val == NULL) {
                return 99;
            }
            strcpy(token->value.str_val, token_buffer.data);
            return 0;

        //==================================================
        case STATE_STRING_BODY:
            //==================================================
            if (lexeme == '"') {
                // Ukoncenie bezneho retazca
                token->type = TOKEN_STRING_LIT;
                token->value.str_val = (char *)malloc((token_buffer.length + 1) * sizeof(char));
                if (token->value.str_val == NULL)
                    return 99;
                strcpy(token->value.str_val, token_buffer.data);
                return 0;
            }
            if (lexeme == '\\') {
                state = STATE_STRING_ESCAPE;
                break;
            }
            if (lexeme == '\n' || lexeme == EOF) {
                return 1;
            }
            str_add_char(&token_buffer, (char)lexeme);
            break;

        //==================================================
        case STATE_STRING_ESCAPE:
            //==================================================
            // IFJ26 povoluje: \\, \", \n, \r, \t
            if (lexeme == '\\')
                str_add_char(&token_buffer, '\\');
            else if (lexeme == '"')
                str_add_char(&token_buffer, '"');
            else if (lexeme == 'n')
                str_add_char(&token_buffer, '\n');
            else if (lexeme == 'r')
                str_add_char(&token_buffer, '\r');
            else if (lexeme == 't')
                str_add_char(&token_buffer, '\t');
            else {
                return 1;
            }
            state = STATE_STRING_BODY;
            break;

        //==================================================
        case STATE_MULTILINE_STRING:
            //==================================================
            if (lexeme == EOF) {
                return 1;
            }

            if (lexeme == '\n') {
                current_line++;
                str_add_char(&token_buffer, '\n');
                break;
            }
            if (lexeme == '"') {
                state = STATE_MULTILINE_QUOTE_1; // Prva koncova uvodzovka
                break;
            }
            str_add_char(&token_buffer, (char)lexeme);
            break;

        //==================================================
        case STATE_MULTILINE_QUOTE_1:
            //==================================================
            if (lexeme == '"') {
                state = STATE_MULTILINE_QUOTE_2; // Druha koncova uvodzovka
                break;
            }
            // uvodzovka v texte prida a pokracuje
            str_add_char(&token_buffer, '"');
            ungetc(lexeme, source_file);
            state = STATE_MULTILINE_STRING;
            break;

        //==================================================
        case STATE_MULTILINE_QUOTE_2:
            //==================================================
            if (lexeme == '"') { // Tretiu koncovu uvodzovka
                token->type = TOKEN_STRING_LIT;
                token->value.str_val = (char *)malloc((token_buffer.length + 1) * sizeof(char));
                if (token->value.str_val == NULL)
                    return 99;
                strcpy(token->value.str_val, token_buffer.data);
                return 0;
            }
            // dve uvodzovky vnutri textu
            str_add_char(&token_buffer, '"');
            str_add_char(&token_buffer, '"');
            ungetc(lexeme, source_file);
            state = STATE_MULTILINE_STRING;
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
            // Nejedna sa o komentar, vratime '/' ako token
            ungetc(lexeme, source_file);
            need_eol = true; // nasleduju tokeny pretoze samotne '/' je token
            token->type = TOKEN_DIV;
            return 0;

        //==================================================
        case STATE_LINE_COMMENT:
            //==================================================
            // Preskocime vsetky znaky az po koniec riadku alebo EOF
            if (lexeme == '\n' || lexeme == EOF) {
                ungetc(lexeme, source_file);
                state = indent_await ? STATE_INDENT : STATE_START;
            }
            break;

        //==================================================
        case STATE_BLOCK_COMMENT:
            //==================================================
            // Ukoncenie bez vynorenia alebo dlasi riadok
            if (lexeme == EOF) {
                return 1;
            }
            if (lexeme == '\n') {
                current_line++;

                // Kontrola konca blokoveho komentar
            } else if (lexeme == '*') {
                state = STATE_BLOCK_COMMENT_END;

                // Zanorenie
            } else if (lexeme == '/') {
                int next_lexeme = fgetc(source_file);
                // Zvysime zanorenie blokoveho komentar
                if (next_lexeme == '*') {
                    comment_level++;
                } else {
                    ungetc(next_lexeme, source_file);
                }
            }
            break;

        //==================================================
        case STATE_BLOCK_COMMENT_END:
            //==================================================
            // Koniec alebo znizenie stupna zanorenia
            if (lexeme == '/') {
                if (comment_level == 0) {
                    // Ukoncenie blokoveho komentar
                    state = indent_await ? STATE_INDENT : STATE_START;
                } else {
                    comment_level--;
                    state = STATE_BLOCK_COMMENT;
                }
                break;
            }

            // * pokracuje v kontrole konca blok komentar
            if (lexeme == '*') {
                break;
            }

            // Iny znak
            else {
                if (lexeme == EOF) {
                    return 1;
                }
                if (lexeme == '\n') {
                    current_line++;
                }
                state = STATE_BLOCK_COMMENT;
            }
            break;

        default:
            return 1; // Neznamy stav
        }
    }
}

//====================================================================================================
// Funkcia na nahliadnutie do dalsieho tokenu Lookahead, bez jeho odstranenia zo vstupu
//====================================================================================================
int scanner_peek_token(Token *token) {
    if (source_file == NULL || token == NULL) {
        return 99;
    }

    // Ak je peeked_token prazdny vytvori ho
    if (!has_peeked_token) {
        int result = scanner_get_next_token(&peeked_token);
        if (result != 0) {
            return result;
        }
        has_peeked_token = true;
    }

    // Ak uz nieje prazdny tak ho skopiruje do 'token'
    *token = peeked_token;

    if ((peeked_token.type == TOKEN_IDENTIFIER || peeked_token.type == TOKEN_STRING_LIT) &&
        peeked_token.value.str_val != NULL) {
        token->value.str_val = malloc(strlen(peeked_token.value.str_val) + 1);
        if (token->value.str_val == NULL) {
            return 99;
        }
        strcpy(token->value.str_val, peeked_token.value.str_val);
    }
    return 0;
}
