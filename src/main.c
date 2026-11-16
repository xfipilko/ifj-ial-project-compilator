/**
 * Projekt: Prekladač jazyka IFJ26
 * Súbor: main.c
 * Autor: Lupták Marek xluptam00
 */

#include "codegen.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h"
#include "symtable.h"

//====================================================================================================
int main(void) {
    // Inicializacia skenera s stdin ako vstupny subor
    scanner_init(stdin);
    // Inicializacia parsera
    AstProgram *program = parser_parse();
    if (program == NULL) {
        scanner_free();
        error_exit(ERR_INTERNAL, "Failed to parse program");
    }

    // Inicializacia globalnej symbolickej tabulky
    SymTable *global_table = symtable_init();

    //==================================================
    // Kontrola, ci sa podarilo inicializovat globalnu symbolicku tabulku
    if (global_table == NULL) {
        ast_program_free(program);
        scanner_free();
        error_exit(ERR_INTERNAL, "Failed to initialize global symbol table");
    }
    // Kontrola semanticka analyza AST programu
    int sem_result = semantic_analyze(program, global_table);
    if (sem_result != ERR_OK) {
        symtable_free(global_table);
        ast_program_free(program);
        scanner_free();
        error_exit((ErrorCode)sem_result, "Semantic error detected");
    }
    //==================================================

    // TODO: Ked Ales doplni implementaciu codegen_generate
    codegen_generate(program);

    // Uvolnenie pamate pre globalnu symbolicku tabulku, AST programu + buffery skenera
    symtable_free(global_table);
    ast_program_free(program);
    scanner_free();

    return ERR_OK;
}
//====================================================================================================
