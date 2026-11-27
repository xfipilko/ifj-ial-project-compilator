/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: expr_parser.c
 * Autor: Luptak Marek xluptam00
 * Popis: Precedencny parser vyrazov (PSA) s podporou rozsireni ++FUNEXP, ++BOOLTHEN,
 *        ++CONTROL, ++VALMEM, ++PARAMLISTS, ++EXTKW (++INTERPOLATEDS rozklada uz scanner)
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
 *
 * - Nastroj/model: Gemini 4 Hydrogen
 *   Ucel: Konzultacia ohladom implementacie precedencnej tabulky a spracovani vyrazov.
 *   Priklad promptu: Implementoval som precedencnu tabulku na riadkoch 73-86, skontroluj moju implementaciu a
 *   navrhni pripadne zmeny.
 */

#include "expr_parser.h"
#include "parser.h" // ++CONTROL: spatne volanie parse_if_expr pre if-vyrazy
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// Precedencne symboly a tabulka (PSA)
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
// Precedencne symboly
typedef enum {
    PSA_MEMBER, /* .id / .id(...) (++VALMEM, ++EXTKW) priorita 0, lava asociativita */
    PSA_UNARY,  /* unarne +, -, !(++BOOLTHEN)        priorita 1, prava asociativita */
    PSA_MUL,    /* *, /                              priorita 2, lava asociativita  */
    PSA_ADD,    /* +, -                              priorita 3, lava asociativita  */
    PSA_REL,    /* <, <=, >, >=                      priorita 4, bez asociativity   */
    PSA_EQ,     /* ==, !=                            priorita 5, bez asociativity   */
    PSA_AND,    /* && (++BOOLTHEN)                   priorita 6, lava asociativita  */
    PSA_OR,     /* || (++BOOLTHEN)                   priorita 7, lava asociativita  */
    PSA_LPAREN, /* (                                                                  */
    PSA_RPAREN, /* )                                                                  */
    PSA_ID,     /* i: identifikator, literal, f(...) (++FUNEXP, ++PARAMLISTS), if (++CONTROL) */
    PSA_END,    /* $: dno zasobnika / ukoncovac vyrazu                                */
    PSA_COUNT
} PsaSymbol;

// Precedencne relacie
typedef enum {
    PREC_ERR = 0, /* zla kombinacia -> syntakticka chyba 2 */
    PREC_SHIFT,   /* < : posun vstupneho terminala na zasobnik   */
    PREC_REDUCE,  /* > : redukcia handle na zasobniku na E        */
    PREC_EQUAL    /* = : parovanie zatvoriek '(' a ')'            */
} PrecRelation;

//==================================================
// Makra pre tabulku
#define SH PREC_SHIFT
#define RD PREC_REDUCE
#define EQ PREC_EQUAL
#define __ PREC_ERR

/*
 * Precedencna tabulka:
 *                      riadok = najvrchnejsi terminal na zasobniku
 *                      stlpec = aktualny vstupny terminal
 * ++VALMEM, ++EXTKW:   postfixove '.id' / '.id(...)' s najvyssou prioritou a lavou asociativitou
 * ++BOOLTHEN:          ! ako unarny operator (prio 1), && (prio 6) a || (prio 7) ako binarne operatory
 * ++INTERPOLATEDS:     s"..." je v scanneri rozlozene na '+' a volania toStr(...) (++FUNEXP)
 */
static const PrecRelation prec_table[PSA_COUNT][PSA_COUNT] = {
    /*                  .id   u+/-!   * /    + -     rel     eq      &&      ||       (       )      i $  */
    /* .id   */ {RD, __, RD, RD, RD, RD, RD, RD, __, RD, __, RD},
    /* u+/-! */ {SH, SH, RD, RD, RD, RD, RD, RD, SH, RD, SH, RD},
    /* * /   */ {SH, SH, RD, RD, RD, RD, RD, RD, SH, RD, SH, RD},
    /* + -   */ {SH, SH, SH, RD, RD, RD, RD, RD, SH, RD, SH, RD},
    /* rel   */ {SH, SH, SH, SH, __, RD, RD, RD, SH, RD, SH, RD},
    /* eq    */ {SH, SH, SH, SH, SH, __, RD, RD, SH, RD, SH, RD},
    /* &&    */ {SH, SH, SH, SH, SH, SH, RD, RD, SH, RD, SH, RD},
    /* ||    */ {SH, SH, SH, SH, SH, SH, SH, RD, SH, RD, SH, RD},
    /* (     */ {SH, SH, SH, SH, SH, SH, SH, SH, SH, EQ, SH, __},
    /* )     */ {RD, __, RD, RD, RD, RD, RD, RD, __, RD, __, RD},
    /* i     */ {RD, __, RD, RD, RD, RD, RD, RD, __, RD, __, RD},
    /* $     */ {SH, SH, SH, SH, SH, SH, SH, SH, SH, __, SH, __},
};

#undef SH
#undef RD
#undef EQ
#undef __
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Mapovanie tokenov na symboly precedencnej tabulky
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

/**
 * @brief ++CONTROL, ++BOOLTHEN Overi, ci token zacina operand alebo podvyraz.
 *        Za hotovym operandom (!expect_operand) ukoncuje vyraz pre hlavny parser
 *        (oddelovace cyklu for to/until/by, straz if a dalsi prikaz za BLOCK_END bez EOL).
 *
 * @param type Typ kontrolovaneho tokenu.
 * @return True ak ide o zaciatok operandu alebo if-vyrazu, inak false.
 */
static bool is_operand_token(TokenType type) {
    switch (type) {
    case TOKEN_IDENTIFIER:
    case TOKEN_INT_LIT:
    case TOKEN_DOUBLE_LIT:
    case TOKEN_STRING_LIT:
    case TOKEN_KW_IF:    // ++CONTROL
    case TOKEN_KW_TRUE:  // ++BOOLTHEN
    case TOKEN_KW_FALSE: // ++BOOLTHEN
        return true;
    default:
        return false;
    }
}

/**
 * @brief ++CONTROL Overi, ci je token jednoznacny ukoncovac vyrazu (vracia sa hlavnemu parseru).
 *
 * @param type Typ kontrolovaneho tokenu.
 * @return True ak token nikdy nepatri dovnutra vyrazu a ma ho spracovat parser.c.
 */
static bool is_expr_end(TokenType type) {
    switch (type) {
    case TOKEN_EOF:
    case TOKEN_EOL:
    case TOKEN_BLOCK_END:
    case TOKEN_SEMICOLON:
    case TOKEN_COMMA:
    case TOKEN_ASSIGN:
    case TOKEN_KW_THEN:
    case TOKEN_KW_DO:   // ++CONTROL (cyklus for / while)
    case TOKEN_KW_ELSE: // ++CONTROL (if-vyraz)
    case TOKEN_KW_VAL:
    case TOKEN_KW_VAR:
    case TOKEN_KW_RETURN:
    case TOKEN_KW_WHILE:
    case TOKEN_KW_DEF:
    case TOKEN_KW_FOR: // ++CONTROL
    case TOKEN_KW_EXTENS:
    case TOKEN_KW_CLASS:
    case TOKEN_KW_TYPE:
    case TOKEN_KW_MATCH:
    case TOKEN_KW_CASE:
    case TOKEN_KW_IMPORT:
    case TOKEN_AT_MAIN:
        return true;
    default:
        return false;
    }
}
//==================================================
// Mapovanie jednotlivych typov tokenov na PSA symboly
//==================================================

/**
 * @brief ++BOOLTHEN, ++CONTROL, ++VALMEM, ++EXTKW Namapuje aktualny token na symbol precedencnej tabulky.
 *
 * @param token          Aktualny vstupny token.
 * @param expect_operand True na zaciatku vyrazu, po '(' alebo po prefixovom/binarnom operatore
 *                       (rozlisuje unarne +/- od binarneho +/-, povoluje '!' a 'if'-vyraz,
 *                       a pri false dovoluje '.id' ci ukonci vyraz pred dalsim operandom).
 * @param paren_depth    Aktualny pocet otvorenych zatvoriek '(' vnutri vyrazu.
 * @param output_symbol  Vystupny PSA symbol.
 * @return True pri platnom mapovani (vratane ukoncovacov -> PSA_END),
 *         False ak token do vyrazu nepatri (syntakticka chyba).
 */
static bool map_token_to_psa(const Token *token, bool expect_operand, int paren_depth,
                             PsaSymbol *output_symbol) {
    if (token == NULL || output_symbol == NULL) {
        return false;
    }

    // ++CONTROL Ukoncovace vyrazu a operandy po hotovom operande (for to/until/by, straz if, riadok po
    // BLOCK_END)
    if (is_expr_end(token->type) || (!expect_operand && is_operand_token(token->type))) {
        *output_symbol = PSA_END;
        return true;
    }

    switch (token->type) {
    case TOKEN_IDENTIFIER:
    case TOKEN_INT_LIT:
    case TOKEN_DOUBLE_LIT:
    case TOKEN_STRING_LIT:
    case TOKEN_KW_IF:    // ++CONTROL: 'if' na mieste operandu (expect_operand == true) je if-vyraz
    case TOKEN_KW_TRUE:  // ++BOOLTHEN: pravdivostny literal true
    case TOKEN_KW_FALSE: // ++BOOLTHEN: pravdivostny literal false
        *output_symbol = PSA_ID;
        return true;

    // ++VALMEM, ++EXTKW: pristup k clenu '.id' / '.id(...)' je platny len za hotovym operandom
    case TOKEN_DOT:
        if (expect_operand) {
            return false;
        }
        *output_symbol = PSA_MEMBER;
        return true;

    case TOKEN_PLUS:
    case TOKEN_MINUS:
        *output_symbol = expect_operand ? PSA_UNARY : PSA_ADD;
        return true;

    // ++BOOLTHEN: logicka negacia '!' je platna len ako unarny operator pred operandom
    case TOKEN_NOT:
        if (!expect_operand) {
            return false;
        }
        *output_symbol = PSA_UNARY;
        return true;

    case TOKEN_MUL:
    case TOKEN_DIV:
        *output_symbol = PSA_MUL;
        return true;

    case TOKEN_LT:
    case TOKEN_LTE:
    case TOKEN_GT:
    case TOKEN_GTE:
        *output_symbol = PSA_REL;
        return true;

    case TOKEN_EQ:
    case TOKEN_NEQ:
        *output_symbol = PSA_EQ;
        return true;

    // ++BOOLTHEN: logicke binarne operatory && a ||
    case TOKEN_AND:
        *output_symbol = PSA_AND;
        return true;

    case TOKEN_OR:
        *output_symbol = PSA_OR;
        return true;

    case TOKEN_LPAREN:
        *output_symbol = PSA_LPAREN;
        return true;

    case TOKEN_RPAREN:
        // ')' mimo otvorenych zatvoriek vyrazu patri volajucemu (napr. argument funkcie)
        *output_symbol = (paren_depth > 0) ? PSA_RPAREN : PSA_END;
        return true;

    default:
        return false;
    }
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Dvojstopovy zasobnik pre precedencnu analyzu (syntakticka + semanticka stopa AST)
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
#define PSA_STACK_INIT_CAP 64

typedef enum {
    STACK_TERM,    // terminal zo vstupu (PSA_ID, operator, '(', ')', '$')
    STACK_NONTERM, // neterminal E s hotovym podstromom AstExpr *
    STACK_MARK     // znacka zaciatku handle '<'
} StackKind;

typedef struct {
    StackKind kind;
    PsaSymbol symbol; /* platne pre STACK_TERM */
    AstOp op;         /* platne pre operatory (unarne aj binarne) */
    int line;         /* cislo riadku tokenu */
    AstExpr *expr;    /* platne pre STACK_NONTERM (a docasne pre PSA_ID a PSA_MEMBER) */
} PsaItem;

typedef struct {
    PsaItem *items;
    size_t size;
    size_t capacity;
} PsaStack;
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Pomocne funkcie pre zasobnik
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
// Uvolni zasobnik a jeho polia (samotne AST uzly ponecha pre volajuceho)
static void stack_free(PsaStack *stack) {
    if (stack == NULL) {
        return;
    }
    free(stack->items);
    stack->items = NULL;
    stack->size = 0;
    stack->capacity = 0;
}

// Uvolni zasobnik vratane vsetkych rozpracovanych uzlov AST (pri chybe pred error_exit)
static void stack_free_with_ast(PsaStack *stack) {
    if (stack == NULL) {
        return;
    }
    for (size_t i = 0; i < stack->size; i++) {
        ast_expr_free(stack->items[i].expr);
    }
    stack_free(stack);
}

// Inicializuje prazdny zasobnik s pociatocnou kapacitou
static void stack_init(PsaStack *stack) {
    stack->items = malloc(PSA_STACK_INIT_CAP * sizeof(PsaItem));
    if (stack->items == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed for PSA stack");
    }
    stack->size = 0;
    stack->capacity = PSA_STACK_INIT_CAP;
}

// Zabezpeci dostatocnu kapacitu zasobnika, pripadne zdvojnasobi
static void stack_ensure_capacity(PsaStack *stack) {
    if (stack->size < stack->capacity) {
        return;
    }
    size_t new_cap = stack->capacity * 2;
    PsaItem *new_items = realloc(stack->items, new_cap * sizeof(PsaItem));
    if (new_items == NULL) {
        stack_free_with_ast(stack);
        error_exit(ERR_INTERNAL, "Memory reallocation failed for PSA stack");
    }
    stack->items = new_items;
    stack->capacity = new_cap;
}

// Prida polozku na vrchol zasobnika
static void stack_push(PsaStack *stack, PsaItem item) {
    stack_ensure_capacity(stack);
    stack->items[stack->size++] = item;
}

// Vlozi polozku na zasobnik na index (posunie ostatne doprava)
static void stack_insert_at(PsaStack *stack, size_t index, PsaItem item) {
    stack_ensure_capacity(stack);
    for (size_t i = stack->size; i > index; i--) {
        stack->items[i] = stack->items[i - 1];
    }
    stack->items[index] = item;
    stack->size++;
}

// Zisti index najvrchnejsieho terminalu na zasobniku (vracia 0 ak nie je)
static size_t stack_top_terminal_index(const PsaStack *stack) {
    for (size_t i = stack->size; i > 0; i--) {
        if (stack->items[i - 1].kind == STACK_TERM) {
            return i - 1;
        }
    }
    return 0;
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Pomocne funkcie pre posun tokenov, volania funkcii a tvorbu uzlov AST
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

// ++PARAMLISTS, ++EXTKW Uvolni rozpracovany uzol volania/clena, zasobnik a ukonci preklad s danym kodom chyby
static void owner_error_exit(AstExpr *owner, PsaStack *stack, ErrorCode code, const char *msg) {
    ast_expr_free(owner);
    stack_free_with_ast(stack);
    error_exit(code, msg);
}

// ++PARAMLISTS, ++EXTKW Posunie sa na dalsi token; pri chybe scannera uvolni aj rozpracovany uzol
// volania/clena
static void advance_owner_token(Token *current_token, AstExpr *owner, PsaStack *stack) {
    token_free(current_token);
    int result = scanner_get_next_token(current_token);
    if (result != ERR_OK) {
        owner_error_exit(owner, stack, result, "Reading of the next token failed");
    }
}

// Posunie sa na dalsi token zo scannera a uvolni predchadzajuci token
static void advance_token(Token *current_token, PsaStack *stack) {
    advance_owner_token(current_token, NULL, stack);
}

// ++FUNEXP, ++PARAMLISTS Skontroluje, ci je dalsi token '(' bez jeho spotrebovania
static bool next_is_lparen(PsaStack *stack) {
    Token next;
    int result = scanner_peek_token(&next);
    // Kontrola citania
    if (result != ERR_OK) {
        stack_free_with_ast(stack);
        error_exit(result, "Reading of the next token failed");
    }
    // Kontrola ci je '('
    bool is_lparen = (next.type == TOKEN_LPAREN);
    token_free(&next);
    return is_lparen;
}

// ++BOOLTHEN Kontrola, ci je symbol binarny operator (vracia true aj pre && a ||)
static bool is_binary_psa(PsaSymbol symbol) {
    return symbol == PSA_MUL || symbol == PSA_ADD || symbol == PSA_REL || symbol == PSA_EQ ||
           symbol == PSA_AND || symbol == PSA_OR;
}

// ++BOOLTHEN Prevod tokenu na AST operaciu (vracia aj AST_OP_NOT, AST_OP_AND, AST_OP_OR)
static AstOp token_to_ast(TokenType type, bool is_unary) {
    // Unarne operatory: ! (++BOOLTHEN), -, +
    if (is_unary) {
        if (type == TOKEN_NOT) { // ++BOOLTHEN
            return AST_OP_NOT;
        }
        return (type == TOKEN_MINUS) ? AST_OP_NEG : AST_OP_POS;
    }

    switch (type) {
    case TOKEN_PLUS:
        return AST_OP_ADD;
    case TOKEN_MINUS:
        return AST_OP_SUB;
    case TOKEN_MUL:
        return AST_OP_MUL;
    case TOKEN_DIV:
        return AST_OP_DIV;
    case TOKEN_LT:
        return AST_OP_LT;
    case TOKEN_LTE:
        return AST_OP_LTE;
    case TOKEN_GT:
        return AST_OP_GT;
    case TOKEN_GTE:
        return AST_OP_GTE;
    case TOKEN_EQ:
        return AST_OP_EQ;
    case TOKEN_NEQ:
        return AST_OP_NEQ;
    case TOKEN_AND: // ++BOOLTHEN
        return AST_OP_AND;
    case TOKEN_OR: // ++BOOLTHEN
        return AST_OP_OR;
    default:
        error_exit(ERR_INTERNAL, "Unexpected operator token in token_to_ast");
        return AST_OP_ADD;
    }
}

// ++BOOLTHEN, ++PARAMLISTS Vytvori listovy uzol AST pre literal alebo identifikator
static AstExpr *create_ast_node(const Token *token) {
    AstExpr *expr = NULL;

    switch (token->type) {
    case TOKEN_INT_LIT:
        expr = ast_expr_new(AST_EXPR_INT, token->line);
        expr->as.int_val = (int)token->value.long_val;
        return expr;
    case TOKEN_DOUBLE_LIT:
        expr = ast_expr_new(AST_EXPR_DOUBLE, token->line);
        expr->as.double_val = token->value.double_val;
        return expr;
    case TOKEN_STRING_LIT:
        expr = ast_expr_new(AST_EXPR_STRING, token->line);
        expr->as.str_val = ast_strdup(token->value.str_val);
        return expr;
    case TOKEN_KW_TRUE:  // ++BOOLTHEN
    case TOKEN_KW_FALSE: // ++BOOLTHEN
        expr = ast_expr_new(AST_EXPR_BOOL, token->line);
        expr->as.bool_val = (token->type == TOKEN_KW_TRUE);
        return expr;
    case TOKEN_IDENTIFIER:
        // ++PARAMLISTS: identifikator funkcie bez zatvoriek ostava AST_EXPR_ID,
        // v semantic.c sa pri is_function prepise na AST_EXPR_CALL s arg_list_count = 0
        expr = ast_expr_new(AST_EXPR_ID, token->line);
        expr->as.name = ast_strdup(token->value.str_val);
        return expr;
    default:
        error_exit(ERR_INTERNAL, "Unexpected token type in create_ast_node");
        return NULL;
    }
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Posun, Literal, Identifikator, Volanie funkcie
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

// ++FUNEXP, ++PARAMLISTS, ++EXTKW Nacita jeden zoznam argumentov '(arg1, arg2, ...)' a priradi list_index
static void parse_single_arg_list(Token *current_token, PsaStack *stack, AstExpr *owner, int list_index,
                                  AstExpr **args_head, AstExpr **args_tail, AstExpr **owner_args) {
    // Spotrebuje otvaraciu zatvorku '(' aktualneho zoznamu argumentov
    advance_owner_token(current_token, owner, stack);

    while (current_token->type != TOKEN_RPAREN) {
        // Rekurzivne sparsuje jeden argument ako samostatny vyraz (zastavi sa na ',' alebo ')')
        AstExpr *arg = parse_expression(current_token);
        arg->list_index = list_index; // ++PARAMLISTS
        arg->next = NULL;

        if (*args_tail == NULL) {
            *args_head = arg;
            *owner_args = arg;
        } else {
            (*args_tail)->next = arg;
        }
        *args_tail = arg;

        if (current_token->type == TOKEN_COMMA) {
            // Spotrebuje ',' a pri koncovej ciarke pred ')' ju povoli iba po novom riadku
            advance_owner_token(current_token, owner, stack);
            if (current_token->type == TOKEN_RPAREN) {
                if (current_token->newline_before) {
                    break;
                }
                token_free(current_token);
                owner_error_exit(owner, stack, ERR_SYNTAX, "Trailing comma without newline before ')'");
            }
        } else if (current_token->type != TOKEN_RPAREN) {
            // Chybajuci oddelovac alebo neplatny token za argumentom -> syntakticka chyba 2
            token_free(current_token);
            owner_error_exit(owner, stack, ERR_SYNTAX, "Expected ',' or ')' in function call arguments");
        }
    }

    // Spotrebuje uzatvaraciu zatvorku ')' tohto zoznamu argumentov
    advance_owner_token(current_token, owner, stack);
}

// ++FUNEXP, ++PARAMLISTS, ++EXTKW Nacita vsetky za sebou iduce zoznamy argumentov '(...)(...)'
static void parse_arg_lists(Token *current_token, PsaStack *stack, AstExpr *owner, AstExpr **args_out,
                            int *list_count_out) {
    AstExpr *args_head = NULL;
    AstExpr *args_tail = NULL;
    int list_count = 0;

    while (current_token->type == TOKEN_LPAREN) {
        parse_single_arg_list(current_token, stack, owner, list_count, &args_head, &args_tail, args_out);
        list_count++;
    }

    *args_out = args_head;
    *list_count_out = list_count;
}

// ++FUNEXP, ++PARAMLISTS Spracuje volanie funkcie id(arg1, ...)(arg2, ...) do uzla AST_EXPR_CALL
// Vstup: v current_token je identifikator, za ktorym nasleduje '('
// Vystup: v current_token ostane prvy token za poslednou uzatvaracou zatvorkou ')'
static AstExpr *parse_function_call(Token *current_token, PsaStack *stack) {
    int line = current_token->line;
    AstExpr *call = ast_expr_new(AST_EXPR_CALL, line);
    call->as.call.name = ast_strdup(current_token->value.str_val);

    // Spotrebuje identifikator funkcie a zastavi sa na prvej otvaracej zatvorke '('
    advance_owner_token(current_token, call, stack);

    parse_arg_lists(current_token, stack, call, &call->as.call.args, &call->as.call.arg_list_count);
    return call;
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Priprava polozky pri posune (shift): vytvori STACK_TERM zo vstupneho tokenu a posunie vstup
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

// ++FUNEXP, ++CONTROL, ++VALMEM, ++EXTKW, ++PARAMLISTS:
// Touto funkciou nemusi hlavny cyklus riesit rozdiel medzi 55, foo(5,5), if..., x.plus(5) ani '('
static PsaItem read_shift_item(Token *current_token, PsaSymbol input_sym, PsaStack *stack) {

    // Pripravi cistu polozku typu STACK_TERM pre dany PSA symbol a riadok
    PsaItem item = {0};
    item.kind = STACK_TERM;
    item.symbol = input_sym;
    item.line = current_token->line;

    //==================================================
    // Operand (i): if-vyraz (++CONTROL), volanie id(...) (++FUNEXP, ++PARAMLISTS), alebo list AST
    if (input_sym == PSA_ID) {

        if (current_token->type == TOKEN_KW_IF) {
            // ++CONTROL: spracuje if ... then ... else ako vyraz cez spatne volanie parsera
            item.expr = parse_if_expr(current_token);
        } else if (current_token->type == TOKEN_IDENTIFIER && next_is_lparen(stack)) {
            // ++FUNEXP, ++PARAMLISTS: spracuje cele volanie id(...)(...) a posunie sa za ')'
            item.expr = parse_function_call(current_token, stack);
        } else {
            // Inak vytvori list AST (cislo, retazec, bool, premenna) a spotrebuje dany token
            item.expr = create_ast_node(current_token);
            advance_token(current_token, stack);
        }
        return item;
    }

    // ++VALMEM, ++EXTKW, ++PARAMLISTS: spotrebuje '.' a nazov clena, pri '(' nacita argumenty metody
    if (input_sym == PSA_MEMBER) {
        advance_token(current_token, stack);
        if (current_token->type != TOKEN_IDENTIFIER || current_token->value.str_val == NULL) {
            token_free(current_token);
            stack_free_with_ast(stack);
            error_exit(ERR_SYNTAX, "Expected member identifier after '.'");
        }
        AstExpr *member = ast_expr_new(AST_EXPR_MEMBER, item.line);
        member->as.member.object = NULL;
        member->as.member.member_name = ast_strdup(current_token->value.str_val);
        // Posunie sa za nazov clena; pri chybe uvolni aj rozpracovany uzol member
        advance_owner_token(current_token, member, stack);
        // ++EXTKW, ++PARAMLISTS: ak nasleduje '(', nacita vsetky zoznamy argumentov (...)(...),
        // inak ostane arg_list_count = 0 (++VALMEM / bezparametricka extension metoda)
        parse_arg_lists(current_token, stack, member, &member->as.member.args,
                        &member->as.member.arg_list_count);
        item.expr = member;
        return item;
    }
    //==================================================

    // Pre operatory (vsetko okrem '(') si zapamata presnu operaciu AstOp (napr. + vs -, u+ vs u-)
    if (input_sym != PSA_LPAREN) {
        item.op = token_to_ast(current_token->type, input_sym == PSA_UNARY);
    }

    // Spotrebuje operator alebo '(' a posunie vstup na dalsi token
    advance_token(current_token, stack);
    return item;
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Redukcia a stavba AST stromu
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
// Najde najvrchnejsiu znacku '<' a zredukuje handle nad nou na neterminal E (s uzlom AST)
static void reduce_handle(PsaStack *stack) {

    // Hlada zvrchu zasobnika prvu znacku STACK_MARK ('<'), kde zacina aktualny handle
    size_t mark_idx = 0;
    bool found_mark = false;
    for (size_t i = stack->size; i > 0; i--) {
        if (stack->items[i - 1].kind == STACK_MARK) {
            mark_idx = i - 1;
            found_mark = true;
            break;
        }
    }

    // Ak znacka '<' chyba, na zasobniku je neplatna postupnost -> syntakticka chyba 2
    if (!found_mark) {
        stack_free_with_ast(stack);
        error_exit(ERR_SYNTAX, "Syntax error in expression (missing handle marker)");
    }

    // Urci zaciatok a dlzku handle (casti zasobnika nad znackou '<')
    size_t handle_start = mark_idx + 1;
    size_t handle_len = stack->size - handle_start;
    const PsaItem *h = &stack->items[handle_start];
    AstExpr *reduced_expr = NULL;

    // GRAMATIKA PRE REDUKCIU (pravidla vyrazu E):
    //==================================================
    // Porovna handle s pravidlami gramatiky (dlzka 1, 2 alebo 3) a vytvori prislusny uzol AST
    if (handle_len == 1 && h[0].kind == STACK_TERM && h[0].symbol == PSA_ID) {

        // Pravidlo E -> i: preberie uz vytvoreny listovy uzol alebo uzol volania funkcie
        reduced_expr = h[0].expr;
    } else if (handle_len == 2 && h[0].kind == STACK_NONTERM && h[1].kind == STACK_TERM &&
               h[1].symbol == PSA_MEMBER) {

        // ++VALMEM, ++EXTKW Pravidlo E -> E .id / E .id(...): pripoji lavy podstrom ako objekt k
        // AST_EXPR_MEMBER
        reduced_expr = h[1].expr;
        reduced_expr->as.member.object = h[0].expr;
    } else if (handle_len == 2 && h[0].kind == STACK_TERM && h[0].symbol == PSA_UNARY &&
               h[1].kind == STACK_NONTERM) {

        // ++BOOLTHEN Pravidlo E -> u+ E | u- E | !E: obali operand unarnym uzlom AST_EXPR_UNARY
        reduced_expr = ast_expr_new(AST_EXPR_UNARY, h[0].line);
        reduced_expr->as.unary.op = h[0].op;
        reduced_expr->as.unary.operand = h[1].expr;
    } else if (handle_len == 2 && h[0].kind == STACK_TERM && h[0].symbol == PSA_LPAREN &&
               h[1].kind == STACK_TERM && h[1].symbol == PSA_RPAREN) {

        // Pravidlo E -> ( ): prazdne zatvorky su v IFJ26 literal typu Unit
        reduced_expr = ast_expr_new(AST_EXPR_UNIT, h[0].line);
    } else if (handle_len == 3 && h[0].kind == STACK_TERM && h[0].symbol == PSA_LPAREN &&
               h[1].kind == STACK_NONTERM && h[2].kind == STACK_TERM && h[2].symbol == PSA_RPAREN) {

        // Pravidlo E -> ( E ): zatvorky iba zrusia obal a zachovaju vnutorny podstrom E
        reduced_expr = h[1].expr;
    } else if (handle_len == 3 && h[0].kind == STACK_NONTERM && h[1].kind == STACK_TERM &&
               is_binary_psa(h[1].symbol) && h[2].kind == STACK_NONTERM) {

        // ++BOOLTHEN Pravidlo E -> E op E (vracia aj && a ||): spoji podstromy do AST_EXPR_BINARY
        reduced_expr = ast_expr_new(AST_EXPR_BINARY, h[1].line);
        reduced_expr->as.binary.op = h[1].op;
        reduced_expr->as.binary.left = h[0].expr;
        reduced_expr->as.binary.right = h[2].expr;
    } else {

        // Ziadne pravidlo nesedi (napr. chyba pravy operand pri "1 +") -> syntakticka chyba 2
        stack_free_with_ast(stack);
        error_exit(ERR_SYNTAX, "Invalid expression syntax during reduction");
    }
    //==================================================

    // Odstrani zo zasobnika '<' aj cely spracovany handle a nahradi ich jedinym neterminalom E
    stack->size = mark_idx;
    PsaItem nonterm = {0};
    nonterm.kind = STACK_NONTERM;
    nonterm.expr = reduced_expr;
    stack_push(stack, nonterm);
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

// Implementacia precedencnej syntaktickej analyzy vyrazu (hlavny cyklus PSA)
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
AstExpr *parse_expression(Token *current_token) {

    // Bezpecnostna kontrola vstupneho ukazovatela na token
    if (current_token == NULL) {
        error_exit(ERR_INTERNAL, "parse_expression called with NULL current_token");
    }

    // Inicializacia prazdneho dvojstopoveho zasobnika a vlozenie dna '$' (PSA_END)
    PsaStack stack = {0};
    stack_init(&stack);

    PsaItem end_marker = {0};
    end_marker.kind = STACK_TERM;
    end_marker.symbol = PSA_END;
    stack_push(&stack, end_marker);

    // expect_operand rozlisuje unarne +/- od binarneho +/-; paren_depth pocita vnutorne zatvorky '('
    bool expect_operand = true;
    int paren_depth = 0;

    //==================================================
    // Hlavny cyklus PSA: opakuje kroky shift/reduce/equal, kym sa cely vyraz nezredukuje na [ '$', E ]
    //==================================================
    while (true) {

        // Prevedie aktualny vstupny token na symbol precedencnej tabulky (vratane ukoncovacov -> PSA_END)
        PsaSymbol input_sym = PSA_END;
        if (!map_token_to_psa(current_token, expect_operand, paren_depth, &input_sym)) {
            stack_free_with_ast(&stack);
            error_exit(ERR_SYNTAX, "Unexpected token in expression");
        }

        // Najde najvrchnejsi terminal na zasobniku (ignoruje neterminaly E nad nim)
        size_t top_term_idx = stack_top_terminal_index(&stack);
        PsaSymbol top_term = stack.items[top_term_idx].symbol;

        // Podmienka uspesneho konca: na zasobniku ostalo len [ '$', E ] a na vstupe je ukoncovac '$'
        // Ukoncovaci token sa NEPOSUVA, zostava v *current_token pre hlavny parser
        if (top_term == PSA_END && input_sym == PSA_END && stack.size == 2 &&
            stack.items[1].kind == STACK_NONTERM) {
            AstExpr *result = stack.items[1].expr;
            stack_free(&stack);
            return result;
        }

        // Vyhlada v precedencnej tabulke akciu medzi terminalom na zasobniku a aktualnym vstupom
        PrecRelation rel = prec_table[top_term][input_sym];

        if (rel == PREC_ERR) {
            // Zakazana kombinacia v tabulke (napr. prazdny vyraz, "a < b < c", "1 + * 2") -> chyba 2
            stack_free_with_ast(&stack);
            error_exit(ERR_SYNTAX, "Invalid or empty expression");

        } else if (rel == PREC_SHIFT) {
            // POSUN ('<'): oznacime zaciatok handle '<' priamo za najvrchnejsi terminal na zasobniku
            PsaItem mark = {0};
            mark.kind = STACK_MARK;
            stack_insert_at(&stack, top_term_idx + 1, mark);

            // Vezmeme vstupny token (alebo cele volanie funkcie), dame ho na zasobnik a posunieme vstup
            PsaItem shifted = read_shift_item(current_token, input_sym, &stack);
            stack_push(&stack, shifted);

            // ++BOOLTHEN, ++CONTROL, ++VALMEM, ++EXTKW Aktualizacia stavu zatvoriek a expect_operand
            if (input_sym == PSA_LPAREN) {
                paren_depth++;
            }
            // Za PSA_ID (vratane if-vyrazu a id(...)) a PSA_MEMBER (.id / .id(...)) nasleduje operator
            expect_operand = (input_sym != PSA_ID && input_sym != PSA_MEMBER);

        } else if (rel == PREC_EQUAL) {
            // PAROVANIE ('='): '(' a ')' sa sparuju bez '<' a zatvorka ')' sa prida na zasobnik
            PsaItem rparen = {0};
            rparen.kind = STACK_TERM;
            rparen.symbol = PSA_RPAREN;
            rparen.line = current_token->line;
            stack_push(&stack, rparen);

            // Uzavreli sme jednu zatvorku: znizi sa hlbka, po ')' cakame operator a posunieme vstup
            paren_depth--;
            expect_operand = false;
            advance_token(current_token, &stack);

        } else {
            // REDUKCIA ('>'): zredukuje handle nad poslednym '<' na neterminal E (vstupny token ostava
            // stat)
            reduce_handle(&stack);
        }
    }
    //==================================================
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
