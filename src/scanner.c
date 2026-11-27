/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: scanner.c
 * Autor: Luptak Marek xluptam00
 * Popis: Lexikalny analyzator (DKA) s podporou rozsireni ++FUNEXP, ++BOOLTHEN, ++CONTROL,
 *        ++VALMEM, ++INTERPOLATEDS, ++EXTKW, ++PARAMLISTS
 */

/*
 * Vyuzitie AI nastrojov:
 *
 * - Nastroj/modely: GitHub Copilot Pro (rozne modely)
 *   Ucel: predovsetkym In-line suggestions pri pisani kodu a pomoc s doplnenim/upravou komentarov
 *         (bez explicitnych promptov / rozne kratke prompty).
 *
 * - Nastroje/modely: Gemini 3.8 Flash, Gemini 4 Hydrogen
 *   Ucel: debugging, kontrola okrajovych pripadov, refaktorizacia pomocnych funkcii a uprava komentarov
 *         (rozne prompty).
 *
 * - Nastroj/model: Gemini 3.8 Flash
 *   Ucel: vygenerovanie prazdnej kostry switch(state) podla mnou definovaneho enum ScannerState.
 *   Prompt: "Podla tohto mojho enum ScannerState vygeneruj cisto prazdnu C kostru proste switch (state)
 *            so vsetkymi stavmi case nasledovne: (len prazdne case STAV: return ERR_OK kompletne bez
 *            implementacie logiky)."
 */

#include "scanner.h"
#include "error.h"
#include "str.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Deklaracia statickych premennych pre zdrojovy subor a aktualny riadok
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
// Premenne pre citanie zdrojoveho suboru a aktualny riadok
static FILE *source_file;
static int current_line = 1;

// Premenne pre peekovanie tokenu (lookahead)
static Token peeked_token;
static bool has_peeked_token = false;

// Indentovanie a dedentovanie pre bloky
#define MAX_INDENT_LEVELS 128

static int indent_stack[MAX_INDENT_LEVELS]; // Zasobnik pre udrzanie hladin odsadenia
static int indent_top = 0;                  // Index vrcholu zasobnika odsadenia
static int dedent_count = 0;                // Pocet cakajucich dedent tokenov, ktore sa maju emitovat
static int paren_level = 0;      // Pocet otvorenych zatvoriek '(' pre kontrolu dedentovania vnutri zatvoriek
static bool indent_await = true; // Priznak ci sa ma kontrolovat odsadenie na zaciatku riadku
static bool need_eol = false; // Priznak ci sa ma emitovat EOL token na konci riadku (true, dalsi token EOL)
static DynamicString token_buffer;      // Dynamicky retazec pre bufferovanie lexemov
static bool buffer_initialized = false; // Priznak ci bol token_buffer inicializovany
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Premenne pre interpolovane retazce (++INTERPOLATEDS)
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
#define MAX_PENDING_TOKENS 16
#define MAX_INTERP_DEPTH 16

typedef struct {
    bool is_multiline;     // Priznak pre viacriadkovy s"""..."""
    bool in_expr;          // Priznak ci citame vyraz vnutri ${...}
    bool expr_has_tokens;  // Priznak ci bol vo vyraze ${...} aspon jeden token
    int saved_paren_level; // Ulozena uroven zatvoriek pred vstupom do ${...}
} InterpState;

static Token pending_tokens[MAX_PENDING_TOKENS];
static int pending_head = 0;
static int pending_count = 0;
static InterpState interp_stack[MAX_INTERP_DEPTH];
static int interp_top = -1;

//==================================================
// Pomocna funkcia na vycistenie fronty cakajucich tokenov pri interpolacii
static void clear_pending_tokens(void) {
    while (pending_head < pending_count) {
        token_free(&pending_tokens[pending_head]);
        pending_head++;
    }
    pending_head = 0;
    pending_count = 0;
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Inicializacna funkcia skenera, ktora nastavi zdrojovy subor a riadok na 1
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
void scanner_init(FILE *source) {
    source_file = source;
    current_line = 1;

    if (has_peeked_token) {
        token_free(&peeked_token);
        has_peeked_token = false;
    }

    // ++INTERPOLATEDS: Vycistenie frontu a zasobnika interpolacie
    clear_pending_tokens();
    interp_top = -1;

    // Vynulovane pre indentovanie a dedentovanie
    indent_stack[0] = 0;
    indent_top = 0;
    dedent_count = 0;
    paren_level = 0;
    indent_await = true;
    need_eol = false;
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Funkcia na uvolnenie dynamickej pamate alokovanej pre token
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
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
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Funkcia na uvolnenie internych bufferov skenera
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
void scanner_free(void) {
    // Uvolni peeked_token
    if (has_peeked_token) {
        token_free(&peeked_token);
        has_peeked_token = false;
    }
    // ++INTERPOLATEDS: Uvolni cakajuce tokeny z interpolacie
    clear_pending_tokens();
    interp_top = -1;

    // Uvolni token_buffer
    if (buffer_initialized) {
        str_free(&token_buffer);
        buffer_initialized = false;
    }
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// DKA Stavy skenera
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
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
    STATE_ASSIGN,       // '=' -> '=='
    STATE_EXCLAMATION,  // '!' -> '!=' alebo '!' (++BOOLTHEN)
    STATE_LESS_THAN,    // '<' -> '<=' alebo '<-' (++CONTROL)
    STATE_GREATER_THAN, // '>' -> '>='
    STATE_SLASH,        // '/' -> '//' / '/*'
    STATE_LINE_COMMENT,
    STATE_BLOCK_COMMENT,
    STATE_BLOCK_COMMENT_END,
    STATE_BLOCK_COMMENT_AFTER_NL,
    STATE_AND, // '&' -> '&&' (++BOOLTHEN)
    STATE_OR   // '|' -> '||' (++BOOLTHEN)
} ScannerState;
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Pomocne makra a funkcie
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

// Makro na pridanie znaku do token_buffer a kontrolu alokacie
#define APPEND_CHAR(character)                                                                               \
    do {                                                                                                     \
        if (!str_add_char(&token_buffer, (char)(character))) {                                               \
            return ERR_INTERNAL;                                                                             \
        }                                                                                                    \
    } while (0)

// Pomocna funkcia na vypis diagnostiky chyby skenera na stderr a vratenie chyboveho kodu
static int scanner_fail(int err_code, const char *reason) {
    fprintf(stderr, "[scan L%d] %s\n", current_line, reason);
    return err_code;
}

// Pomocna funkcia na priradenie retazca z token_buffer do tokenu a nastavenie typu
static int token_set_str(Token *token, TokenType type) {
    token->type = type;
    token->value.str_val = (char *)malloc((token_buffer.length + 1) * sizeof(char));
    if (token->value.str_val == NULL) {
        return ERR_INTERNAL;
    }
    strcpy(token->value.str_val, token_buffer.data);
    return ERR_OK;
}

// Pomocna funkcia na priradenie double hodnoty z token_buffer do tokenu a nastavenie typu
static int token_set_double(Token *token) {
    errno = 0;
    double value = strtod(token_buffer.data, NULL);

    // Vyuziva kniznice math.h a errno.h na kontrolu preteceni pri prevode stringu na double
    if (errno == ERANGE && (value == HUGE_VAL || value == -HUGE_VAL)) {
        return scanner_fail(ERR_LEX, "double_overflow");
    }
    token->type = TOKEN_DOUBLE_LIT;
    token->value.double_val = value;
    return ERR_OK;
}

// Pomocna funkcia na spracovanie konca suboru alebo konca bloku pri dedent
static int emit_eof_or_dedent(Token *token) {
    token->line = current_line;
    if (need_eol) {
        need_eol = false;
        token->type = TOKEN_EOL;
        return ERR_OK;
    }
    if (indent_top > 0) {
        dedent_count = indent_top - 1;
        indent_top = 0;
        token->type = TOKEN_BLOCK_END;
        return ERR_OK;
    }
    token->type = TOKEN_EOF;
    return ERR_OK;
}

// Pomocna funkcia na spracovanie desatinneho cisla s d/D suffixom
static int finish_double_with_suffix(Token *token) {
    int next = fgetc(source_file);
    if (isalnum(next) || next == '_') {
        return scanner_fail(ERR_LEX, "double_bad_suffix");
    }
    ungetc(next, source_file);
    return token_set_double(token);
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Pomocna funkcia na zistenie ci retazec zodpoveda klucovemu slovu
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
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
        return TOKEN_KW_BOOL; // ++BOOLTHEN
    if (str_cmp_kw(str, "case") == 0)
        return TOKEN_KW_CASE;
    if (str_cmp_kw(str, "class") == 0)
        return TOKEN_KW_CLASS;
    if (str_cmp_kw(str, "extension") == 0)
        return TOKEN_KW_EXTENS; // ++EXTKW
    if (str_cmp_kw(str, "for") == 0)
        return TOKEN_KW_FOR; // ++CONTROL
    if (str_cmp_kw(str, "List") == 0)
        return TOKEN_KW_LIST;
    if (str_cmp_kw(str, "match") == 0)
        return TOKEN_KW_MATCH;
    if (str_cmp_kw(str, "type") == 0)
        return TOKEN_KW_TYPE;

    // ++BOOLTHEN
    if (str_cmp_kw(str, "false") == 0)
        return TOKEN_KW_FALSE; // ++BOOLTHEN
    if (str_cmp_kw(str, "true") == 0)
        return TOKEN_KW_TRUE; // ++BOOLTHEN

    // ++CONTROL: slova "to", "until", "by" nie su klucove slova, ostavaju ako TOKEN_IDENTIFIER
    return TOKEN_IDENTIFIER;
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Pomocne funkcie pre interpolovane retazce (++INTERPOLATEDS)
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

// Vlozi jednoduchy token do fronty cakajucich tokenov
static int enqueue_simple_token(TokenType type) {
    // Kontrola kapacity frontu
    if (pending_count >= MAX_PENDING_TOKENS) {
        return ERR_INTERNAL;
    }
    pending_tokens[pending_count].type = type;
    pending_tokens[pending_count].line = current_line;
    pending_tokens[pending_count].value.str_val = NULL;
    pending_tokens[pending_count].newline_before = false;
    pending_count++;
    return ERR_OK;
}

// Vlozi retazcovy alebo identifikatorovy token s dynamickou kopiou textu do frontu
static int enqueue_str_token(TokenType type, const char *text) {
    // Kontrola kapacity frontu
    if (pending_count >= MAX_PENDING_TOKENS) {
        return ERR_INTERNAL;
    }
    // Alokacia pamate pre retazec tokenu
    size_t len = strlen(text);
    char *copy = (char *)malloc((len + 1) * sizeof(char));
    if (copy == NULL) {
        return ERR_INTERNAL;
    }
    strcpy(copy, text);

    pending_tokens[pending_count].type = type;
    pending_tokens[pending_count].line = current_line;
    pending_tokens[pending_count].value.str_val = copy;
    pending_tokens[pending_count].newline_before = false;
    pending_count++;
    return ERR_OK;
}

// Vyberie prvy cakajuci token z frontu a ulozi ho do vystupneho tokenu
static int pop_pending_token(Token *token) {
    *token = pending_tokens[pending_head];
    pending_tokens[pending_head].value.str_val = NULL;
    pending_head++;
    // Ak sme vybrali vsetky tokeny, vynulujeme indexy frontu
    if (pending_head >= pending_count) {
        pending_head = 0;
        pending_count = 0;
    }
    return ERR_OK;
}

//==================================================
// Nacita jeden textovy usek interpolovaneho retazca az po '$id', '${' alebo koncovu uvodzovku
static int scan_interp_segment(void) {
    bool is_multi = interp_stack[interp_top].is_multiline;
    str_clear(&token_buffer);

    // Cyklus citania znakov vnutri interpolovaneho retazca
    while (1) {
        int ch = fgetc(source_file);

        // Neocakavany koniec suboru vnutri neukonceneho retazca je lexikalna chyba
        if (ch == EOF) {
            return scanner_fail(ERR_LEX, "interp_unclosed_eof");
        }

        // Spracovanie noveho riadku podla typu retazca
        if (ch == '\n') {
            // V jednoriadkovom s"..." je skutocny koniec riadku zakazany
            if (!is_multi) {
                return scanner_fail(ERR_LEX, "interp_unclosed_nl");
            }
            // Vo viacriadkovom s"""...""" sa novy riadok zapise do textu
            current_line++;
            APPEND_CHAR('\n');
            continue;
        }

        // Spracovanie escape sekvencii (iba v jednoriadkovom s"...")
        if (!is_multi && ch == '\\') {
            int esc = fgetc(source_file);
            // Kontrola povolenych escape sekvencii: \\, \", \n, \r, \t
            if (esc == '\\') {
                APPEND_CHAR('\\');
            } else if (esc == '"') {
                APPEND_CHAR('"');
            } else if (esc == 'n') {
                APPEND_CHAR('\n');
            } else if (esc == 'r') {
                APPEND_CHAR('\r');
            } else if (esc == 't') {
                APPEND_CHAR('\t');
            } else {
                // Nepovolena escape sekvencia
                char msg[32];
                if (isprint(esc)) {
                    snprintf(msg, sizeof(msg), "interp_esc '\\%c'", esc);
                } else {
                    snprintf(msg, sizeof(msg), "interp_esc 0x%02X", (unsigned char)esc);
                }
                return scanner_fail(ERR_LEX, msg);
            }
            continue;
        }

        // Spracovanie uvodzoviek (koniec retazca alebo uvodzovka v texte pri s"""...""")
        if (ch == '"') {
            // V jednoriadkovom s"..." prva neescapovana uvodzovka ukoncuje retazec
            if (!is_multi) {
                if (enqueue_str_token(TOKEN_STRING_LIT, token_buffer.data) != ERR_OK) {
                    return ERR_INTERNAL;
                }
                if (enqueue_simple_token(TOKEN_RPAREN) != ERR_OK) {
                    return ERR_INTERNAL;
                }
                interp_top--;
                return ERR_OK;
            } else {
                // Vo viacriadkovom s"""...""" musia nasledovat tri uvodzovky za sebou
                int q1 = fgetc(source_file);
                if (q1 != '"') {
                    // Iba jedna uvodzovka v texte, zapiseme ju a pokracujeme
                    APPEND_CHAR('"');
                    ungetc(q1, source_file);
                    continue;
                }
                int q2 = fgetc(source_file);
                if (q2 != '"') {
                    // Dve uvodzovky v texte, zapiseme ich a pokracujeme
                    APPEND_CHAR('"');
                    APPEND_CHAR('"');
                    ungetc(q2, source_file);
                    continue;
                }
                // Ak je viac ako 3 uvodzovky na konci, prebytocne patria do textu retazca
                int q3 = fgetc(source_file);
                while (q3 == '"') {
                    APPEND_CHAR('"');
                    q3 = fgetc(source_file);
                }
                ungetc(q3, source_file);

                // Ukoncenie viacriadkoveho s"""..."""
                if (enqueue_str_token(TOKEN_STRING_LIT, token_buffer.data) != ERR_OK) {
                    return ERR_INTERNAL;
                }
                if (enqueue_simple_token(TOKEN_RPAREN) != ERR_OK) {
                    return ERR_INTERNAL;
                }
                interp_top--;
                return ERR_OK;
            }
        }

        // Spracovanie znaku '$' (interpolacia premennej, vyrazu alebo dvojica $$)
        if (ch == '$') {
            int next = fgetc(source_file);

            // Dvojica $$ vlozi jeden znak '$' do retazca
            if (next == '$') {
                APPEND_CHAR('$');
                continue;
            }

            // ++INTERPOLATEDS, ++FUNEXP: Pred $id alebo ${vyraz} vlozime doterajsi text a "+ toStr("
            if (enqueue_str_token(TOKEN_STRING_LIT, token_buffer.data) != ERR_OK ||
                enqueue_simple_token(TOKEN_PLUS) != ERR_OK ||
                enqueue_str_token(TOKEN_IDENTIFIER, "toStr") != ERR_OK ||
                enqueue_simple_token(TOKEN_LPAREN) != ERR_OK) {
                return ERR_INTERNAL;
            }

            // 1. Interpolovany vyraz ${vyraz}
            if (next == '{') {
                // Pridame vnutorne '(' pre toStr((vyraz)), aby ciarka vo vyraze bola syntakticka chyba
                if (enqueue_simple_token(TOKEN_LPAREN) != ERR_OK) {
                    return ERR_INTERNAL;
                }
                interp_stack[interp_top].in_expr = true;
                interp_stack[interp_top].expr_has_tokens = false;
                interp_stack[interp_top].saved_paren_level = paren_level;
                return ERR_OK;
            }
            // 2. Interpolovana premenna $id (musi zacinat pismenom alebo podtrzitkom)
            else if ((next >= 'a' && next <= 'z') || (next >= 'A' && next <= 'Z') || next == '_') {
                str_clear(&token_buffer);
                APPEND_CHAR(next);

                // Nacita zvysne znaky identifikatora (pismena, cislice, podtrzitko)
                int id_ch = fgetc(source_file);
                while (isalnum(id_ch) || id_ch == '_') {
                    APPEND_CHAR(id_ch);
                    id_ch = fgetc(source_file);
                }
                ungetc(id_ch, source_file);

                // Samotne "$_" alebo rezervovane klucove slovo za '$' je lexikalna chyba
                if (token_buffer.length == 1 && token_buffer.data[0] == '_') {
                    return scanner_fail(ERR_LEX, "interp_dollar_uscore");
                }
                if (get_keyword_type(&token_buffer) != TOKEN_IDENTIFIER) {
                    return scanner_fail(ERR_LEX, "interp_dollar_kw");
                }

                // Prida "id ) +" do frontu a pri dalsom vyprazdneni frontu pokracuje v retazci
                if (enqueue_str_token(TOKEN_IDENTIFIER, token_buffer.data) != ERR_OK ||
                    enqueue_simple_token(TOKEN_RPAREN) != ERR_OK ||
                    enqueue_simple_token(TOKEN_PLUS) != ERR_OK) {
                    return ERR_INTERNAL;
                }
                interp_stack[interp_top].in_expr = false;
                return ERR_OK;
            }
            // 3. Iny znak za '$' (napr. cislo, medzera, uvodzovka) je lexikalna chyba
            else {
                char msg[32];
                if (isprint(next)) {
                    snprintf(msg, sizeof(msg), "interp_bad_$ '%c'", next);
                } else {
                    snprintf(msg, sizeof(msg), "interp_bad_$ 0x%02X", (unsigned char)next);
                }
                return scanner_fail(ERR_LEX, msg);
            }
        }

        // Bezne znaky retazca pridame do buffera
        APPEND_CHAR(ch);
    }
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Funkcia na ziskanie dalsieho tokenu zo zdrojoveho suboru (HLAVNY DKA STAVOVY AUTOMAT SKENERA)
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
int scanner_get_next_token(Token *token) {
    // Kontrola vstupnych parametrov
    if (source_file == NULL || token == NULL) {
        return ERR_INTERNAL;
    }

    // Ak je peeked_token uz vytvoreny, tak ho vrati a nastavi has_peeked_token na false
    if (has_peeked_token) {
        *token = peeked_token;
        has_peeked_token = false;
        peeked_token.value.str_val = NULL;
        return ERR_OK;
    }

    // ++INTERPOLATEDS: Ak su vo fronte rozlozene tokeny z interpolovaneho retazca, vrati najblizsi z nich
    if (pending_head < pending_count) {
        return pop_pending_token(token);
    }

    // ++INTERPOLATEDS: Ak sme v interpolovanom retazci mimo ${...}, nacita dalsi textovy usek retazca
    if (interp_top >= 0 && !interp_stack[interp_top].in_expr) {
        int seg_res = scan_interp_segment();
        if (seg_res != ERR_OK) {
            return seg_res;
        }
        return pop_pending_token(token);
    }

    // Ak este ostal TOKEN_BLOCK_END z viacnasobneho vynorenia
    if (dedent_count > 0) {
        token->type = TOKEN_BLOCK_END;
        token->line = current_line;
        token->value.str_val = NULL;
        token->newline_before = false;
        dedent_count--;
        return ERR_OK;
    }

    // Inicializuje pomocny buffer pri prvom volani
    if (!buffer_initialized) {
        if (!str_init(&token_buffer)) {
            return ERR_INTERNAL; // Interna chyba (zlyhanie alokacie)
        }
        buffer_initialized = true;
    }

    // Vycisti buffer
    str_clear(&token_buffer);
    token->value.str_val = NULL;

    // Zmeni priznak pre \n na false
    token->newline_before = false;

    //==================================================
    // Skenerovy stavovy automat DKA
    //==================================================
    // Prazdna kostra case vetiev vygenerovana cez Gemini 3.8 Flash (vid hlavicka suboru), logika dopisana

    ScannerState state = (indent_await && paren_level == 0 && interp_top < 0) ? STATE_INDENT : STATE_START;
    bool in_indent = (state == STATE_INDENT);
    bool block_comment_multiline = false;
    int lexeme;
    int comment_level = 0;      // Pocitadlo pre vnorenie blokovych komentarov
    int spaces = 0;             // Pocitadlo medzier na zaciatku riadku pre indentovanie
    bool has_tab = false;       // Flag pre kontrolu tabulatorov na zaciatku riadku
    bool spaces_locked = false; // Priznak uzamknutych medzier na po blokovych komentaroch

    token->line = current_line;

    while (1) {
        lexeme = fgetc(source_file);

        switch (state) {

            //==================================================
        case STATE_INDENT:
            //==================================================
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
            // Pri konci riadku vynuluje spaces a spaces_locked a has_tab + inkrementuje current_line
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
                    comment_level = 0;
                    block_comment_multiline = false;
                    state = STATE_BLOCK_COMMENT;
                    break;
                }
                ungetc(next, source_file);
            }
            // Koniec suboru EOF (EOF je interny priznak, nie symbol, nevracia sa cez ungetc)
            if (lexeme == EOF) {
                indent_await = false;
                return emit_eof_or_dedent(token);
            }
            // Prisiel prvy realny znak na riadku: TAB + neprazdny riadok je chyba
            if (has_tab) {
                return scanner_fail(ERR_LEX, "indent_tab");
            }

            ungetc(lexeme, source_file);
            in_indent = false;
            indent_await = false;
            token->line = current_line;

            // Pokracovanie riadku vnutri zatvoriek (++FUNEXP, ++PARAMLISTS, ++EXTKW)
            if (paren_level > 0) {
                if (spaces < indent_stack[indent_top] ||
                    (spaces == indent_stack[indent_top] && lexeme != ')')) {
                    char msg[32];
                    snprintf(msg, sizeof(msg), "paren_indent %d<=%d", spaces, indent_stack[indent_top]);
                    return scanner_fail(ERR_SYNTAX, msg);
                }
                state = STATE_START;
                break;
            }

            // 1. Vacsie odsadenie -> novy blok
            if (spaces > indent_stack[indent_top]) {
                if (indent_top + 1 >= MAX_INDENT_LEVELS) {
                    return ERR_INTERNAL;
                }
                indent_stack[++indent_top] = spaces;
                token->type = TOKEN_BLOCK_BEG;
                return ERR_OK;
            }
            // 2. Mensie odsadenie -> koniec jedneho alebo viacerych blokov
            else if (spaces < indent_stack[indent_top]) {
                int closed = 0;
                // Porovnava aktualnu uroven odsadenia s medzerami a pocita kolko blokov sa zatvori
                while (indent_top > 0 && indent_stack[indent_top] > spaces) {
                    indent_top--;
                    closed++;
                }
                // Zachyti chybu neplatneho odsadenia
                if (indent_stack[indent_top] != spaces) {
                    char msg[32];
                    snprintf(msg, sizeof(msg), "bad_dedent %d!=%d", spaces, indent_stack[indent_top]);
                    return scanner_fail(ERR_LEX, msg);
                }
                // Ukonci uroven odsadenia a nastavi dedent_count pre ukoncenie dalsich moznych odsadeni
                dedent_count = closed - 1;
                token->type = TOKEN_BLOCK_END;
                return ERR_OK;
            }
            // 3. Rovnake odsadenie -> pokracujeme do STATE_START po prvy token
            else {
                state = STATE_START;
                break;
            }

            //==================================================
        case STATE_START:
            //==================================================

            //==================================================
            // 1. Preskakovanie medzier a CR a \t
            if (lexeme == ' ' || lexeme == '\r' || lexeme == '\t') {
                continue;
            }

            // 1.1 Koniec riadku LF
            if (lexeme == '\n') {
                current_line++;
                token->line = current_line;
                spaces = 0;
                has_tab = false;
                spaces_locked = false;

                // ++INTERPOLATEDS: Vnutri ${...}: v s"..." je LF chyba, v s"""...""" je biely znak
                if (interp_top >= 0) {
                    if (!interp_stack[interp_top].is_multiline) {
                        return scanner_fail(ERR_LEX, "interp_expr_nl");
                    }
                    continue;
                }
                // ++FUNEXP, ++PARAMLISTS, ++EXTKW: v zatvorkach nastavuje newline_before pre koncovu ciarku
                if (paren_level > 0) {
                    token->newline_before = true;
                    in_indent = true;
                    state = STATE_INDENT;
                    break;
                }
                indent_await = true; // Prepnutie na STATE_INDENT v dalsom volani

                // Ak predosly riadok obsahoval nejake tokeny vrati EOL
                if (need_eol) {
                    need_eol = false;
                    token->type = TOKEN_EOL;
                    return ERR_OK;
                }
                // Prazdny riadok, parser nesmie dostat dva EOL po sebe, preto iba vynuluje
                in_indent = true;
                state = STATE_INDENT;
                break;
            }

            //==================================================
            // 2. Koniec suboru EOF
            if (lexeme == EOF) {
                // ++INTERPOLATEDS: Neukonceny vyraz ${...} pri EOF je lexikalna chyba
                if (interp_top >= 0) {
                    return scanner_fail(ERR_LEX, "interp_expr_eof");
                }
                return emit_eof_or_dedent(token);
            }

            token->line = current_line;

            // Kazdy znak okrem '/' (moze to byt komentar) znamena, ze riadok obsahuje token
            if (lexeme != '/') {
                need_eol = true;
                // ++INTERPOLATEDS: Zaznamena, ze vo vyraze ${...} sa nachadza aspon jeden token
                if (interp_top >= 0 && interp_stack[interp_top].in_expr && lexeme != '}') {
                    interp_stack[interp_top].expr_has_tokens = true;
                }
            }

            //==================================================
            // 2.1. @main
            if (lexeme == '@') {
                state = STATE_AT;
                break;
            }

            //==================================================
            // 3. Jednoznakove operatory a interpunkcia (+ - * ( ) : , ; )
            if (lexeme == '+') {
                token->type = TOKEN_PLUS;
                return ERR_OK;
            }
            if (lexeme == '-') {
                token->type = TOKEN_MINUS;
                return ERR_OK;
            }
            if (lexeme == '*') {
                token->type = TOKEN_MUL;
                return ERR_OK;
            }
            if (lexeme == '(') {
                // Pocitadlo zanorenia zatvorkami (++FUNEXP, ++PARAMLISTS, ++EXTKW)
                paren_level++;
                token->type = TOKEN_LPAREN;
                return ERR_OK;
            }
            if (lexeme == ')') {
                // Pocitadlo vynorenia zatvorkami (++FUNEXP, ++PARAMLISTS, ++EXTKW)
                if (paren_level > 0) {
                    paren_level--;
                }
                token->type = TOKEN_RPAREN;
                return ERR_OK;
            }
            if (lexeme == ':') {
                token->type = TOKEN_COLON;
                return ERR_OK;
            }
            if (lexeme == ',') {
                token->type = TOKEN_COMMA;
                return ERR_OK;
            }
            if (lexeme == ';') {
                token->type = TOKEN_SEMICOLON;
                return ERR_OK;
            }

            //==================================================
            // 4. Prechody do stavov zlozenych operatorov (!=, ==, <=, >=, ! ++BOOLTHEN, <- ++CONTROL, /)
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
                APPEND_CHAR(lexeme);
                state = STATE_IDENTIFIER;
                break;
            }

            //==================================================
            // 6 Ciselne literaly (cele a desatinne)
            if (lexeme >= '1' && lexeme <= '9') {
                APPEND_CHAR(lexeme);
                state = STATE_INT;
                break;
            }

            //==================================================
            // 6.1 Ciselny literal zacina nulou (0)
            if (lexeme == '0') {
                APPEND_CHAR(lexeme);
                state = STATE_INT;
                break;
            }
            //==================================================
            // 6.2 Ciselny literal zacina bodkou (.) - desatinne cislo
            if (lexeme == '.') {
                int next = fgetc(source_file);
                if (isdigit(next)) {
                    APPEND_CHAR(lexeme);
                    APPEND_CHAR(next);
                    state = STATE_DOUBLE_FRAC;
                    break;
                }
                ungetc(next, source_file);
                token->type = TOKEN_DOT; // prolog, ++VALMEM, ++EXTKW
                return ERR_OK;
            }
            //==================================================
            // 7 Retazce a viacriadkove retazce
            if (lexeme == '"') {
                state = STATE_STRING_START;
                break;
            }
            //==================================================
            // 8 ++BOOLTHEN (AND a OR)
            if (lexeme == '&') {
                state = STATE_AND;
                break;
            }
            if (lexeme == '|') {
                state = STATE_OR;
                break;
            }
            //==================================================
            // 9 ++INTERPOLATEDS (uzatvaracia '}' na konci ${vyraz})
            if (lexeme == '}' && interp_top >= 0 && interp_stack[interp_top].in_expr) {
                // Ak bol vyraz ${} prazdny, vlozi ciarku, aby parser vyrazov nahlasil syntakticku chybu 2
                if (!interp_stack[interp_top].expr_has_tokens) {
                    if (enqueue_simple_token(TOKEN_COMMA) != ERR_OK) {
                        return ERR_INTERNAL;
                    }
                }
                // Obnovi uroven zatvoriek a uzavrie volanie toStr((vyraz)) +
                paren_level = interp_stack[interp_top].saved_paren_level;
                if (enqueue_simple_token(TOKEN_RPAREN) != ERR_OK ||
                    enqueue_simple_token(TOKEN_RPAREN) != ERR_OK ||
                    enqueue_simple_token(TOKEN_PLUS) != ERR_OK) {
                    return ERR_INTERNAL;
                }
                // Prepne spat z vyrazu do citania zvysku retazca a nacita dalsi usek
                interp_stack[interp_top].in_expr = false;
                int seg_res = scan_interp_segment();
                if (seg_res != ERR_OK) {
                    return seg_res;
                }
                return pop_pending_token(token);
            }

            //==================================================
            {
                char msg[32];
                if (isprint(lexeme)) {
                    snprintf(msg, sizeof(msg), "bad_char '%c'(0x%02X)", lexeme, (unsigned char)lexeme);
                } else {
                    snprintf(msg, sizeof(msg), "bad_char 0x%02X", (unsigned char)lexeme);
                }
                return scanner_fail(ERR_LEX, msg); // Neocakavany znak, vrati chybu lex
            }

            //==================================================
            // Stavy pre identifikatory a klucove slova
            //==================================================

            //==================================================
        case STATE_IDENTIFIER:
            //==================================================

            // Zapis (pismena, cislice, podtrzitko)
            if (isalnum(lexeme) || lexeme == '_') {
                APPEND_CHAR(lexeme);
                break;
            }
            // Ak je iba samotne "_" -> samostatny token (nie identifikator)
            if (token_buffer.length == 1 && token_buffer.data[0] == '_') {
                ungetc(lexeme, source_file);
                token->type = TOKEN_UNDERSCORE;
                return ERR_OK;
            }
            // ++INTERPOLATEDS: Ak po identifikatore "s" bez medzery nasleduje '"', ide o s"..." alebo
            // s"""..."""
            if (lexeme == '"' && token_buffer.length == 1 && token_buffer.data[0] == 's') {
                // Kontrola kapacity zasobnika pre vnorene interpolovane retazce
                if (interp_top + 1 >= MAX_INTERP_DEPTH) {
                    return ERR_INTERNAL;
                }
                bool is_multi = false;
                int q1 = fgetc(source_file);
                // Zisti, ci za s" nasleduju este dve uvodzovky (viacriadkovy s"""...""")
                if (q1 == '"') {
                    int q2 = fgetc(source_file);
                    if (q2 == '"') {
                        is_multi = true;
                    } else {
                        // Bol to prazdny retazec s"", vrati oba znaky spat do vstupu
                        ungetc(q2, source_file);
                        ungetc(q1, source_file);
                    }
                } else {
                    // Bezne s"...", vrati precitany znak za prvou uvodzovkou spat
                    ungetc(q1, source_file);
                }

                // Otvori novy kontext interpolovaneho retazca na zasobniku
                interp_top++;
                interp_stack[interp_top].is_multiline = is_multi;
                interp_stack[interp_top].in_expr = false;
                interp_stack[interp_top].expr_has_tokens = false;
                interp_stack[interp_top].saved_paren_level = paren_level;

                // Obali cely rozlozeny retazec do '(' ... ')' a nacita prvy usek
                if (enqueue_simple_token(TOKEN_LPAREN) != ERR_OK) {
                    return ERR_INTERNAL;
                }
                int seg_res = scan_interp_segment();
                if (seg_res != ERR_OK) {
                    return seg_res;
                }
                return pop_pending_token(token);
            }
            // Keywords podla funkcie get_keyword_type
            ungetc(lexeme, source_file);
            TokenType keyword_type = get_keyword_type(&token_buffer);
            if (keyword_type != TOKEN_IDENTIFIER) {
                token->type = keyword_type;
                return ERR_OK;
            }

            // Ak nie je klucove slovo, ide o identifikator
            return token_set_str(token, TOKEN_IDENTIFIER);

        //==================================================
        case STATE_AT: {
            //==================================================
            // Kontrola, ci po znaku '@' nasleduje "main"
            char expected_str[] = "main";
            for (int lex = 0; lex < 4; lex++) {
                if (lexeme != expected_str[lex]) {
                    return scanner_fail(ERR_LEX, "at_not_main");
                }
                lexeme = fgetc(source_file);
            }
            // Kontrola 5teho znaku po "@main" (musi byt EOF, whitespace alebo interpunkcia)
            if (isalnum(lexeme) || lexeme == '_') {
                return scanner_fail(ERR_LEX, "at_main_suffix");
            }
            token->type = TOKEN_AT_MAIN;
            ungetc(lexeme, source_file);
            return ERR_OK;
        }
        //==================================================
        // Ciselne literaly (cele a desatinne, exponent a underscores)
        //==================================================

        //==================================================
        case STATE_INT:
            //==================================================
            // Cele cislo nesmie zacinat nulou (01)
            if (token_buffer.length == 1 && token_buffer.data[0] == '0' && isdigit(lexeme)) {
                return scanner_fail(ERR_LEX, "int_leading_zero");
            }
            // Cele cislo (12)
            if (isdigit(lexeme)) {
                APPEND_CHAR(lexeme);
                break;
            }
            // Underscore (nemoze nasledovat po nule 0_)
            if (lexeme == '_') {
                if (token_buffer.length == 1 && token_buffer.data[0] == '0') {
                    return scanner_fail(ERR_LEX, "int_zero_underscore");
                }
                state = STATE_INT_UNDERSCORE;
                break;
            }

            // Desatinne cislo (12.34)
            if (lexeme == '.') {

                int next = fgetc(source_file);
                if (isdigit(next)) {
                    APPEND_CHAR(lexeme);
                    APPEND_CHAR(next);
                    state = STATE_DOUBLE_FRAC;
                    break;
                }
                // ++VALMEM, ++EXTKW: bodka za cislom bez cislic (napr. 1.toString) ostava pre dalsi token
                ungetc(next, source_file);
                ungetc(lexeme, source_file);
                token->type = TOKEN_INT_LIT;
                // Opravena syntax, prevod string to long
                token->value.long_val = strtol(token_buffer.data, NULL, 10);
                return ERR_OK;
            }
            // Exponent (12e3)
            if (lexeme == 'e' || lexeme == 'E') {
                APPEND_CHAR(lexeme);
                state = STATE_DOUBLE_EXP;
                break;
            }

            // Cokolvek ine znamena koniec (maximal munch (zravy DKA): pismeno za cislom sa vrati pre dalsi
            // token)
            ungetc(lexeme, source_file);
            token->type = TOKEN_INT_LIT;
            // Opravena syntax, prevod string to long
            token->value.long_val = strtol(token_buffer.data, NULL, 10);
            return ERR_OK;

        //==================================================
        case STATE_INT_UNDERSCORE:
            //==================================================
            if (isdigit(lexeme)) {
                APPEND_CHAR(lexeme);
                state = STATE_INT;
                break;
            }
            return scanner_fail(ERR_LEX, "int_underscore"); // Underscore musi nasledovat cislica

        //==================================================
        case STATE_DOUBLE_FRAC:
            //==================================================

            // Desatinne cislo (12.34)
            if (isdigit(lexeme)) {
                APPEND_CHAR(lexeme);
                break;
            }
            // _ (underscore) moze oddelovat cislice (12.34_56)
            if (lexeme == '_') {
                state = STATE_DOUBLE_FRAC_UNDERSCORE;
                break;
            }
            // exponent (12.34e5)
            if (lexeme == 'e' || lexeme == 'E') {
                APPEND_CHAR(lexeme);
                state = STATE_DOUBLE_EXP;
                break;
            }
            // d/D unkocuje desatinne cislo ale NEMUSI (12.34d)
            if (lexeme == 'd' || lexeme == 'D') {
                return finish_double_with_suffix(token);
            }
            // Akekolvek ine alpha je neplatne (12.34a)
            if (isalpha(lexeme)) {
                return scanner_fail(ERR_LEX, "double_frac_alpha");
            }
            // Medzera, interpunkcia alebo EOF ukoncuje desatinne cislo (12.34)
            ungetc(lexeme, source_file);
            return token_set_double(token);

        //==================================================
        case STATE_DOUBLE_FRAC_UNDERSCORE:
            //==================================================
            // Musi nasledovat cislica, inak je to lexikalna chyba (12.34_)
            if (isdigit(lexeme)) {
                APPEND_CHAR(lexeme);
                state = STATE_DOUBLE_FRAC;
                break;
            }
            return scanner_fail(ERR_LEX, "double_frac_uscore");

        //==================================================
        case STATE_DOUBLE_EXP:
            //==================================================
            // +/- oznacuju *10^x a *10^-x, musia nasledovat cislice (12.34e+ alebo 12.34e-)
            if (lexeme == '+' || lexeme == '-') {
                APPEND_CHAR(lexeme);
                state = STATE_DOUBLE_EXP_SIGN;
                break;
            }
            // Obycajny cislicovy exponent (12.34e5)
            if (isdigit(lexeme)) {
                APPEND_CHAR(lexeme);
                state = STATE_DOUBLE_EXP_DIGITS;
                break;
            }
            return scanner_fail(ERR_LEX, "double_exp_empty");

        //==================================================
        case STATE_DOUBLE_EXP_SIGN:
            //==================================================
            // +/- musi nasledovat cislica, inak je to lexikalna chyba (12.34e+ alebo 12.34e-)
            if (isdigit(lexeme)) {
                APPEND_CHAR(lexeme);
                state = STATE_DOUBLE_EXP_DIGITS;
                break;
            }
            return scanner_fail(ERR_LEX, "double_exp_sign");

        //==================================================
        case STATE_DOUBLE_EXP_DIGITS:
            //==================================================
            // Cislica za exponentom (12.34e5)
            if (isdigit(lexeme)) {
                APPEND_CHAR(lexeme);
                break;
            }
            // Underscore moze oddelovat cislice (12.34e5_6)
            if (lexeme == '_') {
                state = STATE_DOUBLE_EXP_UNDERSCORE;
                break;
            }
            // Ukoncenie desatinneho cisla (12.34e5d)
            if (lexeme == 'd' || lexeme == 'D') {
                return finish_double_with_suffix(token);
            }
            // Akekolvek ine alpha je neplatne (12.34e5a)
            if (isalpha(lexeme)) {
                return scanner_fail(ERR_LEX, "double_exp_alpha");
            }
            // Medzera, interpunkcia alebo EOF ukoncuje desatinne cislo (12.34e5)
            ungetc(lexeme, source_file);
            return token_set_double(token);

        //==================================================
        case STATE_DOUBLE_EXP_UNDERSCORE:
            //==================================================
            // Underscore moze oddelovat cislice (12.34e5_6), musi nasledovat cislica
            if (isdigit(lexeme)) {
                APPEND_CHAR(lexeme);
                state = STATE_DOUBLE_EXP_DIGITS;
                break;
            }
            return scanner_fail(ERR_LEX, "double_exp_uscore");

        //==================================================
        // Stringy a viacriadkove retazce
        //==================================================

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
                return scanner_fail(ERR_LEX, "str_unclosed_start");
            }
            // prvy bezny znak retazca
            APPEND_CHAR(lexeme);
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
            return token_set_str(token, TOKEN_STRING_LIT);

        //==================================================
        case STATE_STRING_BODY:
            //==================================================
            if (lexeme == '"') {
                // Ukoncenie bezneho retazca
                return token_set_str(token, TOKEN_STRING_LIT);
            }
            if (lexeme == '\\') {
                state = STATE_STRING_ESCAPE;
                break;
            }
            if (lexeme == '\n' || lexeme == EOF) {
                return scanner_fail(ERR_LEX, "str_unclosed_body");
            }
            APPEND_CHAR(lexeme);
            break;

        //==================================================
        case STATE_STRING_ESCAPE:
            //==================================================
            // IFJ26 povoluje: \\, \", \n, \r, \t
            if (lexeme == '\\') {
                APPEND_CHAR('\\');
            } else if (lexeme == '"') {
                APPEND_CHAR('"');
            } else if (lexeme == 'n') {
                APPEND_CHAR('\n');
            } else if (lexeme == 'r') {
                APPEND_CHAR('\r');
            } else if (lexeme == 't') {
                APPEND_CHAR('\t');
            } else {
                char msg[32];
                if (isprint(lexeme)) {
                    snprintf(msg, sizeof(msg), "str_bad_esc '\\%c'", lexeme);
                } else {
                    snprintf(msg, sizeof(msg), "str_bad_esc 0x%02X", (unsigned char)lexeme);
                }
                return scanner_fail(ERR_LEX, msg);
            }
            state = STATE_STRING_BODY;
            break;

        //==================================================
        case STATE_MULTILINE_STRING:
            //==================================================
            if (lexeme == EOF) {
                return scanner_fail(ERR_LEX, "mlstr_unclosed");
            }

            if (lexeme == '\n') {
                current_line++;
                APPEND_CHAR('\n');
                break;
            }
            if (lexeme == '"') {
                state = STATE_MULTILINE_QUOTE_1; // Prva koncova uvodzovka
                break;
            }
            APPEND_CHAR(lexeme);
            break;

        //==================================================
        case STATE_MULTILINE_QUOTE_1:
            //==================================================
            if (lexeme == '"') {
                state = STATE_MULTILINE_QUOTE_2; // Druha koncova uvodzovka
                break;
            }
            // uvodzovka v texte prida a pokracuje
            APPEND_CHAR('"');
            ungetc(lexeme, source_file);
            state = STATE_MULTILINE_STRING;
            break;

        //==================================================
        case STATE_MULTILINE_QUOTE_2:
            //==================================================
            if (lexeme == '"') { // Tretia koncova uvodzovka
                return token_set_str(token, TOKEN_STRING_LIT);
            }
            // dve uvodzovky vnutri textu
            APPEND_CHAR('"');
            APPEND_CHAR('"');
            ungetc(lexeme, source_file);
            state = STATE_MULTILINE_STRING;
            break;

        //==================================================
        // Stavy pre zlozene operatory (!=, ==, <=, >=)
        //==================================================

        //==================================================
        case STATE_ASSIGN:
            //==================================================
            if (lexeme == '=') {
                token->type = TOKEN_EQ;
                return ERR_OK;
            }
            ungetc(lexeme, source_file);
            token->type = TOKEN_ASSIGN;
            return ERR_OK;

        //==================================================
        case STATE_EXCLAMATION:
            //==================================================
            if (lexeme == '=') {
                token->type = TOKEN_NEQ;
                return ERR_OK;
            }
            // ++BOOLTHEN: '!' bez '=' uz nie je lexikalna chyba, ale unarny operator NOT
            ungetc(lexeme, source_file);
            token->type = TOKEN_NOT;
            return ERR_OK;

        //==================================================
        case STATE_LESS_THAN:
            //==================================================
            if (lexeme == '=') {
                token->type = TOKEN_LTE;
                return ERR_OK;
            }
            if (lexeme == '-') {
                token->type = TOKEN_LARROW; // ++CONTROL: operator '<-' pre cyklus for
                return ERR_OK;
            }
            ungetc(lexeme, source_file);
            token->type = TOKEN_LT;
            return ERR_OK;

        //==================================================
        case STATE_GREATER_THAN:
            //==================================================
            if (lexeme == '=') {
                token->type = TOKEN_GTE;
                return ERR_OK;
            }
            ungetc(lexeme, source_file);
            token->type = TOKEN_GT;
            return ERR_OK;

        //==================================================
        // Komentare riadkove a blokove
        //==================================================

        //==================================================
        case STATE_SLASH:
            //==================================================
            if (lexeme == '/') {
                state = STATE_LINE_COMMENT;
                break;
            }
            if (lexeme == '*') {
                comment_level = 0;
                block_comment_multiline = false;
                state = STATE_BLOCK_COMMENT;
                break;
            }
            // Nejedna sa o komentar, vratime '/' ako token
            ungetc(lexeme, source_file);
            need_eol = true; // nasleduju tokeny pretoze samotne '/' je token
            if (interp_top >= 0 && interp_stack[interp_top].in_expr) {
                interp_stack[interp_top].expr_has_tokens = true; // ++INTERPOLATEDS
            }
            token->type = TOKEN_DIV;
            return ERR_OK;

        //==================================================
        case STATE_LINE_COMMENT:
            //==================================================
            // Preskocime vsetky znaky az po koniec riadku alebo EOF
            if (lexeme == EOF) {
                if (in_indent) {
                    indent_await = false;
                }
                return emit_eof_or_dedent(token);
            }
            if (lexeme == '\n') {
                ungetc(lexeme, source_file);
                state = in_indent ? STATE_INDENT : STATE_START;
            }
            break;

        //==================================================
        case STATE_BLOCK_COMMENT:
            //==================================================
            // Ukoncenie bez vynorenia alebo dalsi riadok
            if (lexeme == EOF) {
                return scanner_fail(ERR_LEX, "blk_comment_eof");
            }
            if (lexeme == '\n') {
                current_line++;
                block_comment_multiline = true;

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
                    // Viacriadkovy blokovy komentar sa sprava ako koniec riadku (za */ nesmu byt tokeny)
                    state = block_comment_multiline ? STATE_BLOCK_COMMENT_AFTER_NL
                                                    : (in_indent ? STATE_INDENT : STATE_START);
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
                    return scanner_fail(ERR_LEX, "blk_comment_end_eof");
                }
                if (lexeme == '\n') {
                    current_line++;
                    block_comment_multiline = true;
                }
                state = STATE_BLOCK_COMMENT;
            }
            break;

        //==================================================
        case STATE_BLOCK_COMMENT_AFTER_NL:
            //==================================================

            // Ak lexema je whitespace, CR alebo tab, tak sa preskoci a caka sa na dalsi znak
            if (lexeme == ' ' || lexeme == '\t' || lexeme == '\r') {
                break;
            }

            // Ak lexema je LF, vrati lexemu a meni stav na zaciatocne
            if (lexeme == '\n') {
                ungetc(lexeme, source_file);
                state = in_indent ? STATE_INDENT : STATE_START;
                break;
            }

            // Ak EOF a indent je true tak sa ukonci indent a vrati EOF alebo dedent token
            if (lexeme == EOF) {
                if (in_indent) {
                    indent_await = false;
                }
                return emit_eof_or_dedent(token);
            }

            // Ak / tak kontrola ci je riadkovy alebo blokovy koment
            if (lexeme == '/') {
                int next_lexeme = fgetc(source_file);
                if (next_lexeme == '/') {
                    state = STATE_LINE_COMMENT;
                    break;
                }
                if (next_lexeme == '*') {
                    comment_level = 0;
                    state = STATE_BLOCK_COMMENT;
                    break;
                }
                ungetc(next_lexeme, source_file);
            }
            // Za viacriadkovym blokovym komentarom nesmu byt na tom istom riadku ziadne dalsie tokeny
            return scanner_fail(ERR_LEX, "token_after_blk_cmt");

        //==================================================
        // ++BOOLTHEN
        //==================================================
        // Stav pre operator AND (&&)
        case STATE_AND:
            if (lexeme == '&') {
                token->type = TOKEN_AND; // && (++BOOLTHEN)
                return ERR_OK;
            }
            return scanner_fail(ERR_LEX, "lone_ampersand");
        // Stav pre operator OR (||)
        case STATE_OR:
            if (lexeme == '|') {
                token->type = TOKEN_OR; // || (++BOOLTHEN)
                return ERR_OK;
            }
            return scanner_fail(ERR_LEX, "lone_pipe");
        default:
            return scanner_fail(ERR_LEX, "invalid_state"); // Neznamy stav
        }
    }
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Funkcia na nahliadnutie do dalsieho tokenu Lookahead, bez jeho odstranenia zo vstupu
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
int scanner_peek_token(Token *token) {
    if (source_file == NULL || token == NULL) {
        return ERR_INTERNAL;
    }

    // Ak je peeked_token prazdny vytvori ho
    if (!has_peeked_token) {
        int result = scanner_get_next_token(&peeked_token);
        if (result != ERR_OK) {
            return result;
        }
        has_peeked_token = true;
    }

    // Kopirovanie do 'token'
    *token = peeked_token;

    if ((peeked_token.type == TOKEN_IDENTIFIER || peeked_token.type == TOKEN_STRING_LIT) &&
        peeked_token.value.str_val != NULL) {
        token->value.str_val = malloc(strlen(peeked_token.value.str_val) + 1);
        if (token->value.str_val == NULL) {
            return ERR_INTERNAL;
        }
        strcpy(token->value.str_val, peeked_token.value.str_val);
    }
    return ERR_OK;
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
