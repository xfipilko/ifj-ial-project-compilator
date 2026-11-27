/**
 * Projekt: Prekladac jazyka IFJ26
 * Subor: main.c
 * Autor: Luptak Marek xluptam00
 * Popis: Vstupny bod prekladaca - prepojenie skenera, parsera, semantiky a generatora kodu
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
 */

#include "codegen.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h"
#include "symtable.h"
#include <stdlib.h>

// Hlavna riadiaca funkcia prekladaca
//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
int main(void) {
    // Inicializacia skenera so stdin ako vstupnym suborom a registracia upratania
    scanner_init(stdin);
    atexit(scanner_free);

    // Syntakticka analyza a zostavenie AST programu
    AstProgram *program = parser_parse();

    // Inicializacia globalnej tabulky symbolov
    SymTable *global_table = symtable_init();

    //==================================================
    // Kontrola inicializacie globalnej tabulky symbolov
    if (global_table == NULL) {
        ast_program_free(program);
        error_exit(ERR_INTERNAL, "Failed to initialize global symbol table");
    }

    // Semanticka analyza AST programu
    int sem_result = semantic_analyze(program, global_table);
    if (sem_result != ERR_OK) {
        symtable_free(global_table);
        ast_program_free(program);
        error_exit((ErrorCode)sem_result, "Semantic error detected");
    }
    //==================================================

    // Generovanie cieloveho kodu IFJcode26 na stdout
    if (!codegen_generate(program)) {
        symtable_free(global_table);
        ast_program_free(program);
        error_exit(ERR_INTERNAL, "Code generation failed");
    }

    // Uvolnenie pamate globalnej tabulky symbolov a AST (buffery skenera uvolni atexit)
    symtable_free(global_table);
    ast_program_free(program);

    return ERR_OK;
}
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
