<!-- Autor: Filip Bambura -->

# Spolupráca a vývoj

## Spolupráca a code review

* Kód sme verzovali na GitHube, kde sme sa snažili, aby každá úloha mala vlastnú vetvu s prefixom (`feature/`, `fix/`, `docs/`).

* Ako prvé sme navrhli a zlúčili rozhrania modulov (`ast.h`, `scanner.h`, `symtable.h` a ďalšie v PR #1 až #4), aby mohol každý pracovať na svojej časti nezávisle.

* Zmeny do `main` išli vždy cez PR metódou *squash and merge*, takže v `main` ostal za každý PR jeden commit pre lepšiu prehľadnosť.

* Dohodli sme sa, že každý PR pred zlúčením skontrolujú a schvália aspoň dvaja ďalší členovia tímu. Zároveň sme mali po celú dobu projektu zapnutú ochranu vetvy `main` na GitHube.

## Testovanie

* Príkaz `make test` spúšťa skript `tests/run_tests.sh` nad 71 testovacími vstupmi v `tests/inputs` rozdelenými podľa očakávaného výsledku (`00_valid`, `01_lexical`, `02_syntax`, `03_semantic`, `04_codegen`, `05_expr`, `06_extensions`). S parametrom `--valgrind` (alebo premennou `VALGRIND=1`) prebehnú tie isté testy cez nástroj `valgrind` pre kontrolu únikov pamäte.

* Celý prekladač vrátane behu vygenerovaného kódu overuje **end-to-end** sada v `tests/e2e` (210 testov v 24 kategóriách pre základ jazyka, chybové stavy aj rozšírenia) spúšťaná skriptom `tests/run_e2e.sh`. Pri chybových testoch kontroluje návratový kód prekladača z hlavičky testu, pri bezchybných spustí vygenerovaný **IFJcode26** v interprete `ic26int` a porovná výstup s očakávaným súborom `.output`.

* Samotný test `tests/ast_test.c` vytvorí AST so všetkými typmi uzlov, vypíše ho a uvoľní.

* Na odhalenie chýb pred finálnym odovzdaním sme využili obe pokusné odovzdania (20. 11. 2026 a 25. 11. 2026).

## Formátovanie kódu

* Kód formátujeme nástrojom `clang-format` podľa `.clang-format` v koreni repozitára (štýl LLVM, odsadenie 4 medzery, najviac 110 znakov na riadok).

* Identifikátory a chybové hlásenia píšeme po anglicky, komentáre prevažne po slovensky a funkcie v súboroch dokumentujeme v štýle Doxygen (`@brief`, `@param`, `@return`).

* Projekt prekladáme s prepínačmi `-Wall -Wextra -std=c11 -pedantic` s cieľom preložiť ho bez varovaní.
