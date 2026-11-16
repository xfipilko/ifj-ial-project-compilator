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
    // Inicializacia globalnej symbolickej tabulky
    SymTable *global_table = symtable_init();

    //==================================================
    // Kontrola, ci sa podarilo inicializovat globalnu symbolicku tabulku
    if (global_table == NULL) {
        ast_program_free(program);
        error_exit(ERR_INTERNAL, "Failed to initialize global symbol table");
    }
    // Kontrola, ci sa podarilo vytvorit AST programu
    int sem_result = semantic_analyze(program, global_table);
    if (sem_result != 0) {
        symtable_free(global_table);
        ast_program_free(program);
        error_exit(sem_result, "Semantic error detected");
    }
    //==================================================

    // TODO: Ked Ales doplni implementaciu codegen_generate
    // codegen_generate(program);

    // Uvolnenie pamate pre globalnu symbolicku tabulku a AST programu
    symtable_free(global_table);
    ast_program_free(program);

    return 0;
}
//====================================================================================================
