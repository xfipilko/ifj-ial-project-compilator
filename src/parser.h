/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: parser.h
 * Autor: Bambura Filip xbambuf00
 */

#pragma once

#include "ast.h"

/**
 * Parses the whole program read by the scanner and builds its syntax tree.
 * Scanner must be initialized (scanner_init) before the call.
 * On a syntax error the compiler terminates through error_exit (code 2),
 * so a returned pointer is always a valid tree.
 * @return Root of the syntax tree (the caller frees it).
 */
AstProgram *parser_parse(void);