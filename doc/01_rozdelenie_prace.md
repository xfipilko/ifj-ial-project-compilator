<!-- Autor: Filip Bambura, Marek Lupták -->

# Rozdelenie práce

| Člen | Podiel na projekte |
| :--- | :--- |
| Marek Lupták | vedenie tímu, lexikálna analýza (`scanner`, `str`), precedenčná analýza výrazov (`expr_parser`), `error`, `main`, `Makefile`, testovací skript, spoluautor `ast` |
| Filip Bambura | spolu s vedúcim koordinácia tímu, LL gramatika, rekurzívny zostup (`parser`), návrh a implementácia AST (`ast`), end-to-end testy, šablóna dokumentácie |
| Dominik Tatarko | tabuľka symbolov (`hashtable`, `symtable`), sémantická analýza (`semantic`) |
| Aleš Gruber | generovanie cieľového kódu IFJcode26 (`codegen`) |

## Zdôvodnenie rozdelenia bodov

Body sú rozdelené nerovnomerne (30 %, 26 %, 21 %, 23 %). Marek Lupták ako vedúci viedol celý projekt: rozdeľoval úlohy, kontroloval a schvaľoval pull requesty, staral sa o infraštruktúru a odovzdanie. Filip Bambura sa na vedení tímu podieľal takmer v rovnakej miere. Obaja navyše implementovali rozsiahlejšie a náročnejšie časti prekladača: lexikálnu analýzu, obe časti syntaktickej analýzy a AST, ktorý tvorí rozhranie medzi všetkými modulmi. Dominik Tatarko a Aleš Gruber samostatne dokončili svoje moduly.
