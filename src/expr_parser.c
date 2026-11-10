/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: expr_parser.c
 * Autor: Luptak Marek xluptam00
 */

#include "expr_parser.h"
#include <stddef.h>

AstExpr *parse_expression(Token *current_token) {
    (void)current_token;
    error_exit(ERR_INTERNAL, "parse_expression is not implemented yet");
    return NULL;
}
