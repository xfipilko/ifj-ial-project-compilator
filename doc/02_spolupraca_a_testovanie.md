<!-- Autor: Filip Bambura -->

# Spolupráca a vývoj

## Spolupráca a code review

* Kod sme verzovali na GitHube, kde sme sa snazili aby kazda mala uloha svlastnu vetvu s prefixom (`feature/`, `fix/`, `doc/`).

* Ako prve sme navrhli a zlucili rozhrania modulov (`ast.h`, `scanner.h`, `symtable.h` a dalsie v PR #1 az #4), aby mohol kazdy pracovat na svojej casti nezavisle.

* Zmeny do main isli vzdy cer PR metodou *squash and merge*, takze v `main ostal za kazdym PR jeden commit pre lepsiu prehladnost.

* Dohodli sme sa, ze kazdy PR pred zlucenim skontroluje a schvalia aspon dvaja dalsi sclenovia timu. Zaroven sme mali po celu dobu projektu zapnutu ochranu vetvy `main` na GitHube.

## Testovanie

Prikaz `make test` spusta script `tests/run_tests.sh`nad nad 71 testovacimi vstupmi v `tests/inputs` rozdelynimi podla ocakavenheho vysledku (`00_valid`, `01_lexical`, `02_syntax`, `03_semantic`, `04_codegen`, `05_expr`, `06_extensions`). S parametrom `--valgrind` (alebo premennou `VALGRIND=1`) prebenhnu tie iste testy cez nastroj `valgrind` pre kontrolu unikov pamate.



## Formátovanie kódu

TODO
