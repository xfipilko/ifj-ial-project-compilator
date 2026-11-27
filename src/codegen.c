/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: codegen.c
 * Autor: Gruber Ales xgrubea00
 * Popis: Generator cieloveho kodu IFJcode26
 */

#include "codegen.h"
#include "ast.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/*
 * AI bolo vyuzite pri hladani a oprave chyb v generovani kodu pre rozsirenia
 * a pri doplneni a uprave Doxygen komentarov (@brief, @param, @return).
 * Navrh riesenia, implementacia a testovanie boli vykonane samostatne.
 * Model: Claude Opus 5.5 - Claude Code
 * Pouzity prompt: "Skontroluj generovanie kodu pre rozsirenia a najdi chyby, ktore sposobuju
 * zly vystup v interpreteri." a "Skontroluj Doxygen komentare a dopln chybajuce @param."
 */

static unsigned long label_counter = 0;       // pocita pocet if/while v celom programe
static bool current_function_is_unit = false; // true ak je aktualna funkcia typu unit, false inak
static unsigned long for_id_counter = 0;      // unikatne ID pre kazdy for cyklus v ramci funkcie
static const AstProgram *current_program =
    NULL; // ukazovatel na aktualny program, aby sa dalo hladat parametre funkcii
static AstType current_function_ret_type = AST_TYPE_NONE; // typ navratovej hodnoty aktualnej funkcie
static const AstParam *current_function_params = NULL;    // ukazovatel na parametre aktualnej funkcie
static const AstParam *current_extension_receiver =
    NULL; // ukazovatel na receiver aktualnej extension, NULL ak nie je v extension
static bool codegen_emit_builtins(void);
static bool codegen_generate_statement(const AstStmt *stmt, bool isTail, AstType expected_type);
static bool codegen_generate_statement_list(const AstStmt *stmt, bool isTail, AstType expected_type);
static bool codegen_emit_locals(const AstStmt *stmt);
static bool codegen_emit_builtin_floor(void);
static bool codegen_emit_expression(const AstExpr *expr);

/** @brief Vrati nazov typu v podobe retezca.
 *  @param type Typ, ktoreho nazov sa ma ziskat.
 *  @return Nazov typu.
 */
static const char *codegen_type_name(AstType type) {
    switch (type) {
    case AST_TYPE_INT:
        return "Int";
    case AST_TYPE_DOUBLE:
        return "Double";
    case AST_TYPE_STRING:
        return "String";
    case AST_TYPE_BOOL:
        return "Bool";
    case AST_TYPE_UNIT:
        return "Unit";
    default:
        return "Unknown";
    }
}

typedef struct { // uchovava informacie o lokalnej premennej v ramci jednej funkcie
    const char *name;
    int id;
    AstType type;
} VarEntry;

/*
 * Nasledujuci segment kodu (zasobnik lokalnych premennych a premenovanie
 * prekrytych premennych pomocou unikatneho sufixu $id) bol vytvoreny s pomocou AI.
 * Model: Gemini - Flash
 * Pouzity prompt: "Ako v generatore kodu IFJcode26 riesit prekryvanie lokalnych
 * premennych s rovnakym menom vo vnorenych blokoch if a while v ramci jedneho LF?"
 */

static VarEntry var_stack[1024]; // maximalna velkost zasobnika lokalnych premennych v ramci jednej funkcie
static int var_stack_top = 0;    // index na vrchol zasobnika lokalnych premennych
static int var_next_id = 0;      // pocitadlo pre generovanie unikatnych identifikatorov lokalnych premennych

/**
 * @brief Zaregistruje lokalnu premennu do zasobnika a priradi jej unikatny identifikator.
 * @param name Meno lokalnej premennej.
 * @param type Typ lokalnej premennej.
 * @return Unikatny identifikator lokalnej premennej.
 */
static int register_local_var(const char *name, AstType type) {
    if (var_stack_top >= 1024) {
        return -1;
    }
    int id = var_next_id++;
    var_stack[var_stack_top].name = name;
    var_stack[var_stack_top].id = id;
    var_stack[var_stack_top].type = type;
    var_stack_top++;
    return id;
}

/**
 * @brief Vyhlada typ premennej podla jej mena v zasobniku lokalnych premennych a parametroch aktualnej
 * funkcie.
 * @param name Meno premennej.
 * @return Typ premennej, alebo AST_TYPE_NONE ak premenna nebola najdena.
 */
static AstType lookup_var_type(const char *name) {
    for (int i = var_stack_top - 1; i >= 0; i--) {
        if (strcmp(var_stack[i].name, name) == 0) {
            return var_stack[i].type;
        }
    }
    for (const AstParam *p = current_function_params; p != NULL; p = p->next) {
        if (strcmp(p->name, name) == 0) {
            return p->type;
        }
    }
    if (current_extension_receiver != NULL && strcmp(current_extension_receiver->name, name) == 0) {
        return current_extension_receiver->type;
    }
    return AST_TYPE_NONE;
}

/**
 * @brief Vypise meno premennej spolu s jej unikatnym identifikatorom na stdout.
 * @param name Meno premennej.
 */
static void print_var_name(const char *name) {
    for (int i = var_stack_top - 1; i >= 0; i--) {
        if (strcmp(var_stack[i].name, name) == 0) {
            printf("LF@%s$%d", name, var_stack[i].id);
            return;
        }
    }
    printf("LF@%s", name);
}

/**
 * @brief Vygeneruje konverziu medzi dvoma typmi.
 * @param from Typ z ktoreho sa konvertuje.
 * @param to Typ na ktory sa konvertuje.
 * @return true pri uspechu, false pri chybe.
 */
static bool codegen_emit_conversion(AstType from, AstType to) {
    if (from == AST_TYPE_INT && to == AST_TYPE_DOUBLE) {
        return printf("INT2FLOATS\n") >= 0;
    }
    return true;
}

/**
 * @brief Najde parametre funkcie podla jej mena.
 * @param name Meno funkcie.
 * @return Ukazovatel na zoznam parametrov, alebo NULL ak funkcia nebola najdena.
 */
static const AstParam *codegen_find_params(const char *name) {
    if (current_program == NULL) {
        return NULL;
    }
    for (const AstFunc *f = current_program->functions; f != NULL; f = f->next) {
        if (strcmp(f->name, name) == 0) {
            return f->params;
        }
    }
    return NULL;
}

/**
 * @brief Vygeneruje volanie funkcie s danymi argumentami.
 * @param args Zoznam argumentov.
 * @param arg_list_count Pocet zoznamov argumentov. ze napr foo(0,1)(2) ma 2 zoznamy argumentov.
 * @param params Zoznam parametrov funkcie.
 * @param is_builtin_to_int Priznak, ci sa jedna o builtin funkciu na konverziu na integer.
 * @return true pri uspechu, false pri chybe.
 */
static bool codegen_emit_call_args(const AstExpr *args, int arg_list_count, const AstParam *params,
                                   bool is_builtin_to_int) {
    if (args == NULL) { // ak funkcia nema ziadne argumenty, tak sa nic nevygeneruje a vrati sa true
        return true;
    }
    int lists = (arg_list_count > 0)
                    ? arg_list_count
                    : 1; // nula je ak je to bez zatvoriek a vtedy cyklus prebehne aspon raz ako poistka
    const AstParam *param = params; // aktualny parameter, s ktorym sa paruje argument

    for (int list_idx = 0; list_idx < lists; list_idx++) {
        while (param != NULL && arg_list_count > 0 && param->list_index < list_idx) {
            param = param->next;
        }
        for (const AstExpr *arg = args; arg != NULL; arg = arg->next) {
            if (arg_list_count > 0 && arg->list_index != list_idx) {
                continue;
            }
            if (!codegen_emit_expression(arg)) { // argument sa vyhodnoti
                return false;
            }
            if (param != NULL &&
                (arg_list_count == 0 ||
                 param->list_index ==
                     list_idx)) { // ak je parameter definovany, tak sa skontroluje ci je potrebna konverzia
                if (!codegen_emit_conversion(arg->type, param->type)) {
                    return false;
                }
                param = param->next;
            } else if (is_builtin_to_int) {
                if (!codegen_emit_conversion(arg->type, AST_TYPE_DOUBLE)) {
                    return false;
                }
            }
        }
    }
    return true;
}

/**
 * @brief Inicializuje generovanie kodu.
 * @param main_function_name Meno hlavnej funkcie.
 * @return true pri uspechu, false pri chybe.
 */
static bool codegen_init(const char *main_function_name) {
    if (main_function_name == NULL) {
        return false;
    }
    if (printf(".IFJcode26\nDEFVAR GF@$-tmp1\nDEFVAR GF@$-tmp2\nCALL $%s\nJUMP $$end_of_program\n",
               main_function_name) < 0) {
        return false;
    }
    return fflush(stdout) != EOF;
}

/**
 * @brief Ukonci generovanie kodu.
 * @return true pri uspechu, false pri chybe.
 */
static bool codegen_end(void) {
    if (printf("LABEL $$end_of_program\nEXIT int@0\n") < 0) // dva $ aby sa to nemylilo s nazvami funkcii
    {
        return false;
    }
    return fflush(stdout) != EOF;
}

/**
 * @brief Vygeneruje literal retezca, znamky ako medzera a backslash sa zmenia na ASCII kod v trojmiestnom
 * formate.
 * @param str Retazec.
 * @return true pri uspechu, false pri chybe.
 */
static bool codegen_emit_string_literal(const char *str) {
    for (const unsigned char *p = (const unsigned char *)str; *p != '\0'; p++) {
        if (*p <= 32 || *p == 35 || *p == 92) {
            if (printf("\\%03d", *p) < 0) {
                return false;
            }
        } else {
            if (putchar(*p) == EOF) {
                return false;
            }
        }
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre dany vyraz.
 * @param expr Ukazovatel na vyraz.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_expression(const AstExpr *expr) {
    if (expr == NULL) {
        return false;
    }

    switch (expr->kind) {
    case AST_EXPR_INT:
        return printf("PUSHS int@%d\n", expr->as.int_val) >= 0;
    case AST_EXPR_DOUBLE:
        return printf("PUSHS float@%a\n", expr->as.double_val) >= 0;
    case AST_EXPR_STRING:
        if (printf("PUSHS string@") < 0 || !codegen_emit_string_literal(expr->as.str_val)) {
            return false;
        }
        return printf("\n") >= 0;
    case AST_EXPR_UNIT: // literal ()
        return printf("PUSHS nil@nil\n") >= 0;
    case AST_EXPR_BOOL: // literal true alebo false
        return printf("PUSHS bool@%s\n", expr->as.bool_val ? "true" : "false") >= 0;
    case AST_EXPR_ID: // identifikator premennej
        if (printf("PUSHS ") < 0) {
            return false;
        }
        print_var_name(expr->as.name);
        return printf("\n") >= 0;
    case AST_EXPR_UNARY: // unarne plus a minus
        if (!codegen_emit_expression(expr->as.unary.operand)) {
            return false;
        }
        if (expr->as.unary.op == AST_OP_NOT) { // vyhodnoti boll operand na vrchu zasobinka a zneguje ho
            return printf("NOTS\n") >= 0;
        }
        if (expr->as.unary.op == AST_OP_POS) {
            return true;
        }
        if (expr->type == AST_TYPE_DOUBLE) {
            return printf("PUSHS float@-0x1p+0\nMULS\n") >= 0;
        }
        return printf("PUSHS int@-1\nMULS\n") >= 0;
    case AST_EXPR_BINARY: // binarne operacie napr. a + b, a < b, ...
    {
        const AstExpr *left = expr->as.binary.left;
        const AstExpr *right = expr->as.binary.right;

        if (expr->as.binary.op == AST_OP_AND) { // skratove vyhodnotenie && (BOOLTHEN)
            unsigned long id = label_counter++;
            if (!codegen_emit_expression(left)) {
                return false;
            }
            if (printf("PUSHS bool@false\nJUMPIFEQS $$and_false_%lu\n", id) < 0) {
                return false;
            }
            if (!codegen_emit_expression(right)) {
                return false;
            }
            return printf(
                       "JUMP $$and_end_%lu\nLABEL $$and_false_%lu\nPUSHS bool@false\nLABEL $$and_end_%lu\n",
                       id, id, id) >= 0;
        }

        if (expr->as.binary.op == AST_OP_OR) { // skratove vyhodnotenie ||
            unsigned long id = label_counter++;
            if (!codegen_emit_expression(left)) {
                return false;
            }
            if (printf("PUSHS bool@true\nJUMPIFEQS $$or_true_%lu\n", id) < 0) {
                return false;
            }
            if (!codegen_emit_expression(right)) {
                return false;
            }
            return (printf("JUMP $$or_end_%lu\nLABEL $$or_true_%lu\nPUSHS bool@true\nLABEL $$or_end_%lu\n",
                           id, id, id) >= 0);
        }

        bool is_comparison = expr->as.binary.op >= AST_OP_LT &&
                             expr->as.binary.op <= AST_OP_NEQ; // true ak ide o porovnanie, false inak
        bool promote_operands =
            is_comparison
                ? left->type != right->type
                : expr->type == AST_TYPE_DOUBLE; // true ak je potrebne konvertovat int na double, false inak

        if (!codegen_emit_expression(left)) {
            return false;
        }
        if (promote_operands && left->type == AST_TYPE_INT && printf("INT2FLOATS\n") < 0) {
            return false;
        }
        if (!codegen_emit_expression(right)) {
            return false;
        }
        if (promote_operands && right->type == AST_TYPE_INT && printf("INT2FLOATS\n") < 0) {
            return false;
        }

        switch (expr->as.binary.op) {
        case AST_OP_ADD:
            if (expr->type ==
                AST_TYPE_STRING) { // ak je typ string, tak sa pouzije CONCAT -spoji ich to ako v pythone
                return printf("POPS GF@$-tmp1\nPOPS GF@$-tmp2\nCONCAT GF@$-tmp1 GF@$-tmp2 GF@$-tmp1\nPUSHS "
                              "GF@$-tmp1\n") >= 0;
            }
            return printf("ADDS\n") >= 0;
        case AST_OP_SUB:
            return printf("SUBS\n") >= 0;
        case AST_OP_MUL:
            return printf("MULS\n") >= 0;
        case AST_OP_DIV:
            return printf(expr->type == AST_TYPE_INT ? "IDIVS\n" : "DIVS\n") >= 0;
        case AST_OP_LT:
            return printf("LTS\n") >= 0;
        case AST_OP_LTE:
            return printf("GTS\nNOTS\n") >= 0;
        case AST_OP_GT:
            return printf("GTS\n") >= 0;
        case AST_OP_GTE:
            return printf("LTS\nNOTS\n") >= 0;
        case AST_OP_EQ:
            return printf("EQS\n") >= 0;
        case AST_OP_NEQ:
            return printf("EQS\nNOTS\n") >= 0;
        default:
            return false;
        }
    }
    case AST_EXPR_CALL: { // volanie funkcie
        const AstParam *param = codegen_find_params(
            expr->as.call
                .name); // ziska parametre funkcie podla jej mena, aby vedel, ake typy sa maju konvertovat
        bool is_builtin_to_int =
            (param == NULL && strcmp(expr->as.call.name, "toInt") ==
                                  0); // true ak ide o volanie vstavanej funkcie toInt, false inak
        if (!codegen_emit_call_args(expr->as.call.args, expr->as.call.arg_list_count, param,
                                    is_builtin_to_int)) {
            return false;
        }
        return printf("CALL $%s\n", expr->as.call.name) >= 0;
    }

    case AST_EXPR_IF: { // vyhodnoti podmienku, ak je true, tak sa vykona then_block, inak else_block
        unsigned long id = label_counter++;
        if (!codegen_emit_expression(expr->as.if_expr.cond)) {
            return false;
        }
        if (printf("PUSHS bool@false\nJUMPIFEQS $$expr_else_%lu\n", id) < 0) {
            return false;
        }
        if (expr->as.if_expr.then_block != NULL) {
            int saved_then = var_stack_top;
            bool ok_then = codegen_generate_statement_list(expr->as.if_expr.then_block, true, expr->type);
            var_stack_top = saved_then;
            if (!ok_then) {
                return false;
            }
        } else if (printf("PUSHS nil@nil\n") < 0) {
            return false;
        }

        if (printf("JUMP $$expr_if_end_%lu\nLABEL $$expr_else_%lu\n", id, id) < 0) {
            return false;
        }
        if (expr->as.if_expr.else_block != NULL) {
            int saved_else = var_stack_top;
            bool ok_else = codegen_generate_statement_list(expr->as.if_expr.else_block, true, expr->type);
            var_stack_top = saved_else;
            if (!ok_else) {
                return false;
            }
        } else if (printf("PUSHS nil@nil\n") < 0) {
            return false;
        }
        return printf("LABEL $$expr_if_end_%lu\n", id) >= 0;
    }

    case AST_EXPR_MEMBER: { // volanie metody na objekte, napr. obj.method(args)
        const AstExpr *obj = expr->as.member.object;
        const char *member = expr->as.member.member_name;
        const AstExpr *args = expr->as.member.args;
        int arg_lists = expr->as.member.arg_list_count;

        if (!codegen_emit_expression(obj)) {
            return false;
        }
        if (current_program != NULL) {
            for (const AstExtension *ext = current_program->extensions; ext != NULL; ext = ext->next) {
                if (ext->receiver != NULL && ext->receiver->type == obj->type) {
                    for (const AstFunc *method = ext->methods; method != NULL; method = method->next) {
                        if (strcmp(method->name, member) == 0) {
                            if (!codegen_emit_call_args(args, arg_lists, method->params, false)) {
                                return false;
                            }
                            return printf("CALL $%s$%s\n", codegen_type_name(ext->receiver->type),
                                          method->name) >= 0;
                        }
                    }
                }
            }
        }

        if (arg_lists == 0) {
            if (strcmp(member, "toString") == 0) {
                return printf("CALL $toStr\n") >= 0;
            }
            if (obj->type == AST_TYPE_DOUBLE && strcmp(member, "toInt") == 0) {
                return printf("CALL $toInt\n") >= 0;
            }
            if (obj->type == AST_TYPE_DOUBLE && strcmp(member, "floor") == 0) {
                return printf("CALL $$floor\n") >= 0;
            }
            if (obj->type == AST_TYPE_STRING && strcmp(member, "length") == 0) {
                return printf("CALL $strLength\n") >= 0;
            }
            return false;
        }
        if (arg_lists == 1) {
            for (const AstExpr *arg = args; arg != NULL; arg = arg->next) {
                if (!codegen_emit_expression(arg)) {
                    return false;
                }
            }
            if (obj->type == AST_TYPE_STRING && strcmp(member, "subStr") == 0) {
                return printf("CALL $subStr\n") >= 0;
            }
            if (obj->type == AST_TYPE_STRING && strcmp(member, "ord") == 0) {
                return printf("CALL $ord\n") >= 0;
            }
        }
        return false;
    }
    case AST_EXPR_INTERP: { // vyhodnoti interpolacny retazec, napr. "Hello {name}, you have {count} new
                            // messages."
        if (printf("PUSHS string@\n") < 0) {
            return false;
        }
        for (const AstExpr *part = expr->as.interp_parts; part != NULL; part = part->next) {
            if (!codegen_emit_expression(part)) {
                return false;
            }
            if (part->type != AST_TYPE_STRING) {
                if (printf("CALL $toStr\n") < 0) {
                    return false;
                }
            }
            if (printf("POPS GF@$-tmp1\nPOPS GF@$-tmp2\nCONCAT GF@$-tmp1 GF@$-tmp2 GF@$-tmp1\nPUSHS "
                       "GF@$-tmp1\n") < 0) {
                return false;
            }
        }
        return true;
    }

    default:
        return false;
    }
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavane funkcie.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtin_print(void) {
    if (printf("LABEL $print\nCREATEFRAME\nPUSHFRAME\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@val\nDEFVAR LF@type\n") < 0) {
        return false;
    }
    if (printf("POPS LF@val\n") < 0) {
        return false;
    }
    if (printf("TYPE LF@type LF@val\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$print_nil LF@type string@nil\n") < 0) {
        return false;
    }
    if (printf("WRITE LF@val\nJUMP $$print_end\n") < 0) {
        return false;
    }
    if (printf("LABEL $$print_nil\nWRITE string@()\n") < 0) {
        return false;
    }
    if (printf("LABEL $$print_end\nPUSHS nil@nil\nPOPFRAME\nRETURN\n") < 0) {
        return false;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavane funkcie readInt.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtin_readInt(void) {
    if (printf("LABEL $readInt\nCREATEFRAME\nPUSHFRAME\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@val\nDEFVAR LF@type\n") < 0) {
        return false;
    }
    if (printf("READ LF@val int\n") < 0) {
        return false;
    }
    if (printf("TYPE LF@type LF@val\n") < 0) {
        return false;
    }
    if (printf("JUMPIFNEQ $$readInt_ok LF@type string@nil\n") < 0) {
        return false;
    }
    if (printf("MOVE LF@val int@0\n") < 0) {
        return false;
    }
    if (printf("LABEL $$readInt_ok\nPUSHS LF@val\nPOPFRAME\nRETURN\n") < 0) {
        return false;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavane funkcie strLength.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtin_strLength(void) {
    if (printf("LABEL $strLength\nCREATEFRAME\nPUSHFRAME\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@str\nDEFVAR LF@len\n") < 0) {
        return false;
    }
    if (printf("POPS LF@str\n") < 0) {
        return false;
    }
    if (printf("STRLEN LF@len LF@str\n") < 0) {
        return false;
    }
    if (printf("PUSHS LF@len\n") < 0) {
        return false;
    }
    if (printf("POPFRAME\nRETURN\n") < 0) {
        return false;
    }

    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavane funkcie readDouble.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtin_readDouble(void) {
    if (printf("LABEL $readDouble\nCREATEFRAME\nPUSHFRAME\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@val\nDEFVAR LF@type\n") < 0) {
        return false;
    }
    if (printf("READ LF@val float\n") < 0) {
        return false;
    }
    if (printf("TYPE LF@type LF@val\n") < 0) {
        return false;
    }
    if (printf("JUMPIFNEQ $$readDouble_ok LF@type string@nil\n") < 0) {
        return false;
    }
    if (printf("MOVE LF@val float@0x0p+0\n") < 0) {
        return false;
    }
    if (printf("LABEL $$readDouble_ok\nPUSHS LF@val\nPOPFRAME\nRETURN\n") < 0) {
        return false;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavane funkcie readLine.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtin_readLine(void) {
    if (printf("LABEL $readLine\nCREATEFRAME\nPUSHFRAME\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@val\nDEFVAR LF@type\n") < 0) {
        return false;
    }
    if (printf("READ LF@val string\n") < 0) {
        return false;
    }
    if (printf("TYPE LF@type LF@val\n") < 0) {
        return false;
    }
    if (printf("JUMPIFNEQ $$readLine_ok LF@type string@nil\n") < 0) {
        return false;
    }
    if (printf("MOVE LF@val string@\n") < 0) {
        return false;
    }
    if (printf("LABEL $$readLine_ok\nPUSHS LF@val\nPOPFRAME\nRETURN\n") < 0) {
        return false;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavane funkcie toInt.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtin_toInt(void) {
    if (printf("LABEL $toInt\nCREATEFRAME\nPUSHFRAME\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@val\nDEFVAR LF@res\n") < 0) {
        return false;
    }
    if (printf("POPS LF@val\n") < 0) {
        return false;
    }
    if (printf("FLOAT2INT LF@res LF@val\n") < 0) {
        return false;
    }
    if (printf("PUSHS LF@res\n") < 0) {
        return false;
    }
    if (printf("POPFRAME\nRETURN\n") < 0) {
        return false;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavane funkcie toStr.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtin_toStr(void) {
    if (printf("LABEL $toStr\nCREATEFRAME\nPUSHFRAME\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@val\nDEFVAR LF@type\nDEFVAR LF@str\n") < 0) {
        return false;
    }
    if (printf("POPS LF@val\n") < 0) {
        return false;
    }
    if (printf("TYPE LF@type LF@val\n") < 0) // do type sa ulozi typ premennej(int/float/str/nil)
    {
        return false;
    }
    if (printf("JUMPIFEQ $$intToStr LF@type string@int\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$isStr LF@type string@string\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$strNil LF@type string@nil\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$boolToStr LF@type string@bool\n") < 0) {
        return false;
    }
    if (printf("FLOAT2STR LF@str LF@val\n") < 0) {
        return false;
    }
    if (printf("JUMP $$toStr_end\n") < 0) {
        return false;
    }
    if (printf("LABEL $$intToStr\n") < 0) {
        return false;
    }
    if (printf("INT2STR LF@str LF@val\n") < 0) {
        return false;
    }
    if (printf("JUMP $$toStr_end\n") < 0) {
        return false;
    }
    if (printf("LABEL $$isStr\n") < 0) {
        return false;
    }
    if (printf("MOVE LF@str LF@val\n") < 0) {
        return false;
    }
    if (printf("JUMP $$toStr_end\n") < 0) {
        return false;
    }
    if (printf("LABEL $$strNil\n") < 0) {
        return false;
    }
    if (printf("MOVE LF@str string@()\n") < 0) {
        return false;
    }
    if (printf("JUMP $$toStr_end\n") < 0) {
        return false;
    }
    if (printf("LABEL $$boolToStr\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$boolTrue LF@val bool@true\n") < 0) {
        return false;
    }
    if (printf("MOVE LF@str string@false\nJUMP $$toStr_end\n") < 0) {
        return false;
    }
    if (printf("LABEL $$boolTrue\nMOVE LF@str string@true\n") < 0)
        return false;

    if (printf("LABEL $$toStr_end\n") < 0) {
        return false;
    }
    if (printf("PUSHS LF@str\nPOPFRAME\nRETURN\n") < 0) {
        return false;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavane funkcie subStr.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtin_subStr(void) {
    if (printf("LABEL $subStr\nCREATEFRAME\nPUSHFRAME\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@end\nDEFVAR LF@start\nDEFVAR LF@val\n") < 0) {
        return false;
    }
    if (printf("POPS LF@end\nPOPS LF@start\nPOPS LF@val\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@len\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@res\nMOVE LF@res string@\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@cnt\nMOVE LF@cnt LF@start\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@char\nDEFVAR LF@tmpBool\n") < 0) {
        return false;
    }
    if (printf("LT LF@tmpBool LF@start int@0\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$subStr_end LF@tmpBool bool@true\n") < 0) {
        return false;
    }
    if (printf("LT LF@tmpBool LF@end int@0\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$subStr_end LF@tmpBool bool@true\n") < 0) {
        return false;
    }
    if (printf("GT LF@tmpBool LF@start LF@end\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$subStr_end LF@tmpBool bool@true\n") < 0) {
        return false;
    }
    if (printf("STRLEN LF@len LF@val\n") < 0) {
        return false;
    }
    if (printf("GT LF@tmpBool LF@start LF@len\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$subStr_end LF@start LF@len\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$subStr_end LF@tmpBool bool@true\n") < 0) {
        return false;
    }

    if (printf("GT LF@tmpBool LF@end LF@len\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$subStr_end LF@tmpBool bool@true\n") < 0) {
        return false;
    }
    if (printf("LABEL $$subStr_loop\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$subStr_endOK LF@cnt LF@end\n") < 0) {
        return false;
    }
    if (printf("GETCHAR LF@char LF@val LF@cnt\n") < 0) {
        return false;
    }
    if (printf("CONCAT LF@res LF@res LF@char\n") < 0) {
        return false;
    }
    if (printf("ADD LF@cnt LF@cnt int@1\n") < 0) {
        return false;
    }
    if (printf("JUMP $$subStr_loop\n") < 0) {
        return false;
    }
    if (printf("LABEL $$subStr_end\nEXIT int@40\n") < 0) {
        return false;
    }
    if (printf("LABEL $$subStr_endOK\nPUSHS LF@res\nPOPFRAME\nRETURN\n") < 0) {
        return false;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavane funkcie ord.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtin_ord(void) {
    if (printf("LABEL $ord\nCREATEFRAME\nPUSHFRAME\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@val\nDEFVAR LF@idx\nDEFVAR LF@res\nDEFVAR LF@len\nDEFVAR LF@tmpBool\n") < 0) {
        return false;
    }
    if (printf("POPS LF@idx\nPOPS LF@val\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$ord_error LF@val string@\n") < 0) {
        return false;
    }
    if (printf("STRLEN LF@len LF@val\n") < 0) {
        return false;
    }
    if (printf("GT LF@tmpBool LF@idx LF@len\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$ord_error LF@tmpBool bool@true\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$ord_error LF@idx LF@len\n") < 0) {
        return false;
    }
    if (printf("LT LF@tmpBool LF@idx int@0\n") < 0) {
        return false;
    }
    if (printf("JUMPIFEQ $$ord_error LF@tmpBool bool@true\n") < 0) {
        return false;
    }
    if (printf("STRI2INT LF@res LF@val LF@idx\n") < 0) {
        return false;
    }
    if (printf("JUMP $$ord_end\n") < 0) {
        return false;
    }
    if (printf("LABEL $$ord_error\nMOVE LF@res int@-1\n") < 0) {
        return false;
    }
    if (printf("LABEL $$ord_end\n") < 0) {
        return false;
    }
    if (printf("PUSHS LF@res\nPOPFRAME\nRETURN\n") < 0) {
        return false;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavane funkcie chr.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtin_chr(void) {
    if (printf("LABEL $chr\nCREATEFRAME\nPUSHFRAME\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@idx\nDEFVAR LF@res\n") < 0) {
        return false;
    }
    if (printf("POPS LF@idx\n") < 0) {
        return false;
    }
    if (printf("INT2CHAR LF@res LF@idx\n") < 0) {
        return false;
    }
    if (printf("PUSHS LF@res\nPOPFRAME\nRETURN\n") < 0) {
        return false;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavanu funkciu readBoolean.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtin_readBoolean(void) {
    if (printf("LABEL $readBoolean\nCREATEFRAME\nPUSHFRAME\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@val\n\nDEFVAR LF@type\n") < 0) {
        return false;
    }
    if (printf("READ LF@val bool\n") < 0) {
        return false;
    }
    if (printf("TYPE LF@type LF@val\n") < 0) {
        return false;
    }
    if (printf("JUMPIFNEQ $$readBoolean_ok LF@type string@nil\n") < 0) {
        return false;
    }
    if (printf("MOVE LF@val bool@false\n") < 0) {
        return false;
    }
    if (printf("LABEL $$readBoolean_ok\nPUSHS LF@val\nPOPFRAME\nRETURN\n") < 0) {
        return false;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavanu funkciu floor, ktora zaokruhli double cislo nadol na najblizsi
 * int.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtin_floor(void) {
    if (printf("LABEL $$floor\nCREATEFRAME\nPUSHFRAME\n") < 0) {
        return false;
    }
    if (printf("DEFVAR LF@val\nDEFVAR LF@tmpInt\nDEFVAR LF@res\nDEFVAR LF@isGt\n") < 0) {
        return false;
    }
    if (printf("POPS LF@val\n") < 0) {
        return false;
    }
    if (printf("FLOAT2INT LF@tmpInt LF@val\nINT2FLOAT LF@res LF@tmpInt\n") < 0) {
        return false;
    }
    if (printf("GT LF@isGt LF@res LF@val\n") < 0) {
        return false;
    }
    if (printf("JUMPIFNEQ $$floor_ok LF@isGt bool@true\n") < 0) {
        return false;
    }
    if (printf("SUB LF@res LF@res float@0x1p+0\n") < 0) {
        return false;
    }
    if (printf("LABEL $$floor_ok\nPUSHS LF@res\nPOPFRAME\nRETURN\n") < 0) {
        return false;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre vstavane funkcie.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_builtins(void) {
    if (!codegen_emit_builtin_print()) {
        return false;
    }
    if (!codegen_emit_builtin_readInt()) {
        return false;
    }
    if (!codegen_emit_builtin_strLength()) {
        return false;
    }
    if (!codegen_emit_builtin_chr()) {
        return false;
    }
    if (!codegen_emit_builtin_ord()) {
        return false;
    }
    if (!codegen_emit_builtin_readDouble()) {
        return false;
    }
    if (!codegen_emit_builtin_readLine()) {
        return false;
    }
    if (!codegen_emit_builtin_subStr()) {
        return false;
    }
    if (!codegen_emit_builtin_toInt()) {
        return false;
    }
    if (!codegen_emit_builtin_toStr()) {
        return false;
    }
    if (!codegen_emit_builtin_readBoolean()) {
        return false;
    }
    if (!codegen_emit_builtin_floor()) {
        return false;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre zoznam prikazov, ktore sa maju vykonat v poradi, a to aj rekurzivne pre
 * vnoreny blok prikazov.
 * @param stmt Prvy prikaz zoznamu.
 * @param isTail Priznak, ci ide o posledny prikaz tela, ktoreho hodnota zostava na zasobniku ako navratova
 * hodnota.
 * @param expected_type Ocakavany typ vysledku (kvoli konverzii Int na Double).
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_generate_statement_list(const AstStmt *stmt, bool isTail, AstType expected_type) {
    for (const AstStmt *curr = stmt; curr != NULL; curr = curr->next) {
        bool stmt_is_tail =
            isTail && (curr->next == NULL); // hovori ze prikaz je na konci lebo v IFJ26 netreba return
        if (!codegen_generate_statement(
                curr, stmt_is_tail, expected_type)) { // ak sa nepodari vygenerovat prikaz tak sa vrati false
            return false;
        }
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre jeden prikaz.
 * @param stmt Prikaz, ktory sa ma vygenerovat.
 * @param isTail Priznak, ci ide o posledny prikaz tela, ktoreho hodnota zostava na zasobniku ako navratova
 * hodnota.
 * @param expected_type Ocakavany typ vysledku (kvoli konverzii Int na Double).
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_generate_statement(const AstStmt *stmt, bool isTail, AstType expected_type) {
    if (stmt == NULL) {
        return true;
    }

    switch (stmt->kind) {
    case AST_STMT_ASSIGN: // ak ide o priradenie, tak sa vygeneruje vyraz a ulozi sa do premennej
        if (!codegen_emit_expression(stmt->as.assign.value)) {
            return false;
        }
        if (!codegen_emit_conversion(stmt->as.assign.value->type, lookup_var_type(stmt->as.assign.name))) {
            return false;
        }
        if (printf("POPS ") < 0) {
            return false;
        }
        print_var_name(stmt->as.assign.name);
        if (printf("\n") < 0) {
            return false;
        }
        return !isTail || printf("PUSHS nil@nil\n") >= 0;

    case AST_STMT_VARDEF: // ak ide o definiciu premennej, tak sa vygeneruje vyraz a ulozi sa do premennej
        if (stmt->as.var_def.init != NULL) {
            const AstExpr *init = stmt->as.var_def.init;
            if (!codegen_emit_expression(init)) {
                return false;
            }
            AstType declared = stmt->as.var_def.type;
            if (!codegen_emit_conversion(init->type, declared)) {
                return false;
            }
            AstType var_type = (declared != AST_TYPE_NONE) ? declared : init->type;
            int id = register_local_var(stmt->as.var_def.name, var_type);
            if (id < 0) {
                return false;
            }
            if (printf("POPS LF@%s$%d\n", stmt->as.var_def.name, id) < 0) {
                return false;
            }
        } else {
            int id = register_local_var(stmt->as.var_def.name, stmt->as.var_def.type);
            if (id < 0) {
                return false;
            }
            if (printf("MOVE LF@%s$%d nil@nil\n", stmt->as.var_def.name, id) < 0) {
                return false;
            }
        }
        return !isTail || printf("PUSHS nil@nil\n") >= 0;

    case AST_STMT_RETURN: // ak ide o return, tak sa vygeneruje vyraz a ulozi sa do premennej
        if (stmt->as.ret.value != NULL) {
            if (!codegen_emit_expression(stmt->as.ret.value)) {
                return false;
            }
            if (current_function_is_unit) {
                return printf("POPS GF@$-tmp1\nPUSHS nil@nil\nPOPFRAME\nRETURN\n") >= 0;
            }
            if (!codegen_emit_conversion(stmt->as.ret.value->type, current_function_ret_type)) {
                return false;
            }
            return printf("POPFRAME\nRETURN\n") >= 0;
        }
        return printf("PUSHS nil@nil\nPOPFRAME\nRETURN\n") >= 0;

    case AST_STMT_EXPR: // ak ide o vyraz, tak sa vygeneruje vyraz a ulozi sa do premennej
        if (!codegen_emit_expression(stmt->as.expr)) {
            return false;
        }
        if (!isTail) {
            return printf("POPS GF@$-tmp1\n") >= 0;
        }
        return codegen_emit_conversion(stmt->as.expr->type, expected_type);

        /*
         * Generovanie navesti pre vetvenie a cykly bolo implementovane samostatne;
         * AI bolo vyuzite iba pri uprave formatu internych navesti (pouzitie prefixu $$)
         * na zabranenie kolizii s nazvami pouzivatelskych a vstavanych funkcii.
         * Model: Gemini - Flash
         * Pouzity prompt: "Ako upravit pomenovanie internych navesti pre if a while v IFJcode26,
         * aby nekolidovali s nazvami funkcii?"
         */

    case AST_STMT_IF: { // ak ide o if, tak sa vygeneruje podmienka a potom sa vygeneruje telo if a else
        unsigned long id = label_counter++; // vytvara id pre kazdy if
        if (!codegen_emit_expression(
                stmt->as.if_stmt.cond)) { // skontroluje platnost podmienky a na stack da true/false
            return false;
        }
        // da na stack false a ak su 2 false na stacku tak skoci
        if (printf("PUSHS bool@false\nJUMPIFEQS $$else_%lu\n", id) < 0) {
            return false;
        }
        if (stmt->as.if_stmt.then_block != NULL) {
            int saved = var_stack_top;
            bool ok = codegen_generate_statement_list(stmt->as.if_stmt.then_block, isTail, expected_type);
            var_stack_top = saved;
            if (!ok) {
                return false;
            }
        } else if (isTail) {
            if (printf("PUSHS nil@nil\n") < 0) {
                return false;
            }
        }
        if (printf("JUMP $$if_end_%lu\nLABEL $$else_%lu\n", id, id) < 0) {
            return false;
        }
        if (stmt->as.if_stmt.else_block != NULL) { // ak else neni NULL vygeneruje sa
            int saved_else = var_stack_top;
            bool ok_else =
                codegen_generate_statement_list(stmt->as.if_stmt.else_block, isTail, expected_type);
            var_stack_top = saved_else;
            if (!ok_else) {
                return false;
            }
        } else if (isTail) {
            if (printf("PUSHS nil@nil\n") < 0) {
                return false;
            }
        }
        if (printf("LABEL $$if_end_%lu\n", id) < 0) {
            return false;
        }
        return true;
    }

    /*
     * Generovanie navesti pre vetvenie a cykly bolo implementovane samostatne;
     * AI bolo vyuzite iba pri uprave formatu internych navesti (pouzitie prefixu $$)
     * na zabranenie kolizii s nazvami pouzivatelskych a vstavanych funkcii.
     * Model: Gemini - Flash
     * Pouzity prompt: "Ako upravit pomenovanie internych navesti pre if a while v IFJcode26,
     * aby nekolidovali s nazvami funkcii?"
     */
    case AST_STMT_WHILE: { // ak ide o while, tak sa vygeneruje podmienka a potom sa vygeneruje telo while
        unsigned long id = label_counter++; // vytvara id pre kazdy while
        if (printf("LABEL $$while_start_%lu\n", id) < 0) {
            return false;
        }
        if (!codegen_emit_expression(stmt->as.while_stmt.cond)) { // skontroluje paltnost podmienky
            return false;
        }
        // da na stack false a ak su 2 false na stacku tak skoci
        if (printf("PUSHS bool@false\nJUMPIFEQS $$while_end_%lu\n", id) < 0) {
            return false;
        }
        int saved = var_stack_top;
        bool ok = codegen_generate_statement_list(stmt->as.while_stmt.body, false, AST_TYPE_NONE);
        var_stack_top = saved;
        if (!ok) {
            return false;
        }
        if (printf("JUMP $$while_start_%lu\n", id) < 0) { // skoci na zaciatok
            return false;
        }
        if (printf("LABEL $$while_end_%lu\n", id) < 0) { // oznacenie konca
            return false;
        }
        return !isTail || printf("PUSHS nil@nil\n") >= 0;
    }

    case AST_STMT_FOR: {
        unsigned long fid = for_id_counter++; // vytvara id pre kazdy for cyklus
        if (!codegen_emit_expression(stmt->as.for_stmt.start_expr)) {
            return false;
        }
        if (!codegen_emit_expression(stmt->as.for_stmt.end_expr)) {
            return false;
        }
        if (printf("POPS LF@$$for_end_%lu\n", fid) < 0) {
            return false;
        }
        if (stmt->as.for_stmt.step_expr != NULL) { // ak je definovany krok tak sa vygeneruje vyraz pre krok
            if (!codegen_emit_expression(stmt->as.for_stmt.step_expr)) {
                return false;
            }
            if (printf("POPS LF@$$for_step_%lu\n", fid) < 0) {
                return false;
            }
            // ak je krok 0 tak sa skonci program s chybou
            if (printf("JUMPIFNEQ $$for_step_ok_%lu LF@$$for_step_%lu int@0\nEXIT int@40\nLABEL "
                       "$$for_step_ok_%lu\n",
                       fid, fid, fid) < 0) {
                return false;
            }
        } else { // ak krok nie je definovany tak sa nastavi na 1
            if (printf("MOVE LF@$$for_step_%lu int@1\n", fid) < 0) {
                return false;
            }
        }
        int saved = var_stack_top; // ulozi sa stav zasobnika premennych pred generovanim for cyklu
        int var_id = register_local_var(stmt->as.for_stmt.var_name,
                                        AST_TYPE_INT); // zaregistruje sa lokalna premenna pre for cyklus
        if (var_id < 0) {
            return false;
        }
        if (printf("POPS LF@%s$%d\n", stmt->as.for_stmt.var_name, var_id) < 0) {
            return false;
        }

        if (printf("LABEL $$for_start_%lu\n", fid) < 0) {
            return false;
        }
        if (printf(
                "PUSHS LF@$$for_step_%lu\nPUSHS int@0\nLTS\nPUSHS bool@true\nJUMPIFEQS $$for_neg_cond_%lu\n",
                fid, fid) < 0) {
            return false;
        }
        if (printf("PUSHS LF@%s$%d\nPUSHS LF@$$for_end_%lu\n", stmt->as.for_stmt.var_name, var_id, fid) < 0) {
            return false;
        }
        if (stmt->as.for_stmt.is_inclusive) {
            if (printf("GTS\nPUSHS bool@true\nJUMPIFEQS $$for_end_lbl_%lu\n", fid) < 0) {
                return false;
            }
        } else {
            if (printf("LTS\nPUSHS bool@false\nJUMPIFEQS $$for_end_lbl_%lu\n", fid) < 0) {
                return false;
            }
        }
        if (printf("JUMP $$for_guards_%lu\n", fid) < 0) {
            return false;
        }
        if (printf("LABEL $$for_neg_cond_%lu\nPUSHS LF@%s$%d\nPUSHS LF@$$for_end_%lu\n", fid,
                   stmt->as.for_stmt.var_name, var_id, fid) < 0) {
            return false;
        }
        if (stmt->as.for_stmt.is_inclusive) {
            if (printf("LTS\nPUSHS bool@true\nJUMPIFEQS $$for_end_lbl_%lu\n", fid) < 0) {
                return false;
            }
        } else {
            if (printf("GTS\nPUSHS bool@false\nJUMPIFEQS $$for_end_lbl_%lu\n", fid) < 0) {
                return false;
            }
        }
        if (printf("LABEL $$for_guards_%lu\n", fid) < 0) {
            return false;
        }
        for (const AstExpr *g = stmt->as.for_stmt.guards; g != NULL;
             g = g->next) { // prejde sa cez vsetky guards a ak je jeden false tak sa skoci na dalsi cyklus
            if (!codegen_emit_expression(g)) {
                return false;
            }
            if (printf("PUSHS bool@false\nJUMPIFEQS $$for_next_%lu\n", fid) < 0) {
                return false;
            }
        }

        bool ok = codegen_generate_statement_list(stmt->as.for_stmt.body, false, AST_TYPE_NONE);
        var_stack_top = saved;
        if (!ok) {
            return false;
        }
        if (printf("LABEL $$for_next_%lu\nADD LF@%s$%d LF@%s$%d LF@$$for_step_%lu\nJUMP "
                   "$$for_start_%lu\nLABEL $$for_end_lbl_%lu\n",
                   fid, stmt->as.for_stmt.var_name, var_id, stmt->as.for_stmt.var_name, var_id, fid, fid,
                   fid) < 0) {
            return false;
        }
        return !isTail || printf("PUSHS nil@nil\n") >= 0;
    }
    default:
        return false;
    }
}

/**
 * @brief Vygeneruje IFJcode26 pre lokalne premenne v vyrazoch.
 * @param expr Vyraz, v ktorom sa vyhodnotuju lokalne premenne.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_locals_in_expr(const AstExpr *expr) {
    if (expr == NULL) {
        return true;
    }
    switch (expr->kind) {
    case AST_EXPR_UNARY:
        return codegen_emit_locals_in_expr(expr->as.unary.operand);
    case AST_EXPR_BINARY:
        return codegen_emit_locals_in_expr(expr->as.binary.left) &&
               codegen_emit_locals_in_expr(expr->as.binary.right);
    case AST_EXPR_CALL:
        for (const AstExpr *arg = expr->as.call.args; arg != NULL; arg = arg->next) {
            if (!codegen_emit_locals_in_expr(arg)) {
                return false;
            }
        }
        return true;
    case AST_EXPR_IF: // ak je to if tak sa rekurzivne zavola na podmienku, then a else
        return codegen_emit_locals_in_expr(expr->as.if_expr.cond) &&
               codegen_emit_locals(expr->as.if_expr.then_block) &&
               codegen_emit_locals(expr->as.if_expr.else_block);
    case AST_EXPR_MEMBER:
        if (!codegen_emit_locals_in_expr(expr->as.member.object)) {
            return false;
        }
        for (const AstExpr *arg = expr->as.member.args; arg != NULL; arg = arg->next) {
            if (!codegen_emit_locals_in_expr(arg)) {
                return false;
            }
        }
        return true;
    case AST_EXPR_INTERP:
        for (const AstExpr *part = expr->as.interp_parts; part != NULL; part = part->next) {
            if (!codegen_emit_locals_in_expr(part)) {
                return false;
            }
        }
        return true;
    default:
        return true;
    }
}

/**
 * @brief Vygeneruje IFJcode26 pre lokalne premenne.
 * @param stmt Zoznam prikazov, v ktorom sa hladaju definicie premennych.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_locals(const AstStmt *stmt) {
    for (const AstStmt *curr = stmt; curr != NULL; curr = curr->next) { // prejde cely list
        if (curr->kind == AST_STMT_VARDEF) { // ak je to definicia tak sa iba definuje
            if (!codegen_emit_locals_in_expr(curr->as.var_def.init)) {
                return false;
            }
            int id = register_local_var(curr->as.var_def.name, AST_TYPE_NONE);
            if (id < 0) {
                return false;
            }
            if (printf("DEFVAR LF@%s$%d\n", curr->as.var_def.name, id) < 0) {
                return false;
            }
        } else if (curr->kind == AST_STMT_ASSIGN) {
            if (!codegen_emit_locals_in_expr(curr->as.assign.value)) {
                return false;
            }
        } else if (curr->kind == AST_STMT_RETURN) {
            if (!codegen_emit_locals_in_expr(curr->as.ret.value)) {
                return false;
            }
        } else if (curr->kind == AST_STMT_EXPR) {
            if (!codegen_emit_locals_in_expr(curr->as.expr)) {
                return false;
            }
        } else if (curr->kind == AST_STMT_IF) { // ci ej to if
            if (!codegen_emit_locals_in_expr(curr->as.if_stmt.cond)) {
                return false;
            }
            if (!codegen_emit_locals(curr->as.if_stmt.then_block)) { // rekurzivne sa spravi co ma
                return false;
            }
            if (curr->as.if_stmt.else_block != NULL) { // ak sa zavola else a je tak sa aj to spravi
                if (!codegen_emit_locals(curr->as.if_stmt.else_block)) {
                    return false;
                }
            }
        } else if (curr->kind == AST_STMT_WHILE) {
            if (!codegen_emit_locals_in_expr(curr->as.while_stmt.cond)) {
                return false;
            }
            if (!codegen_emit_locals(curr->as.while_stmt.body)) { // rekurzivne volania tela while
                return false;
            }
        } else if (curr->kind == AST_STMT_FOR) {
            unsigned long fid = for_id_counter++;
            if (printf("DEFVAR LF@$$for_end_%lu\nDEFVAR LF@$$for_step_%lu\n", fid, fid) < 0) {
                return false;
            }
            if (!codegen_emit_locals_in_expr(curr->as.for_stmt.start_expr) ||
                !codegen_emit_locals_in_expr(curr->as.for_stmt.end_expr) ||
                !codegen_emit_locals_in_expr(curr->as.for_stmt.step_expr)) {
                return false;
            }
            int id = register_local_var(curr->as.for_stmt.var_name, AST_TYPE_INT);
            if (id < 0) {
                return false;
            }
            if (printf("DEFVAR LF@%s$%d\n", curr->as.for_stmt.var_name, id) < 0) {
                return false;
            }
            for (const AstExpr *g = curr->as.for_stmt.guards; g != NULL; g = g->next) {
                if (!codegen_emit_locals_in_expr(g)) {
                    return false;
                }
            }
            if (!codegen_emit_locals(curr->as.for_stmt.body)) {
                return false;
            }
        }
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre parametre v zozname.
 * @param param Zoznam parametrov.
 * @param target_list_idx Index cieloveho zoznamu parametrov.
 * @param filter_by_list Ak je false, berie vsetky parametre, ak je true, berie len tie, ktore su v cielovom
 * zozname.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_params_in_list(const AstParam *param, int target_list_idx, bool filter_by_list) {
    if (param == NULL) {
        return true;
    }
    // rekurzivne sa zavola na dalsi parameter, aby sa parametre generovali v opacnom poradi
    if (!codegen_emit_params_in_list(param->next, target_list_idx, filter_by_list)) {
        return false;
    }
    // ak je v cielovom zozname alebo sa nefiltruje, tak sa vygeneruje
    if (!filter_by_list || param->list_index == target_list_idx) {
        return printf("DEFVAR LF@%s\nPOPS LF@%s\n", param->name, param->name) >= 0;
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre parametre, ci uz vsetky alebo len z konkretnych zoznamov.
 * @param param Zoznam parametrov.
 * @param param_list_count pocet zoznamov parametrov.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_emit_params(const AstParam *param, int param_list_count) {
    if (param == NULL) {
        return true;
    }
    if (param_list_count <= 0) {
        return codegen_emit_params_in_list(param, 0, false);
    }
    for (int list_idx = param_list_count - 1; list_idx >= 0; list_idx--) {
        if (!codegen_emit_params_in_list(param, list_idx, true)) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre metodu rozsirenia: 5.pripocitaj(10)
 * @param receiver Prijimac metody.
 * @param method Metoda, ktora sa ma vygenerovat.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_generate_extension_method(const AstParam *receiver, const AstFunc *method) {
    if (receiver == NULL || method == NULL) { // reciever je obejekt pred bodkou a method je metoda za bodkou
        return false;
    }
    const char *type_str = codegen_type_name(receiver->type); // ziska sa nazov typu reiceivera
    if (printf("LABEL $%s$%s\nCREATEFRAME\nPUSHFRAME\n", type_str, method->name) < 0) {
        return false;
    }
    if (!codegen_emit_params(
            method->params,
            method->param_list_count)) { // parametre sa vyberu zo zasobnika do lokalnych premennych
        return false;
    }
    if (printf("DEFVAR LF@%s\nPOPS LF@%s\n", receiver->name, receiver->name) < 0) {
        return false;
    }
    var_next_id = 0;
    var_stack_top = 0;
    unsigned long for_base = for_id_counter;
    if (!codegen_emit_locals(method->body)) { // vygeneruje na zaciatok ramca vsetky DEFVAR
        return false;
    }
    current_function_params = method->params; // ulozi sa zoznam parametrov do globalnej premennej
    current_extension_receiver = receiver;    // ulozi sa prijimac metody do globalnej premennej
    current_function_is_unit =
        (method->ret_type == AST_TYPE_UNIT);      // ulozi sa do globalnej premennej ci je navratovy typ unit
    current_function_ret_type = method->ret_type; // ulozi sa do globalnej premennej navratovy typ metody
    var_stack_top = 0;
    var_next_id = 0;
    for_id_counter = for_base; // pocitadlo sa vracia na hodnotu rped prvym cyklom

    bool ok = true;

    if (method->body != NULL) { // ak telo metody nie je prazdne, tak sa vygeneruje zoznam prikazov
        ok = codegen_generate_statement_list(method->body, !current_function_is_unit,
                                             current_function_ret_type);
        if (ok) {
            if (current_function_is_unit) {
                ok = printf("PUSHS nil@nil\nPOPFRAME\nRETURN\n") >= 0;
            } else {
                ok = printf("POPFRAME\nRETURN\n") >= 0;
            }
        }

    } else {
        ok = printf("PUSHS nil@nil\nPOPFRAME\nRETURN\n") >= 0;
    }
    current_extension_receiver = NULL;
    return ok;
}

/**
 * @brief Vygeneruje IFJcode26 pre rozsirenie.
 * @param ext Rozsirenie, ktore sa ma vygenerovat.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_generate_extension(const AstExtension *ext) {
    if (ext == NULL) {
        return false;
    }
    if (ext->methods == NULL) {
        return true;
    }
    for (const AstFunc *method = ext->methods; method != NULL; method = method->next) {
        if (!codegen_generate_extension_method(ext->receiver, method)) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Vygeneruje IFJcode26 pre funkciu.
 * @param func Funkcia, ktora sa ma vygenerovat.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
static bool codegen_generate_function(const AstFunc *func) {
    if (func == NULL) {
        return false;
    }
    if (printf("LABEL $%s\nCREATEFRAME\nPUSHFRAME\n", func->name) < 0) {
        return false;
    }
    if (!codegen_emit_params(func->params, func->param_list_count)) {
        return false;
    }
    var_stack_top = 0;
    var_next_id = 0;
    unsigned long for_base = for_id_counter;
    if (!codegen_emit_locals(func->body)) {
        return false;
    }
    current_function_params = func->params;
    current_function_is_unit = (func->ret_type == AST_TYPE_UNIT);
    current_function_ret_type = func->ret_type;
    var_stack_top = 0;
    var_next_id = 0;
    for_id_counter = for_base;
    if (func->body != NULL) {
        if (!codegen_generate_statement_list(func->body, !current_function_is_unit,
                                             current_function_ret_type)) {
            return false;
        }
        if (current_function_is_unit) {
            return printf("PUSHS nil@nil\nPOPFRAME\nRETURN\n") >= 0;
        }
        return printf("POPFRAME\nRETURN\n") >= 0;
    }
    return printf("PUSHS nil@nil\nPOPFRAME\nRETURN\n") >= 0;
}

/**
 * @brief Vygeneruje IFJcode26 pre celkovy program.
 * @param program Ukazovatel na strukturu programu.
 * @return true pri uspechu, false pri chybe zapisu na stdout.
 */
bool codegen_generate(const AstProgram *program) {
    if (program == NULL) {
        return false;
    }
    current_program = program;
    const char *main_name = NULL;
    for (const AstFunc *curr = program->functions; curr != NULL;
         curr = curr->next) { // prejde cely list funkcii a najde hlavnu funkciu
        if (curr->is_main == true) {
            main_name = curr->name;
        }
    }
    if (!codegen_init(main_name)) { // vygeneruje hlavicku a main
        return false;
    }
    if (!codegen_emit_builtins()) { // vygeneruje vstavane funkcie
        return false;
    }
    for (const AstFunc *curr = program->functions; curr != NULL;
         curr = curr->next) { // prejde cely list funkcii a vygeneruje ich
        if (!codegen_generate_function(curr)) {
            return false;
        }
    }

    for (const AstExtension *ext = program->extensions; ext != NULL; ext = ext->next) {
        if (!codegen_generate_extension(ext)) {
            return false;
        }
    }
    if (!codegen_end()) { // vygeneruje koniec programu
        return false;
    }
    return true;
}