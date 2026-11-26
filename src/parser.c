/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: parser.c
 * Autor: Bambura Filip xbambuf00
 * Popis: Syntakticka analyza metodou rekurzivneho zostupu podla LL gramatiky, vytvara AST programu
 */

/**
 * AI pomoc: Preklad komentarov v subore
 * Nastroj/Model: Claude Sonnet 5
 * Prompt: "Preloz vsetky komentare v ast a parser do slovenciny"
 */

/**
 * AI pomoc: Doplnanie a oprava komentarov v subore
 * Nastroj/Model: Github Copilot Inline Suggestions
 * Prompt: *bez promptu
 */

/**
 * AI pomoc: Doplnanie kodu v subore
 * Nastroj/Model: Github Copilot Inline Suggestions
 * Prompt: *bez promptu
 */

#include "parser.h"
#include "error.h"
#include "expr_parser.h"
#include "scanner.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/// Velkost bufferu pre spravu o syntaktickej chybe
#define MESSAGE_MAX 256

static TokenType last_consumed = TOKEN_EOF; // Posledny token, ktory parser spracoval

/**
 * @brief Stav parsera predavany kazdej parsovacej funkcii
 */
typedef struct {
    Token current; // Token, na ktory sa parser pozera (lookahead jedneho tokenu)
} Parser;

// ---------- Deklaracie static funkcii ----------

// AI pomoc: Doplnenie deklaracii (hlaviciek) vsetkych static funkcii na zaciatok suboru.
// Nastroj/Model: Claude Sonnet 5.5 - Claude Code
// Prompt: "dopln na zaciatok parser.c hlavicky vsetkych static funkcii, verejne uz su v .h, tie neries"
//

// AI pomoc: Rozdelenie deklaracii static funkcii na tematicke sekcie (len deklaracie, nie tela funkcii).
// Nastroj/Model: Claude Sonnet 5.5 - Claude Code
// Prompt: "rozdel na sekcie, syntakticke chyby, praca s tokenmi, Predikaty: cim zacina konstrukcia, Program a
// najvyssia uroven, Definicia funkcie, Bloky a riadky prikazov, Jednoduche prikazy, Riadiace prikazy,
// Napojenie na expr_parser. Ale len hlavicky, tie tela"
//

// AI pomoc: Preusporiadanie tiel funkcii podla prehladu a doplnenie nadpisov sekcii, 
//zmazanie starych oddelovacov.
// Nastroj/Model: Claude Sonnet 5.5 - Claude Code
// Prompt: "preusporiadaj tela funkcii v parser.c podla poradia v prehlade hore, pred kazdu skupinu daj nadpis
// sekcie ako v prehlade. tela nemen, komentare presun s funkciou. parser_parse daj do program a najvyssia
// uroven, parse_if_expr do napojenie na expr_parser. stare forward deklaracie a oddelovace v strede zmaz"
//

// AI pomoc: Zmena nadpisov sekcii pri telach funkcii na trojriadkovy banner so znakmi =.
// Nastroj/Model: Claude Sonnet 5.5 - Claude Code
// Prompt: "Tie komentare v sekciach daj takto // ================ // SEKCIA // ================ ale len na tela,
// sekcie na zaciatku nechaj tak ako su"
//

//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//

// =============================================================================
// PREHLAD STATICKYCH FUNKCII
// Poradie zodpoveda poradiu definicii nizsie
// =============================================================================

// ---------- Syntakticke chyby ----------

static const char *token_name(TokenType type);
static void syntax_error(const Parser *p, const char *what);

// ---------- Praca s tokenmi ----------

static void advance(Parser *p);
static bool check(const Parser *p, TokenType type);
static bool accept(Parser *p, TokenType type);
static void expect(Parser *p, TokenType type);
static bool check_word(const Parser *p, const char *word);

// ---------- Predikaty: cim zacina konstrukcia ----------

static bool starts_expression(TokenType type);
static bool starts_line_expression(TokenType type);
static bool starts_simple_stmt(TokenType type);
static bool next_is_assign(void);

// ---------- Program a najvyssia uroven ----------

static void parse_prolog(Parser *p);
static void parse_top_list(Parser *p, AstProgram *program);
static AstExtension *parse_extension(Parser *p);

// ---------- Definicia funkcie ----------

static AstType parse_type(Parser *p);
static AstParam *parse_param(Parser *p);
static AstParam *parse_params(Parser *p);
static void parse_param_lists(Parser *p, AstFunc *func);
static AstType parse_ret_type(Parser *p);
static AstFunc *parse_def(Parser *p);
static AstStmt *parse_func_body(Parser *p);

// ---------- Bloky a riadky prikazov ----------

static AstStmt *parse_block(Parser *p);
static AstStmt *parse_stmt_line(Parser *p);
static AstStmt *parse_line_rest(Parser *p);
static AstStmt *parse_inline_stmt(Parser *p);
static AstStmt *last_stmt(AstStmt *stmt);

// ---------- Jednoduche prikazy ----------

static AstStmt *parse_simple_stmt(Parser *p);
static AstStmt *parse_var_def(Parser *p);
static AstType parse_opt_type(Parser *p);
static AstStmt *parse_return(Parser *p);
static AstStmt *parse_assign_or_expr(Parser *p);

// ---------- Riadiace prikazy ----------

static AstStmt *parse_while(Parser *p);
static AstStmt *parse_for(Parser *p);
static AstStmt *parse_if(Parser *p);
static AstStmt *parse_else(Parser *p, AstStmt *if_stmt);
static AstExpr *parse_guards(Parser *p, bool own_line);
static void parse_generator(Parser *p, AstStmt *stmt);

// ---------- Napojenie na expr_parser ----------

static AstExpr *parse_expr(Parser *p);
static AstExpr *parse_if_value(Parser *p);
static AstStmt *parse_val_body(Parser *p);

//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//

// =============================================================================
// SYNTAKTICKE CHYBY
// =============================================================================

// AI pomoc: Pomocna funkcia pre prevod typu tokenu na textovy retazec v chybovych spravach.
// Nastroj/Model: Gemini 3.8 Flash - Antigravity
// Prompt: "Pozri si v dokumentacii gramatika.md terminaly a tokeny v scanner.h. Potrebujem aby si pridal
// staticku funkciu ktora pre pre konkretny token vrati jeho verziu ako string - potom do budeme chcem pouzit
// v chybovych spravach ked nastane syntax chyba. Pouzi vsetky tekeny zo scannera a pri neznamemom vrat
// unknown token"
//
/**
 * @brief Vrati citatelny nazov typu tokenu pre chybove spravy
 * @param type Typ tokenu na opis
 * @return Konstantny retazec s nazvom tokenu
 */
static const char *token_name(TokenType type) {
    switch (type) {
    case TOKEN_EOF:
        return "end of file";
    case TOKEN_EOL:
        return "end of line";
    case TOKEN_BLOCK_BEG:
        return "start of block";
    case TOKEN_BLOCK_END:
        return "end of block";
    case TOKEN_IDENTIFIER:
        return "identifier";
    case TOKEN_INT_LIT:
        return "integer literal";
    case TOKEN_DOUBLE_LIT:
        return "double literal";
    case TOKEN_STRING_LIT:
        return "string literal";
    case TOKEN_KW_DEF:
        return "'def'";
    case TOKEN_KW_DO:
        return "'do'";
    case TOKEN_KW_DOUBLE:
        return "'Double'";
    case TOKEN_KW_ELSE:
        return "'else'";
    case TOKEN_KW_IF:
        return "'if'";
    case TOKEN_KW_IMPORT:
        return "'import'";
    case TOKEN_KW_INT:
        return "'Int'";
    case TOKEN_KW_RETURN:
        return "'return'";
    case TOKEN_KW_STRING:
        return "'String'";
    case TOKEN_KW_THEN:
        return "'then'";
    case TOKEN_KW_UNIT:
        return "'Unit'";
    case TOKEN_KW_VAL:
        return "'val'";
    case TOKEN_KW_VAR:
        return "'var'";
    case TOKEN_KW_WHILE:
        return "'while'";
    case TOKEN_KW_BOOL:
        return "'Boolean'";
    case TOKEN_KW_CASE:
        return "'case'";
    case TOKEN_KW_CLASS:
        return "'class'";
    case TOKEN_KW_EXTENS:
        return "'extension'";
    case TOKEN_KW_FOR:
        return "'for'";
    case TOKEN_KW_LIST:
        return "'List'";
    case TOKEN_KW_MATCH:
        return "'match'";
    case TOKEN_KW_TYPE:
        return "'type'";
    case TOKEN_PLUS:
        return "'+'";
    case TOKEN_MINUS:
        return "'-'";
    case TOKEN_MUL:
        return "'*'";
    case TOKEN_DIV:
        return "'/'";
    case TOKEN_ASSIGN:
        return "'='";
    case TOKEN_EQ:
        return "'=='";
    case TOKEN_NEQ:
        return "'!='";
    case TOKEN_LT:
        return "'<'";
    case TOKEN_LTE:
        return "'<='";
    case TOKEN_GT:
        return "'>'";
    case TOKEN_GTE:
        return "'>='";
    case TOKEN_LPAREN:
        return "'('";
    case TOKEN_RPAREN:
        return "')'";
    case TOKEN_COLON:
        return "':'";
    case TOKEN_COMMA:
        return "','";
    case TOKEN_SEMICOLON:
        return "';'";
    case TOKEN_DOT:
        return "'.'";
    case TOKEN_AT_MAIN:
        return "'@main'";
    case TOKEN_UNDERSCORE:
        return "'_'";
    case TOKEN_KW_TRUE:
        return "'true'";
    case TOKEN_KW_FALSE:
        return "'false'";
    case TOKEN_NOT:
        return "'!'";
    case TOKEN_AND:
        return "'&&'";
    case TOKEN_OR:
        return "'||'";
    case TOKEN_LARROW:
        return "'<-'";
    }

    return "unknown token";
}

/**
 * @brief Ohlasi syntakticku chybu pri aktualnom tokene a ukonci prekladac
 * @param p Stav parsera
 * @param what Popis toho, co gramatika na tomto mieste ocakava
 */
static void syntax_error(const Parser *p, const char *what) {
    char message[MESSAGE_MAX];
    snprintf(message, sizeof(message), "line %d: expected %s, found %s", p->current.line, what,
             token_name(p->current.type));
    error_exit(ERR_SYNTAX, message);
}

//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//

// =============================================================================
// PRACA S TOKENMI
// =============================================================================

/**
 * @brief Uvolni aktualny token a nacita dalsi zo scannera
 * @param p Stav parsera
 */
static void advance(Parser *p) {
    last_consumed = p->current.type; // ulozime token, ktory sme naposledy spotrebovali
    token_free(&p->current);
    int result = scanner_get_next_token(&p->current);
    if (result != ERR_OK) {
        error_exit(result, "Reading of the next token failed");
    }
}

// AI pomoc: Pomocne funkcie pre kontrolu a posun tokenov v rekurzivnom zostupe.
// Nastroj/Model: Gemini 3.8 Flash - Antigravity
// Prompt: "Dobre, Do parser.c som dopisal syntax_error na hlasenie chyb a advance.
// Teraz potrebujem doplnit tri pomocne funkcie pre rekurzivny zostup: 1.
// check(p, type) - len zisti ci aktualny token sedi s typom a vrati bool. 2. accept(p, type) - ak sedi typ,
// zavola advance a vrati true, inak false. 3. expect(p, type) - ak accept neprejde, zavola syntax_error s
// nazvom ocakavaneho tokenu cez token_name. Vsetko static."
//
/**
 * @brief Skontroluje typ aktualneho tokenu bez jeho spotrebovania
 * @param p Stav parsera
 * @param type Ocakavany typ tokenu
 * @return True, ak ma aktualny token dany typ
 */
static bool check(const Parser *p, TokenType type) { return p->current.type == type; }

/**
 * @brief Spotrebuje aktualny token, ak ma dany typ
 * @param p Stav parsera
 * @param type Ocakavany typ tokenu
 * @return True, ak token sedel a bol spotrebovany
 */
static bool accept(Parser *p, TokenType type) {
    if (!check(p, type)) {
        return false;
    }
    advance(p);
    return true;
}

/**
 * @brief Spotrebuje aktualny token, ktory musi mat dany typ
 * @param p Stav parsera
 * @param type Pozadovany typ tokenu, nezhoda je syntakticka chyba
 */
static void expect(Parser *p, TokenType type) {
    if (!accept(p, type)) {
        syntax_error(p, token_name(type));
    }
}

// AI pomoc: Pomocna funkcia na kontrolu identifikatora s danym textom (to, until, by).
// Nastroj/Model: Claude Code
// Prompt: "klucove slova to, until a by nie su v scanneri samostatne tokeny, su to obycajne
// identifikatory. Napis staticku funkciu check_word(p, word), ktora zisti ci je aktualny token
// identifikator s presne takym textom"
//
/**
 * @brief Zisti, ci je aktualny token identifikator s danym textom (to, until, by su obycajne identifikatory)
 * @param p Stav parsera
 * @param word Ocakavany text identifikatora
 * @return True, ak aktualny token je identifikator s tymto textom
 */
static bool check_word(const Parser *p, const char *word) {
    return check(p, TOKEN_IDENTIFIER) && p->current.value.str_val != NULL &&
           strcmp(p->current.value.str_val, word) == 0;
}

//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//

// =============================================================================
// PREDIKATY: CIM ZACINA KONSTRUKCIA
// =============================================================================

// AI pomoc: Pomocna funkcia na detekciu zaciatku vyrazu podla mnoziny First(expr).
// Nastroj/Model: Gemini 3.8 Flash - Antigravity
// Prompt: "Pozri sa do doc/ll_gramatika.md kde je First(expr). Dopln do parser.c funkciu
// starts_expression(TokenType type), ktora vrati true ak dany token moze zacnat vyraz - cize identifikator,
// int/double/string literaly, lava zatvorka a unarne plus a minus. Ostatne false."
//
/**
 * @brief Rozhodne, ci token moze zacat vyraz, mnozina FIRST(<expr>)
 * @param type Typ tokenu na otestovanie
 * @return True, ak token moze byt prvym tokenom vyrazu
 */
static bool starts_expression(TokenType type) {
    switch (type) {
    case TOKEN_IDENTIFIER:
    case TOKEN_INT_LIT:
    case TOKEN_DOUBLE_LIT:
    case TOKEN_STRING_LIT:
    case TOKEN_LPAREN:
    case TOKEN_MINUS:
    case TOKEN_PLUS:
    case TOKEN_KW_TRUE:
    case TOKEN_KW_FALSE:
    case TOKEN_NOT:
    case TOKEN_KW_IF: // if ako vyraz (if <expr> then <expr> else <expr>), vyraz moze zacit s if
        return true;
    default:
        return false;
    }
}

/**
 * @brief Rozhodne, ci token moze zacat vyraz na zaciatku riadku
 * @param type Typ tokenu na otestovanie
 * @return True, ak token moze zacat vyrazovy prikaz (unarne + a - su zakazane)
 */
static bool starts_line_expression(TokenType type) {
    // if ako vyraz na zaciatku riadku nie je povoleny
    return starts_expression(type) && type != TOKEN_MINUS && type != TOKEN_PLUS && type != TOKEN_KW_IF;
}

/**
 * @brief Rozhodne, ci token moze zacat jednoduchy prikaz na zaciatku riadku
 * @param type Typ tokenu na otestovanie
 * @return True pre val, var, return a pre zaciatok vyrazoveho prikazu
 */
static bool starts_simple_stmt(TokenType type) {
    return type == TOKEN_KW_VAL || type == TOKEN_KW_VAR || type == TOKEN_KW_RETURN ||
           starts_line_expression(type);
}

/**
 * @brief Zisti, ci token za aktualnym je znak priradenia
 * @return True, ak je dalsi token '=', scanner si ho ponecha pre dalsi advance
 */
static bool next_is_assign(void) {
    Token next;
    int result = scanner_peek_token(&next);
    if (result != ERR_OK) {
        error_exit(result, "Reading of the next token failed");
    }
    bool is_assign = next.type == TOKEN_ASSIGN;
    token_free(&next);
    return is_assign;
}

//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//

// =============================================================================
// PROGRAM A NAJVYSSIA UROVEN
// =============================================================================

// AI pomoc: Parsovanie prologu programu podla pravidla 2 LL gramatiky.
// Nastroj/Model: Gemini 3.8 Flash - Antigravity
// Prompt: "Pozri si pravidlo 2 v doc/ll_gramatika.md pre prolog programu. Napis funkciu parse_prolog, ktora
// podla neho overi povinnu postupnost import ifj26.* a koniec riadku pomocou nasich funkcii expect a check.
// nazov identifikatora musi byt 'ifj26', inak syntax error."
//
/**
 * @brief Spracuje povinny prolog programu (pravidlo 2: <prolog> -> import id . * eol)
 * @param p Stav parsera
 */
static void parse_prolog(Parser *p) {
    expect(p, TOKEN_KW_IMPORT);
    if (!check(p, TOKEN_IDENTIFIER) || p->current.value.str_val == NULL ||
        strcmp(p->current.value.str_val, "ifj26") != 0) {
        syntax_error(p, "'ifj26'");
    }
    advance(p);
    expect(p, TOKEN_DOT);
    expect(p, TOKEN_MUL);
    expect(p, TOKEN_EOL);
}

/**
 * @brief Spracuje vsetky definicie na najvyssej urovni az do EOF (pravidla 3, 4: <top_list> -> <def>
 * <top_list> | <extension> <top_list> | eps)
 * @param p Stav parsera
 * @param program Cielovy uzol programu AST
 */
static void parse_top_list(Parser *p, AstProgram *program) {
    AstFunc *tail = NULL;
    AstExtension *ext_tail = NULL;
    while (!check(p, TOKEN_EOF)) {
        if (check(p, TOKEN_KW_EXTENS)) {
            AstExtension *ext = parse_extension(p);
            if (ext_tail == NULL) {
                program->extensions = ext;
            } else {
                ext_tail->next = ext;
            }
            ext_tail = ext;
            continue;
        }
        AstFunc *func = parse_def(p);
        if (tail == NULL) {
            program->functions = func;
        } else {
            tail->next = func;
        }
        tail = func;
    }
}

// AI pomoc: Parsovanie bloku rozsirujucich metod extension (EXTKW) a jeho napojenie do parse_top_list.
// Nastroj/Model: Claude Code (Claude Opus 5.5)
// Prompt: "dopln do parser.c funkciu parse_extension, ktora spracuje blok extension (prijemca v zatvorkach,
// odsadeny blok metod cez parse_def) a uloz ho do program->extensions, zavolaj ju z parse_top_list"
//
/**
 * @brief Spracuje blok rozsirujucich metod (EXTKW: <extension> -> extension ( <param> ) eol indent <def>
 * <defs> dedent)
 * @param p Stav parsera, aktualny token je extension
 * @return Novo alokovany uzol AstExtension s prijemcom a zoznamom metod
 */
static AstExtension *parse_extension(Parser *p) {
    AstExtension *ext = ast_extension_new(p->current.line);
    advance(p); // extension

    expect(p, TOKEN_LPAREN);
    ext->receiver = parse_param(p); // prijemca je presne jeden parameter s explicitnym typom
    expect(p, TOKEN_RPAREN);
    expect(p, TOKEN_EOL);
    expect(p, TOKEN_BLOCK_BEG);

    AstFunc *tail = NULL;
    while (!check(p, TOKEN_BLOCK_END) && !check(p, TOKEN_EOF)) {
        if (!check(p, TOKEN_KW_DEF)) {
            syntax_error(p, "'def'"); // v bloku extension su len metody, @main tu nie je povolene
        }
        AstFunc *method = parse_def(p);
        if (tail == NULL) {
            ext->methods = method;
        } else {
            tail->next = method;
        }
        tail = method;
    }
    if (ext->methods == NULL) {
        syntax_error(p, "'def'"); // blok extension musi obsahovat aspon jednu metodu
    }
    expect(p, TOKEN_BLOCK_END);
    return ext;
}

// Pravidlo 1: <program> -> <prolog> <top_list>
AstProgram *parser_parse(void) {
    Parser p = {0};
    advance(&p);

    AstProgram *program = ast_program_new();
    parse_prolog(&p);
    parse_top_list(&p, program);
    expect(&p, TOKEN_EOF);

    return program;
}

//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//

// =============================================================================
// DEFINICIA FUNKCIE
// =============================================================================

// AI pomoc: Pomocna funkcia pre prevod tokenu datoveho typu na hodnotu AstType.
// Nastroj/Model: Claude Code
// Prompt: "pozri do ast.h na enum AstType a do scanner.h na tokeny typov. dopis mi do parser.c
// staticku funkciu parse_type(Parser *p), ktora cez switch skontroluje ci je aktualny token Int,
// Double, String alebo Unit, zavola advance(p) a vrati prislusny AST_TYPE_*. ak tam pride iny token
// tak zavolaj syntax_error s 'type'"
//
/**
 * @brief Spracuje klucove slovo datoveho typu (pravidla 14-17: <type> -> Int | Double | String | Unit)
 * @param p Stav parsera
 * @return Nacitana hodnota AstType
 */
static AstType parse_type(Parser *p) {
    switch (p->current.type) {
    case TOKEN_KW_INT:
        advance(p);
        return AST_TYPE_INT;
    case TOKEN_KW_DOUBLE:
        advance(p);
        return AST_TYPE_DOUBLE;
    case TOKEN_KW_STRING:
        advance(p);
        return AST_TYPE_STRING;
    case TOKEN_KW_UNIT:
        advance(p);
        return AST_TYPE_UNIT;
    case TOKEN_KW_BOOL:
        advance(p);
        return AST_TYPE_BOOL;
    default:
        syntax_error(p, "type");
        return AST_TYPE_NONE;
    }
}

/**
 * @brief Spracuje jeden formalny parameter (pravidlo 13: <param> -> id : <type>)
 * @param p Stav parsera
 * @return Novo alokovany uzol AstParam
 */
static AstParam *parse_param(Parser *p) {
    if (!check(p, TOKEN_IDENTIFIER) || p->current.value.str_val == NULL) {
        syntax_error(p, "parameter name");
    }
    AstParam *param = ast_param_new(p->current.value.str_val, AST_TYPE_NONE);
    advance(p);
    expect(p, TOKEN_COLON);
    param->type = parse_type(p);
    return param;
}

/**
 * @brief Spracuje zoznam parametrov (pravidla 9-12: <params> -> <param> <params_next> | eps)
 * @param p Stav parsera
 * @return Zaciatok zretazeneho zoznamu parametrov, alebo NULL ak je prazdny
 */
static AstParam *parse_params(Parser *p) {
    if (!check(p, TOKEN_IDENTIFIER)) {
        return NULL; // Pravidlo 10: <params> -> eps
    }
    AstParam *head = parse_param(p);
    AstParam *tail = head;

    // Pravidla 11, 12: <params_next> -> , <param> <params_next> | eps
    while (accept(p, TOKEN_COMMA)) {
        if (check(p, TOKEN_RPAREN)) {
            // koncova ciarka je povolena len vtedy, ked je medzi ',' a ')' koniec riadku (sekcia 1.2)
            if (!p->current.newline_before) {
                syntax_error(p, "parameter after ','");
            }
            break;
        }
        tail->next = parse_param(p);
        tail = tail->next;
    }
    return head;
}

/**
 * @brief Spracuje zoznamy parametrov funkcie (PARAMLISTS: <param_lists> -> ( <params> ) <param_lists> | eps)
 * @param p Stav parsera
 * @param func Funkcia, do ktorej sa zapisu parametre a pocet zoznamov
 */
static void parse_param_lists(Parser *p, AstFunc *func) {
    AstParam *tail = NULL;
    func->param_list_count = 0; // bez zatvoriek, kym nepride prvy zoznam

    while (accept(p, TOKEN_LPAREN)) {
        AstParam *list = parse_params(p);
        expect(p, TOKEN_RPAREN);

        if (list != NULL) {
            if (tail == NULL) {
                func->params = list;
            } else {
                tail->next = list; // zoznam sa pripoji na koniec plocheho zoznamu
            }
            for (AstParam *param = list; param != NULL; param = param->next) {
                param->list_index = func->param_list_count;
                tail = param; // po cykle ukazuje na posledny parameter
            }
        }
        func->param_list_count++; // pocita sa aj prazdny zoznam
    }
}

/**
 * @brief Spracuje volitelnu anotaciu navratoveho typu (pravidla 18, 19: <ret_type> -> : <type> | eps)
 * @param p Stav parsera
 * @return Nacitany navratovy typ, alebo AST_TYPE_NONE ak je vynechany
 */
static AstType parse_ret_type(Parser *p) {
    if (accept(p, TOKEN_COLON)) {
        return parse_type(p);
    }
    return AST_TYPE_NONE;
}

/**
 * @brief Spracuje definiciu funkcie (pravidla 5, 6: <def> -> [@main <opt_eol>] def id <param_lists>
 * <ret_type> = <func_body>)
 * @param p Stav parsera
 * @return Novo alokovany uzol AstFunc
 */
static AstFunc *parse_def(Parser *p) {
    bool is_main = false;
    if (accept(p, TOKEN_AT_MAIN)) {
        is_main = true;
        accept(p, TOKEN_EOL); // Pravidla 7, 8: <opt_eol> -> eol | eps
        expect(p, TOKEN_KW_DEF);
    } else if (!accept(p, TOKEN_KW_DEF)) {
        syntax_error(p, "'def' or '@main'");
    }

    if (!check(p, TOKEN_IDENTIFIER) || p->current.value.str_val == NULL) {
        syntax_error(p, "function name");
    }
    AstFunc *func = ast_func_new(p->current.value.str_val, p->current.line);
    func->is_main = is_main;
    advance(p);

    parse_param_lists(p, func);
    func->ret_type = parse_ret_type(p);
    expect(p, TOKEN_ASSIGN);
    func->body = parse_func_body(p);

    return func;
}

/**
 * @brief Spracuje telo funkcie (pravidla 20, 21: <func_body> -> eol <block> | <expr> eol)
 * @param p Stav parsera
 * @return Prvy prikaz tela funkcie (nikdy NULL)
 */
static AstStmt *parse_func_body(Parser *p) {
    if (accept(p, TOKEN_EOL)) {
        return parse_block(p); // Pravidlo 20: <func_body> -> eol <block>
    }
    if (!starts_expression(p->current.type)) {
        syntax_error(p, "function body");
    }
    // Pravidlo 21: <func_body> -> <expr> eol
    int line = p->current.line;
    AstExpr *expr = parse_expression(&p->current);
    expect(p, TOKEN_EOL);

    AstStmt *stmt = ast_stmt_new(AST_STMT_EXPR, line);
    stmt->as.expr = expr;
    return stmt;
}

//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//

// =============================================================================
// BLOKY A RIADKY PRIKAZOV
// =============================================================================

/**
 * @brief Spracuje odsadeny blok prikazov (pravidla 22-24: <block> -> indent <stmt_line> <stmt_lines>
 * dedent)
 * @param p Stav parsera
 * @return Zaciatok zretazeneho zoznamu prikazov v bloku
 */
static AstStmt *parse_block(Parser *p) {
    expect(p, TOKEN_BLOCK_BEG);

    AstStmt *head = parse_stmt_line(p);
    AstStmt *tail = last_stmt(head); // riadok s bodkociarkami da viac prikazov

    // AI pomoc: Doplnenie cyklu pre zretazenie prikazov vo viacriadkovom bloku.
    // Nastroj/Model: Claude Code
    // Prompt: "mam rozpisany parse_block v parser.c kde uz kontrolujem BLOCK_BEG a nacitam prvy
    // prikaz do head. dopln mi tam cyklus ktory bude volat parse_stmt_line kym nepride BLOCK_END
    // alebo EOF a pripajat prikazy na koniec zoznamu cez tail pointer, a na konci skontroluj BLOCK_END"
    while (!check(p, TOKEN_BLOCK_END) && !check(p, TOKEN_EOF)) {
        tail->next = parse_stmt_line(p);
        tail = last_stmt(tail->next);
    }

    expect(p, TOKEN_BLOCK_END);
    return head;
}

/**
 * @brief Spracuje jeden logicky riadok bloku (pravidla 25, 28, 29: <stmt_line> -> <simple_stmt> <line_rest>)
 * @param p Stav parsera
 * @return Prvy prikaz riadku, prikazy oddelene ';' su zretazene cez next
 */
static AstStmt *parse_stmt_line(Parser *p) {
    // Pravidlo 27: cyklus nekonci EOL ale BLOCK_END, preto sa za nim nevola line_rest
    if (check(p, TOKEN_KW_WHILE)) {
        return parse_while(p);
    }
    if (check(p, TOKEN_KW_IF)) {
        return parse_if(p);
    }
    if (check(p, TOKEN_KW_FOR)) {
        return parse_for(p);
    }
    if (!starts_simple_stmt(p->current.type)) {
        syntax_error(p, "statement");
    }
    AstStmt *stmt = parse_simple_stmt(p);
    stmt->next = parse_line_rest(p);
    return stmt;
}

/**
 * @brief Spracuje koniec riadku s prikazom (pravidla 28, 29: <line_rest> -> ; <stmt_line> | eol)
 * @param p Stav parsera
 * @return Prikazy, ktore nasleduju na tom istom riadku za bodkociarkou, alebo NULL
 */
static AstStmt *parse_line_rest(Parser *p) {
    if (accept(p, TOKEN_EOL)) {
        return NULL; // Pravidlo 29
    }
    if (last_consumed == TOKEN_BLOCK_END) {
        return NULL; // Pravidlo 83: vyraz skoncil blokom if-vyrazu, EOL uz nieje
    }
    if (!accept(p, TOKEN_SEMICOLON)) { // Pravidlo 28
        syntax_error(p, "end of line or ';'");
    }
    if (accept(p, TOKEN_EOL)) {
        return NULL; // Bodkociarka tesne pred koncom riadku sa prijme (R2)
    }
    return parse_stmt_line(p);
}

// AI pomoc: Spracovanie jednoriadkovej vetvy a tela (pravidla 62 az 64 LL gramatiky).
// Nastroj/Model: Claude Code
// Prompt: "potrebujem parse_inline_stmt pre jednoriadkovu vetvu if a telo for. povolene je return,
// priradenie alebo vyraz, ale nie val, var ani vnoreny if. napis ho tak, aby vyuzil parse_simple_stmt"
//
/**
 * @brief Spracuje jednoriadkovu vetvu alebo telo (pravidla 62 az 64: <inline_stmt> -> return <ret_value> |
 * id = <expr> | <expr>)
 * @param p Stav parsera
 * @return Novo alokovany prikaz, val, var a if sa tu nepovoluju
 */
static AstStmt *parse_inline_stmt(Parser *p) {
    bool is_return = check(p, TOKEN_KW_RETURN); // if starts_with_return

    if (!is_return && !starts_line_expression(p->current.type)) {
        syntax_error(p, "single-line statement");
    }

    return parse_simple_stmt(p);
}

/**
 * @brief Najde posledny prikaz retaze
 * @param stmt Prvy prikaz retaze, nie NULL
 * @return Posledny prikaz retaze
 */
static AstStmt *last_stmt(AstStmt *stmt) {
    while (stmt->next != NULL) {
        stmt = stmt->next;
    }
    return stmt;
}

//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//

// =============================================================================
// JEDNODUCHE PRIKAZY
// =============================================================================

/**
 * @brief Spracuje jednoduchy prikaz (pravidla 30-34: val, var, return, priradenie alebo vyraz)
 * @param p Stav parsera
 * @return Novo alokovany uzol AstStmt
 */
static AstStmt *parse_simple_stmt(Parser *p) {
    switch (p->current.type) {
    case TOKEN_KW_VAL:
    case TOKEN_KW_VAR:
        return parse_var_def(p);
    case TOKEN_KW_RETURN:
        return parse_return(p);
    default:
        return parse_assign_or_expr(p);
    }
}

/**
 * @brief Spracuje definiciu premennej (pravidla 30, 31: <simple_stmt> -> val|var id <opt_type> = <expr>)
 * @param p Stav parsera, aktualny token je val alebo var
 * @return Novo alokovany uzol AST_STMT_VARDEF
 */
static AstStmt *parse_var_def(Parser *p) {
    AstStmt *stmt = ast_stmt_new(AST_STMT_VARDEF, p->current.line);
    stmt->as.var_def.is_var = check(p, TOKEN_KW_VAR);
    advance(p);

    if (!check(p, TOKEN_IDENTIFIER) || p->current.value.str_val == NULL) {
        syntax_error(p, "variable name");
    }
    stmt->as.var_def.name = ast_strdup(p->current.value.str_val);
    advance(p);

    stmt->as.var_def.type = parse_opt_type(p);
    expect(p, TOKEN_ASSIGN); // inicializator je povinny
    stmt->as.var_def.init = parse_expr(p);
    return stmt;
}

/**
 * @brief Spracuje volitelnu anotaciu typu premennej (pravidla 35, 36: <opt_type> -> : <type> | eps)
 * @param p Stav parsera
 * @return Nacitany typ, alebo AST_TYPE_NONE ak je vynechany
 */
static AstType parse_opt_type(Parser *p) {
    if (accept(p, TOKEN_COLON)) {
        return parse_type(p);
    }
    return AST_TYPE_NONE;
}

/**
 * @brief Spracuje prikaz return (pravidla 32, 37, 38: <simple_stmt> -> return <ret_value>)
 * @param p Stav parsera, aktualny token je return
 * @return Novo alokovany uzol AST_STMT_RETURN, jeho hodnota je NULL pre holy return
 */
static AstStmt *parse_return(Parser *p) {
    AstStmt *stmt = ast_stmt_new(AST_STMT_RETURN, p->current.line);
    advance(p);
    if (starts_expression(p->current.type)) {
        stmt->as.ret.value = parse_expression(&p->current); // Pravidlo 37
    } // Pravidlo 38: holy return, ci je povoleny, rozhodne semanticka analyza
    return stmt;
}

/**
 * @brief Spracuje priradenie alebo vyrazovy prikaz (pravidla 33, 34)
 * @param p Stav parsera
 * @return Novo alokovany uzol AST_STMT_ASSIGN alebo AST_STMT_EXPR
 */
static AstStmt *parse_assign_or_expr(Parser *p) {
    int line = p->current.line;

    // Pravidlo 33: <simple_stmt> -> id = <expr>, jedine miesto, kde treba vidiet este jeden token
    if (check(p, TOKEN_IDENTIFIER) && next_is_assign()) {
        AstStmt *stmt = ast_stmt_new(AST_STMT_ASSIGN, line);
        stmt->as.assign.name = ast_strdup(p->current.value.str_val);
        advance(p); // identifikator
        advance(p); // =
        stmt->as.assign.value = parse_expr(p);
        return stmt;
    }

    // Pravidlo 34: <simple_stmt> -> <expr>
    AstStmt *stmt = ast_stmt_new(AST_STMT_EXPR, line);
    stmt->as.expr = parse_expression(&p->current);
    return stmt;
}

//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//

// =============================================================================
// RIADIACE PRIKAZY
// =============================================================================

/**
 * @brief Spracuje cyklus while (pravidlo 40: <while_stmt> -> while <expr> do eol <block>)
 * @param p Stav parsera, aktualny token je while
 * @return Novo alokovany uzol AST_STMT_WHILE s podmienkou a telom cyklu
 */
static AstStmt *parse_while(Parser *p) {
    AstStmt *stmt = ast_stmt_new(AST_STMT_WHILE, p->current.line);
    advance(p); // while
    stmt->as.while_stmt.cond = parse_expr(p);
    expect(p, TOKEN_KW_DO);
    expect(p, TOKEN_EOL);
    stmt->as.while_stmt.body = parse_block(p); // prazdny blok da chybu uz v expect(BLOCK_BEG)
    return stmt;
}

/**
 * @brief Spracuje cyklus for (pravidla 65 az 68, 78, 79: <for_stmt> -> for <for_head> do <for_body>)
 * @param p Stav parsera, aktualny token je for
 * @return Novo alokovany uzol AST_STMT_FOR, pri jednoriadkovom tele a bodkociarke s nasledujucimi prikazmi
 */
static AstStmt *parse_for(Parser *p) {
    AstStmt *stmt = ast_stmt_new(AST_STMT_FOR, p->current.line);
    advance(p); // for

    if (accept(p, TOKEN_EOL)) {
        // Pravidla 68L: viacriadkova hlavicka, generator a kazda straz na vlastnom riadku, konci EOL
        expect(p, TOKEN_BLOCK_BEG);
        parse_generator(p, stmt);
        expect(p, TOKEN_EOL);
        stmt->as.for_stmt.guards = parse_guards(p, true);
        expect(p, TOKEN_BLOCK_END);
    }

    else {
        // Pravidla 67: jednoriadkova hlavicka
        parse_generator(p, stmt);
        stmt->as.for_stmt.guards = parse_guards(p, false);
    }
    expect(p, TOKEN_KW_DO);

    if (accept(p, TOKEN_EOL)) {
        // Pravidla 78: viacriadkove telo cyklu
        stmt->as.for_stmt.body = parse_block(p);
    } else {
        // Pravidla 79: jednoriadkove telo cyklu
        stmt->as.for_stmt.body = parse_inline_stmt(p);
        stmt->next = parse_line_rest(p); // dalsie prikazy na tom istom riadku
    }

    return stmt;
}

/**
 * @brief Spracuje podmienku if (pravidlo 39: <if_stmt> -> if <expr> then eol <block> [else ...])
 * @param p Stav parsera
 * @return Novo alokovany uzol AST_STMT_IF, jeho else_block je NULL, ak vetva else chyba
 */
static AstStmt *parse_if(Parser *p) {
    AstStmt *stmt = ast_stmt_new(AST_STMT_IF, p->current.line);
    advance(p); // if

    stmt->as.if_stmt.cond = parse_expr(p);
    expect(p, TOKEN_KW_THEN);

    if (accept(p, TOKEN_EOL)) {
        // Pravidlo 57: then ako blok, else (43, 44) nasleduje hned za nim
        stmt->as.if_stmt.then_block = parse_block(p);
        stmt->as.if_stmt.else_block = parse_else(p, stmt);
        return stmt;
    }

    // Pravidlo 58: then v jednom riadku
    stmt->as.if_stmt.then_block = parse_inline_stmt(p);
    if (accept(p, TOKEN_KW_ELSE)) {
        // Pravidla 59 a 61: else na tom istom riadku
        stmt->as.if_stmt.else_block = parse_inline_stmt(p);
    }

    // Pravidlo 60 alebo koniec pravidla 61: EOL alebo bodkociarka ukoncuje cely if
    stmt->next = parse_line_rest(p);
    return stmt;
}

/**
 * @brief Spracuje volitelnu vetvu else (BOOLTHEN: else eol <block> | else <if_stmt> | eps)
 * @param p Stav parsera, aktualny token je prvy token za blokom then
 * @param if_stmt Prikaz if, ktoremu vetva patri (pri jednoriadkovom else sa nan zretazi zvysok riadku)
 * @return Zoznam prikazov vetvy else, vnoreny if pri else if, alebo NULL ak else chyba
 */
static AstStmt *parse_else(Parser *p, AstStmt *if_stmt) {
    if (!accept(p, TOKEN_KW_ELSE)) {
        return NULL; // else je volitelne
    }
    if (check(p, TOKEN_KW_IF)) {
        return parse_if(p); // else if - vnoreny
    }
    if (accept(p, TOKEN_EOL)) {
        return parse_block(p); // Pravidlo 45: else ako blok
    }
    // Pravidlo 61: jednoriadkovy else, koniec riadku alebo ; ukoncuje cely if
    AstStmt *body = parse_inline_stmt(p);
    if_stmt->next = parse_line_rest(p);
    return body;
}

/**
 * @brief Spracuje straze cyklu for (pravidla 74 az 77: <guards> -> if <expr> <guards> | eps, rovnako
 * <guard_lines> s koncom riadku za kazdou strazou)
 * @param p Stav parsera
 * @param own_line True pri viacriadkovej hlavicke, kazda straz je na vlastnom riadku a konci EOL
 * @return Prva straz, dalsie cez next, NULL ak ziadna straz nie je
 */
static AstExpr *parse_guards(Parser *p, bool own_line) {
    AstExpr *head = NULL;
    AstExpr *tail = NULL;

    while (accept(p, TOKEN_KW_IF)) {
        AstExpr *guard = parse_expr(p);
        if (own_line) {
            expect(p, TOKEN_EOL); // Pravidlo 76: kazda staz konci koncom riadku
        }
        if (tail == NULL) {
            head = guard;
        } else {
            tail->next = guard;
        }
        tail = guard;
    }
    return head;
}

/**
 * @brief Spracuje generator cyklu for (pravidla 69 az 73: <generator> -> id <- <expr> <range_op> <expr>
 * <opt_step>)
 * @param p Stav parsera
 * @param stmt Uzol AST_STMT_FOR, do ktoreho sa ulozi premenna, rozsah a krok
 */
static void parse_generator(Parser *p, AstStmt *stmt) {
    if (!check(p, TOKEN_IDENTIFIER) || p->current.value.str_val == NULL) {
        syntax_error(p, "loop variable");
    }

    stmt->as.for_stmt.var_name = ast_strdup(p->current.value.str_val);
    advance(p);
    expect(p, TOKEN_LARROW); // '<-'
    stmt->as.for_stmt.start_expr = parse_expr(p);

    // pravidla 70, 71L zahrna hornu hranicu, until nie
    if (check_word(p, "to")) {
        stmt->as.for_stmt.is_inclusive = true;
    } else if (check_word(p, "until")) {
        stmt->as.for_stmt.is_inclusive = false;
    } else {
        syntax_error(p, "'to' or 'until'");
    }

    advance(p);
    stmt->as.for_stmt.end_expr = parse_expr(p);

    // Pravidla 72, 73: volitelny krok
    if (check_word(p, "by")) {
        advance(p);
        stmt->as.for_stmt.step_expr = parse_expr(p);
    } else {
        stmt->as.for_stmt.step_expr = NULL; // implicitny krok 1
    }
}

//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//
//

// =============================================================================
// NAPOJENIE NA EXPR_PARSER
// =============================================================================

/**
 * @brief Spracuje vyraz, ktory musi zacinat na aktualnom tokene
 * @param p Stav parsera
 * @return Strom vyrazu, token, ktory vyraz ukoncil, ostava ako aktualny token
 */
static AstExpr *parse_expr(Parser *p) {
    if (!starts_expression(p->current.type)) {
        syntax_error(p, "expression");
    }

    last_consumed = TOKEN_EOF; // resetujeme posledny token, aby sme vedeli, ze sa zacina novy vyraz
    return parse_expression(&p->current);
}

/**
 * @brief Spracuje if ako vyraz (pravidlo 80: <if_expr> -> if <expr> then <val_body> else <val_body>)
 * @param p Stav parsera, aktualny token je if
 * @return Novo alokovany uzol AST_EXPR_IF, else je pri vyraze povinne, inak syntax error
 */
static AstExpr *parse_if_value(Parser *p) {
    AstExpr *if_expr = ast_expr_new(AST_EXPR_IF, p->current.line);
    advance(p); // if

    if_expr->as.if_expr.cond = parse_expr(p);
    expect(p, TOKEN_KW_THEN);

    if_expr->as.if_expr.then_block = parse_val_body(p);
    expect(p, TOKEN_KW_ELSE); // else je pri if-vyraze povinne (chyba syntakticka kod2)

    if_expr->as.if_expr.else_block = parse_val_body(p);
    return if_expr;
}

/**
 * @brief Spracuje vetvu if-vyrazu (pravidla 81, 82: <val_body> -> eol <block> | <expr> eol)
 * @param p Stav parsera
 * @return Zoznam prikazov vetvy, jednoriadkova hodnota je jeden prikaz AST_STMT_EXPR
 */
static AstStmt *parse_val_body(Parser *p) {
    if (accept(p, TOKEN_EOL)) {
        return parse_block(p); // Pravidlo 81:
    }

    // Pravidlo 82: hodnota v jednom riadku, ulozena ako blok s jednym prikazom
    AstStmt *stmt = ast_stmt_new(AST_STMT_EXPR, p->current.line);
    stmt->as.expr = parse_expr(p);
    return stmt;
}

AstExpr *parse_if_expr(Token *current_token) {
    Parser p;
    p.current = *current_token; // Vytvorenie lokalneho parsera s aktualnym tokenom

    AstExpr *if_expr = parse_if_value(&p);
    *current_token = p.current; // terminator, ktory ukoncif if-vyraz, vracia volajucemu
    return if_expr;
}