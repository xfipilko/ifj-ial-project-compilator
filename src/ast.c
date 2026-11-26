/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: ast.c
 * Autor: Bambura Filip xbambuf00
 * Popis: Implementacia AST uzlov a funkcii pre ich alokaciu a uvolnenie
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

#include "ast.h"
#include "error.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// AI pomoc: Doplnenie deklaracii (hlaviciek) vsetkych static funkcii na zaciatok
// suboru, rozdelenych na sekcie.
// Nastroj/Model: Claude Sonnet 5.5 - Claude Code
// Prompt: "teraz to iste v ast.c, sekcie budu uvolnenie pamate a ladiaci vypis"
// Pokracovanie od: AI pomoc: Rozdelenie deklaracii static funkcii na tematicke
// sekcie (len deklaracie, nie tela funkcii) v parser.c.
//

// AI pomoc: Nadpisy sekcii pri telach funkcii zmenene na trojriadkovy banner so
// znakmi =, zmazanie starych
// oddelovacov v strede suboru.
// Nastroj/Model: Claude Sonnet 5.5 - Claude Code
// Prompt: "teraz sprav to iste pre ast"
// Pokracovanie od: AI pomoc: Zmena nadpisov sekcii pri telach funkcii na
// trojriadkovy banner so znakmi = v parser.c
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
// =============================================================================

// ---------- Uvolnenie pamate ----------

static void free_expr(AstExpr *expr);
static void free_expr_list(AstExpr *expr);
static void free_stmt(AstStmt *stmt);
static void free_stmt_list(AstStmt *stmt);
static void free_params(AstParam *param);
static void free_func(AstFunc *func);

// ---------- Ladiaci vypis ----------

static void print_indent(int depth);
static const char *type_to_string(AstType type);
static const char *op_to_string(AstOp op);
static void print_expr(const AstExpr *expr, int depth);
static void print_while(const AstStmt *stmt, int depth);
static void print_if(const AstStmt *stmt, int depth);
static void print_for(const AstStmt *stmt, int depth);
static void print_stmt_list(const AstStmt *stmt, int depth);
static void print_param_lists(const AstFunc *func);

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
// VYTVARANIE UZLOV
// =============================================================================

/**
 * @brief Alokuje a inicializuje novy uzol vyrazu
 * @param kind Druh uzla vyrazu, ktory sa ma vytvorit
 * @param line Cislo riadku v zdrojovom kode
 * @return Ukazovatel na alokovany uzol AstExpr
 */
AstExpr *ast_expr_new(AstExprKind kind, int line) {
    AstExpr *expr = calloc(1, sizeof(AstExpr));
    if (expr == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    expr->kind = kind;
    expr->line = line;
    expr->type = AST_TYPE_NONE;

    if (kind == AST_EXPR_CALL) {
        expr->as.call.arg_list_count = 1; // bezne volanie f(a) ma jeden zoznam argumentov
    }

    return expr;
}

/**
 * @brief Alokuje a inicializuje novy uzol prikazu
 * @param kind Druh uzla prikazu, ktory sa ma vytvorit
 * @param line Cislo riadku v zdrojovom kode
 * @return Ukazovatel na alokovany uzol AstStmt
 */
AstStmt *ast_stmt_new(AstStmtKind kind, int line) {
    AstStmt *stmt = calloc(1, sizeof(AstStmt));
    if (stmt == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    stmt->kind = kind;
    stmt->line = line;
    return stmt;
}

/**
 * @brief Skopiruje retazec do dynamicky alokovanej pamate
 * @param text Povodny retazec na skopirovanie
 * @return Ukazovatel na novo alokovanu kopiu retazca
 */
char *ast_strdup(const char *text) {
    if (text == NULL) {
        return NULL;
    }
    size_t len = strlen(text);
    char *copy = malloc(len + 1);
    if (copy == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    memcpy(copy, text, len + 1);
    return copy;
}

/**
 * @brief Alokuje a inicializuje novy uzol programu
 * @return Ukazovatel na alokovany uzol AstProgram
 */
AstProgram *ast_program_new(void) {
    AstProgram *program = calloc(1, sizeof(AstProgram));
    if (program == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    return program;
}

/**
 * @brief Alokuje a inicializuje novy uzol funkcie
 * @param name Nazov funkcie
 * @param line Cislo riadku v zdrojovom kode
 * @return Ukazovatel na alokovany uzol AstFunc
 */
AstFunc *ast_func_new(const char *name, int line) {
    AstFunc *func = calloc(1, sizeof(AstFunc));
    if (func == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    func->name = ast_strdup(name);
    func->line = line;
    func->ret_type = AST_TYPE_NONE;
    func->param_list_count = 1; // defaultne jedna skupina parametrov
    return func;
}

/**
 * @brief Alokuje a inicializuje novy blok extension
 * @param line Cislo riadku v zdrojovom kode
 * @return Ukazovatel na alokovany uzol AstExtension
 */
AstExtension *ast_extension_new(int line) {
    AstExtension *ext = calloc(1, sizeof(AstExtension));
    if (ext == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    ext->line = line;
    return ext;
}

/**
 * @brief Alokuje a inicializuje novy uzol parametra
 * @param name Nazov parametra
 * @param type Datovy typ parametra
 * @return Ukazovatel na alokovany uzol AstParam
 */
AstParam *ast_param_new(const char *name, AstType type) {
    AstParam *param = calloc(1, sizeof(AstParam));
    if (param == NULL) {
        error_exit(ERR_INTERNAL, "Memory allocation failed");
    }
    param->name = ast_strdup(name);
    param->type = type;
    return param;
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
// UVOLNENIE PAMATE
// =============================================================================

/**
 * @brief Uvolni jeden uzol vyrazu a jeho podstromy
 * @param expr Uzol vyrazu na uvolnenie
 */
static void free_expr(AstExpr *expr) {
    // NULL uzol nie je co uvolnovat (koniec rekurzie)
    if (expr == NULL) {
        return;
    }
    // Najprv uvolnime vsetko, co uzol vlastni, podla jeho druhu
    switch (expr->kind) {
    case AST_EXPR_STRING:
        // retazcovy literal je dynamicky alokovany
        free(expr->as.str_val);
        break;
    case AST_EXPR_ID:
        // nazov identifikatora je dynamicky alokovany
        free(expr->as.name);
        break;
    case AST_EXPR_UNARY:
        // unarny operator ma jediny operand
        free_expr(expr->as.unary.operand);
        break;
    case AST_EXPR_BINARY:
        // binarny operator ma lavy a pravy podvyraz
        free_expr(expr->as.binary.left);
        free_expr(expr->as.binary.right);
        break;
    case AST_EXPR_CALL:
        // volanie funkcie: nazov funkcie + zoznam argumentov
        free(expr->as.call.name);
        free_expr_list(expr->as.call.args);
        break;
    case AST_EXPR_MEMBER:
        // pristup k clenu (object.member): objekt + nazov clena
        free_expr(expr->as.member.object);
        free(expr->as.member.member_name);
        free_expr_list(expr->as.member.args); // argumenty metody (EXTKW)
        break;
    case AST_EXPR_INTERP:
        // interpolovany retazec: zoznam casti (literaly aj vyrazy)
        free_expr_list(expr->as.interp_parts);
        break;
    case AST_EXPR_IF:
        // if ako vyraz: podmienka + obe vetvy (kazda je zoznam prikazov)
        free_expr(expr->as.if_expr.cond);            // if
        free_stmt_list(expr->as.if_expr.then_block); // then
        free_stmt_list(expr->as.if_expr.else_block); // else
        break;
    case AST_EXPR_INT:
    case AST_EXPR_DOUBLE:
    case AST_EXPR_UNIT:
    case AST_EXPR_BOOL: // literal true alebo false (BOOLTHEN)
        // literaly bez dynamickych dat, nie je co uvolnit okrem samotneho uzla
        break;
    }
    // Nakoniec uvolnime samotny uzol vyrazu
    free(expr);
}

/**
 * @brief Uvolni zretazeny zoznam vyrazov
 * @param expr Prvy vyraz v zozname
 */
static void free_expr_list(AstExpr *expr) {
    while (expr != NULL) {
        AstExpr *next = expr->next;
        free_expr(expr);
        expr = next;
    }
}

/**
 * @brief Uvolni jeden vyraz vratane celeho podstromu, volaju ho aj ine moduly (napr. expr_parser pri chybe)
 * @param expr Koren vyrazu na uvolnenie, NULL sa ignoruje
 */
void ast_expr_free(AstExpr *expr) { free_expr(expr); }

/**
 * @brief Uvolni jeden uzol prikazu a jeho vnorene casti
 * @param stmt Uzol prikazu na uvolnenie
 */
static void free_stmt(AstStmt *stmt) {
    // NULL uzol nie je co uvolnovat (koniec rekurzie)
    if (stmt == NULL) {
        return;
    }
    // Najprv uvolnime vsetko, co uzol vlastni, podla jeho druhu
    switch (stmt->kind) {
    case AST_STMT_VARDEF:
        // definicia premennej: nazov + inicializacny vyraz
        free(stmt->as.var_def.name);
        free_expr(stmt->as.var_def.init);
        break;
    case AST_STMT_ASSIGN:
        // priradenie: nazov cielovej premennej + priradzovana hodnota
        free(stmt->as.assign.name);
        free_expr(stmt->as.assign.value);
        break;
    case AST_STMT_RETURN:
        // return: vracany vyraz
        free_expr(stmt->as.ret.value);
        break;
    case AST_STMT_IF:
        // if prikaz: podmienka + obe vetvy (kazda je zoznam prikazov)
        free_expr(stmt->as.if_stmt.cond);            // if
        free_stmt_list(stmt->as.if_stmt.then_block); // then
        free_stmt_list(stmt->as.if_stmt.else_block); // else
        break;
    case AST_STMT_WHILE:
        // while cyklus: podmienka + telo cyklu
        free_expr(stmt->as.while_stmt.cond);      // while cond
        free_stmt_list(stmt->as.while_stmt.body); // body
        break;
    case AST_STMT_FOR:
        // for cyklus: nazov iteracnej premennej, vyrazy rozsahu
        // (start, end, step), guards a telo cyklu
        free(stmt->as.for_stmt.var_name);
        free_expr(stmt->as.for_stmt.start_expr);  // for start
        free_expr(stmt->as.for_stmt.end_expr);    // for end
        free_expr(stmt->as.for_stmt.step_expr);   // for step
        free_expr_list(stmt->as.for_stmt.guards); // for guards
        free_stmt_list(stmt->as.for_stmt.body);   // for body
        break;
    case AST_STMT_EXPR:
        // prikaz tvoreny samotnym vyrazom (napr. volanie funkcie)
        free_expr(stmt->as.expr);
        break;
    }
    // Nakoniec uvolnime samotny uzol prikazu
    free(stmt);
}

/**
 * @brief Uvolni zretazeny zoznam prikazov
 * @param stmt Prvy prikaz v zozname
 */
static void free_stmt_list(AstStmt *stmt) {
    while (stmt != NULL) {
        AstStmt *next = stmt->next;
        free_stmt(stmt);
        stmt = next;
    }
}

/**
 * @brief Uvolni zretazeny zoznam parametrov funkcie
 * @param param Prvy parameter v zozname
 */
static void free_params(AstParam *param) {
    while (param != NULL) {
        AstParam *next = param->next;
        free(param->name);
        free(param);
        param = next;
    }
}

/**
 * @brief Uvolni uzol funkcie, jej parametre a prikazy tela
 * @param func Uzol funkcie na uvolnenie
 */
static void free_func(AstFunc *func) {
    if (func == NULL) {
        return;
    }
    free(func->name);
    free_params(func->params);
    free_stmt_list(func->body);
    free(func);
}

/**
 * @brief Uvolni cely syntakticky strom vratane vsetkych funkcii a prikazov
 * @param program Koren programu na uvolnenie
 */
void ast_program_free(AstProgram *program) {
    if (program == NULL) {
        return;
    }
    AstFunc *func = program->functions;
    while (func != NULL) {
        AstFunc *next = func->next;
        free_func(func);
        func = next;
    }

    AstExtension *ext = program->extensions;
    while (ext != NULL) {
        AstExtension *next_ext = ext->next;
        free_params(ext->receiver); // prijemca je jeden AstParam
        AstFunc *method = ext->methods;
        while (method != NULL) {
            AstFunc *next_method = method->next;
            free_func(method);
            method = next_method;
        }
        free(ext);
        ext = next_ext;
    }

    free(program);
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
// LADIACI VYPIS
// =============================================================================

/**
 * @brief Vypise medzery na odsadenie stromu
 * @param depth Uroven odsadenia
 */
static void print_indent(int depth) {
    for (int i = 0; i < depth; i++) {
        fprintf(stderr, "  ");
    }
}

/**
 * @brief Prevedie datovy typ AST na citatelny retazec
 * @param type Datovy typ na prevod
 * @return Textova podoba datoveho typu
 */
static const char *type_to_string(AstType type) {
    switch (type) {
    case AST_TYPE_NONE:
        return "none";
    case AST_TYPE_INT:
        return "Int";
    case AST_TYPE_DOUBLE:
        return "Double";
    case AST_TYPE_STRING:
        return "String";
    case AST_TYPE_UNIT:
        return "Unit";
    case AST_TYPE_BOOL:
        return "Bool";
    }
    return "unknown";
}

/**
 * @brief Prevedie operator AST na citatelny retazec
 * @param op Operator na prevod
 * @return Textova podoba operatora
 */
static const char *op_to_string(AstOp op) {
    switch (op) {
    case AST_OP_ADD:
        return "+";
    case AST_OP_SUB:
        return "-";
    case AST_OP_MUL:
        return "*";
    case AST_OP_DIV:
        return "/";
    case AST_OP_LT:
        return "<";
    case AST_OP_LTE:
        return "<=";
    case AST_OP_GT:
        return ">";
    case AST_OP_GTE:
        return ">=";
    case AST_OP_EQ:
        return "==";
    case AST_OP_NEQ:
        return "!=";
    case AST_OP_NEG:
        return "-";
    case AST_OP_POS:
        return "+";
    case AST_OP_NOT:
        return "!";
    case AST_OP_AND:
        return "&&";
    case AST_OP_OR:
        return "||";
    }
    return "?";
}

/**
 * @brief Vypise vyraz a jeho potomkov na stderr
 * @param expr Vyraz na vypis
 * @param depth Aktualna hlbka odsadenia
 */
static void print_expr(const AstExpr *expr, int depth) {
    if (expr == NULL) {
        print_indent(depth);
        fprintf(stderr, "null\n");
        return;
    }
    print_indent(depth);
    switch (expr->kind) {
    case AST_EXPR_INT:
        fprintf(stderr, "Int %d\n", expr->as.int_val);
        break;
    case AST_EXPR_DOUBLE:
        fprintf(stderr, "Double %g\n", expr->as.double_val);
        break;
    case AST_EXPR_STRING:
        fprintf(stderr, "String \"%s\"\n", expr->as.str_val ? expr->as.str_val : "");
        break;
    case AST_EXPR_UNIT:
        fprintf(stderr, "Unit ()\n");
        break;
    case AST_EXPR_ID:
        fprintf(stderr, "Id %s\n", expr->as.name ? expr->as.name : "");
        break;
    case AST_EXPR_UNARY:
        fprintf(stderr, "Unary %s (line %d)\n", op_to_string(expr->as.unary.op), expr->line);
        print_expr(expr->as.unary.operand, depth + 1);
        break;
    case AST_EXPR_BINARY:
        fprintf(stderr, "Binary %s (line %d)\n", op_to_string(expr->as.binary.op), expr->line);
        print_expr(expr->as.binary.left, depth + 1);
        print_expr(expr->as.binary.right, depth + 1);
        break;
    case AST_EXPR_CALL:
        fprintf(stderr, "Call %s (line %d)\n", expr->as.call.name ? expr->as.call.name : "", expr->line);
        for (const AstExpr *arg = expr->as.call.args; arg != NULL; arg = arg->next) {
            print_expr(arg, depth + 1);
        }
        break;
    case AST_EXPR_MEMBER:
        fprintf(stderr, "Member %s (line %d)\n",
                expr->as.member.member_name ? expr->as.member.member_name : "", expr->line);
        print_expr(expr->as.member.object, depth + 1);
        for (const AstExpr *arg = expr->as.member.args; arg != NULL; arg = arg->next) {
            print_expr(arg, depth + 1);
        }
        break;
    case AST_EXPR_INTERP:
        fprintf(stderr, "Interp (line %d)\n", expr->line);
        for (const AstExpr *part = expr->as.interp_parts; part != NULL; part = part->next) {
            print_expr(part, depth + 1);
        }
        break;
    case AST_EXPR_BOOL:
        fprintf(stderr, "Bool %s (line %d)\n", expr->as.bool_val ? "true" : "false", expr->line);
        break;
    case AST_EXPR_IF:
        fprintf(stderr, "IfExpr (line %d)\n", expr->line); // if
        print_expr(expr->as.if_expr.cond, depth + 1);
        print_indent(depth + 1);
        fprintf(stderr, "Then:\n");                              // then
        print_stmt_list(expr->as.if_expr.then_block, depth + 2); // blok
        print_indent(depth + 1);
        fprintf(stderr, "Else:\n");                              // else
        print_stmt_list(expr->as.if_expr.else_block, depth + 2); // blok
        break;
    }
}

/**
 * @brief Vypise prikaz while
 * @param stmt Prikaz typu AST_STMT_WHILE
 * @param depth Aktualna hlbka odsadenia
 */
static void print_while(const AstStmt *stmt, int depth) {
    fprintf(stderr, "While (line %d)\n", stmt->line);
    print_expr(stmt->as.while_stmt.cond, depth + 1);
    print_indent(depth + 1);
    fprintf(stderr, "Body:\n");
    print_stmt_list(stmt->as.while_stmt.body, depth + 2);
}

/**
 * @brief Vypise prikaz if
 * @param stmt Prikaz typu AST_STMT_IF
 * @param depth Aktualna hlbka odsadenia
 */
static void print_if(const AstStmt *stmt, int depth) {
    fprintf(stderr, "If (line %d)\n", stmt->line);
    print_expr(stmt->as.if_stmt.cond, depth + 1);
    print_indent(depth + 1);
    fprintf(stderr, "Then:\n");
    print_stmt_list(stmt->as.if_stmt.then_block, depth + 2);
    print_indent(depth + 1);
    if (stmt->as.if_stmt.else_block != NULL) {
        fprintf(stderr, "Else:\n");
        print_stmt_list(stmt->as.if_stmt.else_block, depth + 2);
    } else {
        fprintf(stderr, "Else: none\n");
    }
}

/**
 * @brief Vypise cyklus for: premennu, rozsah, krok, strazy a telo
 * @param stmt Prikaz typu AST_STMT_FOR
 * @param depth Aktualna hlbka odsadenia
 */
static void print_for(const AstStmt *stmt, int depth) {
    // hlavicka: meno riadiacej premennej, 'to` alebo `until` a riadok
    fprintf(stderr, "For %s %s (line %d)\n",
            stmt->as.for_stmt.var_name ? stmt->as.for_stmt.var_name
                                       : "", // ak "var_name" je NULL, vypise sa prazdny retazec
            stmt->as.for_stmt.is_inclusive ? "to" : "until",
            stmt->line); // "to" alebo "until" podla hodnoty is_inclusive

    // zaciatok rozsahu (povinny)
    print_indent(depth + 1);
    fprintf(stderr, "From:\n");
    print_expr(stmt->as.for_stmt.start_expr, depth + 2);

    // horna hranica rozsahu (povinna)
    print_indent(depth + 1);
    fprintf(stderr, "End:\n");
    print_expr(stmt->as.for_stmt.end_expr, depth + 2);

    // krok (volitelny, bez "by" je NULL)
    print_indent(depth + 1);
    if (stmt->as.for_stmt.step_expr != NULL) {
        fprintf(stderr, "Step:\n");
        print_expr(stmt->as.for_stmt.step_expr, depth + 2);
    } else {
        fprintf(stderr, "Step: none\n");
    }

    // strazy (volitelne, zretazene cez next)
    print_indent(depth + 1);
    if (stmt->as.for_stmt.guards != NULL) {
        fprintf(stderr, "Guards:\n");
        for (const AstExpr *guard = stmt->as.for_stmt.guards; guard != NULL; guard = guard->next) {
            print_expr(guard, depth + 2);
        }
    } else {
        fprintf(stderr, "Guards: none\n");
    }

    // telo cyklu
    print_indent(depth + 1);
    fprintf(stderr, "Body:\n");
    print_stmt_list(stmt->as.for_stmt.body, depth + 2);
}

/**
 * @brief Vypise zoznam prikazov na stderr
 * @param stmt Prvy prikaz na vypis
 * @param depth Aktualna hlbka odsadenia
 */
static void print_stmt_list(const AstStmt *stmt, int depth) {
    while (stmt != NULL) {
        print_indent(depth);
        switch (stmt->kind) {

        case AST_STMT_VARDEF:
            fprintf(stderr, "VarDef %s %s: %s (line %d)\n", stmt->as.var_def.is_var ? "var" : "val",
                    stmt->as.var_def.name ? stmt->as.var_def.name : "", type_to_string(stmt->as.var_def.type),
                    stmt->line);
            if (stmt->as.var_def.init != NULL) {
                print_expr(stmt->as.var_def.init, depth + 1);
            }
            break;

        case AST_STMT_ASSIGN:
            fprintf(stderr, "Assign %s (line %d)\n", stmt->as.assign.name ? stmt->as.assign.name : "",
                    stmt->line);
            print_expr(stmt->as.assign.value, depth + 1);
            break;

        case AST_STMT_RETURN:
            fprintf(stderr, "Return (line %d)\n", stmt->line);
            if (stmt->as.ret.value != NULL) {
                print_expr(stmt->as.ret.value, depth + 1);
            }
            break;

        case AST_STMT_IF:
            print_if(stmt, depth);
            break;

        case AST_STMT_WHILE:
            print_while(stmt, depth);
            break;

        case AST_STMT_FOR:
            print_for(stmt, depth);
            break;

        case AST_STMT_EXPR:
            fprintf(stderr, "Expr (line %d)\n", stmt->line);
            print_expr(stmt->as.expr, depth + 1);
            break;
        }
        stmt = stmt->next;
    }
}

/**
 * @brief Vypise zoznamy parametrov funkcie, kazdy zoznam v zatvorkach, aj prazdny
 * @param func Funkcia, ktorej zoznamy sa vypisu
 */
static void print_param_lists(const AstFunc *func) {
    if (func->param_list_count == 0) {
        fprintf(stderr, "none"); // funkcia bez zatvoriek
        return;
    }
    for (int list = 0; list < func->param_list_count; list++) {
        fprintf(stderr, "(");
        const char *separator = "";
        /**
         * AI pomoc: Vypis parametrov danej skupiny parametrov a uzavretie zatvorky
         * Nastroj/Model: Gemini 3.8 Flash - Antigravity
         * Prompt: "dopis sem cyklus cez func->params, ktory prejde parametre s list_index == list,
         * vypise ich vo formate meno: typ oddelene ciarkou cez separator a na konci uzavrie zatvorku ')'"
         */
        for (const AstParam *param = func->params; param != NULL; param = param->next) {
            if (param->list_index == list) {
                fprintf(stderr, "%s%s: %s", separator, param->name ? param->name : "",
                        type_to_string(param->type));
                separator = ", ";
            }
        }
        fprintf(stderr, ")");
    }
}

/**
 * @brief Vypise cely syntakticky strom na stderr
 * @param program Koren programu na vypis
 */
void ast_print(const AstProgram *program) {
    if (program == NULL) {
        fprintf(stderr, "Program (null)\n");
        return;
    }
    fprintf(stderr, "Program\n");
    for (const AstFunc *func = program->functions; func != NULL; func = func->next) {
        print_indent(1);
        fprintf(stderr, "Function %s (line %d)%s params: ", func->name ? func->name : "", func->line,
                func->is_main ? " @main" : "");
        print_param_lists(func);
        fprintf(stderr, " returns: %s\n", type_to_string(func->ret_type));
        print_stmt_list(func->body, 2);
    }
    for (const AstExtension *ext = program->extensions; ext != NULL; ext = ext->next) {
        print_indent(1);
        fprintf(stderr, "Extension (%s: %s) (line %d)\n", ext->receiver->name ? ext->receiver->name : "",
                type_to_string(ext->receiver->type), ext->line);
        for (const AstFunc *method = ext->methods; method != NULL; method = method->next) {
            print_indent(2);
            fprintf(stderr, "Method %s (line %d) params: ", method->name ? method->name : "", method->line);
            print_param_lists(method);
            fprintf(stderr, " returns: %s\n", type_to_string(method->ret_type));
            print_stmt_list(method->body, 3);
        }
    }
}