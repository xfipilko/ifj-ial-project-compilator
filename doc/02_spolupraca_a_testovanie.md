<!-- Autor: Filip Bambura -->

# Spolupráca a vývoj

## Spolupráca a code review

* Kod sme verzovali na GitHube, kde sme sa snazili aby kazda mala uloha svlastnu vetvu s prefixom (`feature/`, `fix/`, `doc/`).

* Ako prve sme navrhli a zlucili rozhrania modulov (`ast.h`, `scanner.h`, `symtable.h` a dalsie v PR #1 az #4), aby mohol kazdy pracovat na svojej casti nezavisle.

* Zmeny do main isli vzdy cer PR metodou *squash and merge*, takze v `main ostal za kazdym PR jeden commit pre lepsiu prehladnost.

* Dohodli sme sa, ze kazdy PR pred zlucenim skontroluje a schvalia aspon dvaja dalsi sclenovia timu. Zaroven sme mali po celu dobu projektu zapnutu ochranu vetvy `main` na GitHube.

## Testovanie

Prikaz `make test` spusta script `tests/run_tests.sh`nad nad 71 testovacimi vstupmi v `tests/inputs` rozdelynimi podla ocakavenheho vysledku (`00_valid`, `01_lexical`, `02_syntax`, `03_semantic`, `04_codegen`, `05_expr`, `06_extensions`). S parametrom `--valgrind` (alebo premennou `VALGRIND=1`) prebenhnu tie iste testy cez nastroj `valgrind` pre kontrolu unikov pamate.

* Cely prekladac vratene behu vygenerovaneho kodu overuje **end-to-end** sada v `tests/e2e` (210 testov v 24 kategoriach pre zaklad jazyka, chybove stavy aj rozsirenia) spustana skriptom `tests/run_e2e.sh`. Pri chybovych testoch kontroluje navratovy kod prekladaca z hlavicky testu, pri bezhycnych spusti vygenerovany **IFJcode26** v interprete `ic26int` a porovna vystup s ocakavanym suborom `.output`.

* Samotny test `tests/ast_test.c` vytvori AST so vsetkymi typmi uzlov, vtpise ho a uvolni.

Na odhalenie chyb pred finalnym odovzdanim sme vyzuli obe pokusne odovzdania (20.11.26 a 25.11.26).

## Formátovanie kódu

* Kod formatuje nastrojom `clang-format` podla `.clang-export` v koreni repozitara (styl LLVM, odsadenie 4 medzery, najviac 110 znakov na riadok).

* Identifikatory a chybove hlasenia piseme po anglicky, komentare prevazne po slovensky a funkcie v suboroch dokumentujeme v style Doxygen (@brief, @param, @return).

* Projekt prekladam s prepinacmi `-Wall -Wextra -std=c11 -pedantic` s cielom prelozit ho bez varovani.

TODO
