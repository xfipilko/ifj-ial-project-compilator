/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: ast.h
 * Autor: Bambura Filip xbambuf00
 * Popis: Vytvaranie, uvolnenie a ladiaci vypis uzlov abstraktneho syntaktickeho stromu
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

#pragma once

#include <stdbool.h>

// ---------- Typy ----------

/// Datove typy. AST_TYPE_NONE znamena "v zdrojaku nenapisane / zatial nezname"
typedef enum {
    AST_TYPE_NONE,
    AST_TYPE_INT,
    AST_TYPE_DOUBLE,
    AST_TYPE_STRING,
    AST_TYPE_UNIT,
    AST_TYPE_BOOL // vysledok porovnania, v zakladnom zadani nie je deklarovatelny typ
} AstType;

// ---------- Vyrazy ----------

typedef enum {
    AST_OP_ADD, // +
    AST_OP_SUB, // -
    AST_OP_MUL, // *
    AST_OP_DIV, // /
    AST_OP_LT,  // mensie ako <
    AST_OP_LTE, // mensie alebo rovne <=
    AST_OP_GT,  // vacsie ako >
    AST_OP_GTE, // vacsie alebo rovne >=
    AST_OP_EQ,  // ==
    AST_OP_NEQ, // !=
    AST_OP_NEG, // unarne minus
    AST_OP_POS, // unarne plus
    AST_OP_NOT, // logicka negacia !a (BOOLTHEN)
    AST_OP_AND, // a && b (BOOLTHEN)
    AST_OP_OR   // a || b (BOOLTHEN)
} AstOp;

typedef enum {
    AST_EXPR_INT,    // literal typu Int
    AST_EXPR_DOUBLE, // literal typu Double
    AST_EXPR_STRING, // literal typu String
    AST_EXPR_UNIT,   // literal ()
    AST_EXPR_ID,     // nazov premennej
    AST_EXPR_UNARY,  // -a, +a
    AST_EXPR_BINARY, // a + b, a < b, ...
    AST_EXPR_CALL,   // f(arg1, arg2)
    AST_EXPR_MEMBER, // pristup cez bodku, objekt.clen (rozsirenie)
    AST_EXPR_BOOL,   // literal true alebo false (BOOLTHEN)
    AST_EXPR_IF,     // if ako vyraz (CONTROL)
    AST_EXPR_INTERP  // interpolovany retazec s"..." (INTERPOLATEDS)
} AstExprKind;

typedef struct AstExpr AstExpr;
typedef struct AstStmt AstStmt;

struct AstExpr {
    AstExprKind kind;
    int line;       // riadok v zdrojaku, pouziva sa v chybovych hlaseniach
    AstType type;   // vyplni semanticka analyza, dovtedy AST_TYPE_NONE
    int list_index; // pri argumente volania: poradie zoznamu argumentov, v ktorom je (od 0), PARAMLISTS
    union {
        int int_val;
        double double_val;
        char *str_val; // AST_EXPR_STRING
        char *name;    // AST_EXPR_ID
        struct {
            AstOp op;
            AstExpr *operand;
        } unary;
        struct {
            AstOp op;
            AstExpr *left;
            AstExpr *right;
        } binary;
        struct {
            char *name;
            AstExpr *args;      // prvy argument, ostatne cez next (vsetky zoznamy za sebou)
            int arg_list_count; // pocet zoznamov argumentov: 1 bezne volanie f(a), viac PARAMLISTS f(a)(b)
        } call;
        struct {
            AstExpr *object;
            char *member_name;
            AstExpr *args;      // argumenty volania metody x.plus(1), NULL ak nie su (EXTKW)
            int arg_list_count; // pocet zoznamov argumentov: 0 bez zatvoriek (x.length), 1 x.plus(1)
        } member;               // AST_EXPR_MEMBER, objekt je vyraz pred bodkou
        bool bool_val;          // AST_EXPR_BOOLm true alebo false
        AstExpr *interp_parts;  // AST_EXPR_INTERP: casti retazca za sebou cez next (literaly aj vyrazy)
        struct {
            AstExpr *cond; // podmienka
            AstStmt *then_block;
            AstStmt *else_block;
        } if_expr; // AST_EXPR_IF, else je tu povinne, nikdy NULL
    } as;
    AstExpr *next; // dalsi argument volania, inak NULL
};

// ---------- Prikazy ----------

typedef enum {
    AST_STMT_VARDEF, // val / var
    AST_STMT_ASSIGN, // x = expr
    AST_STMT_RETURN,
    AST_STMT_IF,
    AST_STMT_WHILE,
    AST_STMT_FOR, // cyklus for (rozsirenie)
    AST_STMT_EXPR // vyraz alebo volanie pouzite ako prikaz
} AstStmtKind;

struct AstStmt {
    AstStmtKind kind;
    int line;
    union {
        struct {
            char *name;
            bool is_var;
            AstType type;
            AstExpr *init;
        } var_def; // is_var: var / val
        struct {
            char *name;
            AstExpr *value;
        } assign;
        struct {
            AstExpr *value;
        } ret; // value je NULL pre holy "return"
        struct {
            AstExpr *cond;
            AstStmt *then_block;
            AstStmt *else_block;
        } if_stmt;
        struct {
            AstExpr *cond;
            AstStmt *body;
        } while_stmt;
        struct {
            char *var_name;
            AstExpr *start_expr; // zaciatok rozsahu (0)
            AstExpr *end_expr;   // horna hranica (10)
            AstExpr *step_expr;  // krok (2), NULL ak "by" nie je
            bool is_inclusive;   // true pre "to", false pre "until"
            AstExpr *guards;     // prva straz (if i != 4), dalsie cez next, NULL ak ziadna
            AstStmt *body;
        } for_stmt; // riadiaca premenna, zaciatok rozsahu a telo cyklu
        AstExpr *expr;
    } as;
    AstStmt *next; // dalsi prikaz v tom istom bloku, pre posledny NULL
};

// ---------- Funkcie a program ----------

typedef struct AstParam {
    char *name;
    AstType type;
    int list_index; // poradie zoznamu parametrov, v ktorom parameter je (od 0), PARAMLISTS
    struct AstParam *next;
} AstParam;

typedef struct AstFunc {
    char *name;
    AstParam *params;     // vsetky parametre vo vsetkych zoznamoch za sebou, NULL ak ziadny nie je
    int param_list_count; // pocet zoznamov: 1 bezna funkcia, 0 bez zatvoriek, viac PARAMLISTS
    AstType ret_type;     // AST_TYPE_NONE, ak nie je uvedeny v hlavicke
    bool is_main;         // oznacena anotaciou @main
    AstStmt *body;        // prvy prikaz, nikdy NULL
    int line;
    struct AstFunc *next;
} AstFunc;

typedef struct AstExtension {
    AstParam *receiver; // prijemca metod, napr. (value: Int), presne jeden typovany parameter
    AstFunc *methods;   // prva metoda bloku extension, ostatne cez next
    int line;
    struct AstExtension *next;
} AstExtension; // jeden blok extension (EXTKW)

typedef struct {
    AstFunc *functions;       // prva funkcia, ostatne cez next
    AstExtension *extensions; // prvy blok extension, ostatne cez next, NULL ak ziadny nie je (EXTKW)
} AstProgram;

// ---------- Funkcie ----------

/// Alokuje vynulovany uzol vyrazu. Pri zlyhani malloc skonci cez error_exit (99)
AstExpr *ast_expr_new(AstExprKind kind, int line);

/// Alokuje vynulovany uzol prikazu. Pri zlyhani malloc skonci cez error_exit (99)
AstStmt *ast_stmt_new(AstStmtKind kind, int line);

/// Uvolni cely strom vratane vsetkych retazcov
void ast_program_free(AstProgram *program);

/// Uvolni jeden vyraz vratane celeho podstromu (nasledujuci uzol v zozname cez next sa neuvolni)
void ast_expr_free(AstExpr *expr);

/// Vypise strom na stderr v citatelnej podobe (na ladenie)
void ast_print(const AstProgram *program);

/**
 * @brief Skopiruje retazec do dynamicky alokovanej pamate
 * @param text Povodny retazec na skopirovanie
 * @return Ukazovatel na novo alokovanu kopiu retazca
 */
char *ast_strdup(const char *text);

/**
 * @brief Alokuje a inicializuje novy uzol programu
 * @return Ukazovatel na alokovany uzol AstProgram
 */
AstProgram *ast_program_new(void);

/**
 * @brief Alokuje a inicializuje novy uzol funkcie
 * @param name Nazov funkcie
 * @param line Cislo riadku v zdrojovom kode
 * @return Ukazovatel na alokovany uzol AstFunc
 */
AstFunc *ast_func_new(const char *name, int line);

/**
 * @brief Alokuje a inicializuje novy blok extension
 * @param line Cislo riadku v zdrojovom kode
 * @return Ukazovatel na alokovany uzol AstExtension
 */
AstExtension *ast_extension_new(int line);

/**
 * @brief Alokuje a inicializuje novy uzol parametra
 * @param name Nazov parametra
 * @param type Datovy typ parametra
 * @return Ukazovatel na alokovany uzol AstParam
 */
AstParam *ast_param_new(const char *name, AstType type);