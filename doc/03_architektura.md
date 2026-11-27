<!-- Autor: Aleš Gruber, Dominik Tatarko -->

# Architektúra prekladača

<<<<<<< HEAD
Prekladač jazyka IFJ26 je navrhnutý ako viacpriechodový konzolový filter. Číta zdrojový kód zo štandardného vstupu (`stdin`) a generuje cieľový medzikód IFJcode26 na štandardný výstup (`stdout`). Syntaktická analýza zostaví abstraktný syntaktický strom (AST), ktorý následne prechádza sémantická analýza a generátor kódu. Kód sa generuje až po úspešnej sémantickej kontrole celého programu, preto sa pri chybe na `stdout` nevypíše nič.
=======
`\begin{landscape}`{=latex}

![Bloková schéma prekladača](img/architektura.pdf){ width=100% }

`\end{landscape}`{=latex}
>>>>>>> origin/main

V prípade ľubovoľnej chyby počas prekladu sa vykonávanie okamžite preruší volaním funkcie `error_exit(ErrorCode)`. Tá vypíše chybové hlásenie na štandardný chybový výstup (`stderr`) a ukončí proces s príslušným návratovým kódom (1–7, 10, 99).



## 1. Priebeh prekladu

Celý proces prekladu riadi hlavný modul `main.c`, ktorý inicializuje vstupný skener a globálnu tabuľku symbolov (`SymTable`), postupne spúšťa jednotlivé fázy prekladu a na záver korektne uvoľní všetky alokované zdroje.

1. **Lexikálna analýza (scanner).** Načítava znaky zo `stdin` a pomocou dynamického reťazca (`DynamicString`) zostavuje lexémy. Tie odovzdáva ďalej vo forme štruktúry `Token`, ktorá obsahuje typ (`TokenType`), hodnotu (`TokenValue`), číslo riadku a príznak predchádzajúceho konca riadku (`newline_before`).

2. **Syntaktická analýza (parser a expr_parser).** Hlavný parser spracúva deklarácie funkcií, bloky a príkazy metódou rekurzívneho zostupu. Pri výskyte výrazu odovzdá ukazovateľ na aktuálny `Token*` výrazovému parseru. Ten pomocou precedenčnej syntaktickej analýzy vytvorí podstrom výrazu (`AstExpr*`) a vráti ho späť. Výsledkom tejto fázy je kompletný abstraktný syntaktický strom programu (`AstProgram*`).

3. **Sémantická analýza (semantic).** Prechádza strom `AstProgram*` a pomocou hierarchicky zreťazených tabuliek symbolov (`SymTable`), postavených nad hashovacou tabuľkou `Hash_Table`, overuje deklarácie, rozsahy platnosti premenných, modifikovateľnosť (`var`/`val`), počty parametrov a typovú kompatibilitu. Počas analýzy dopĺňa do uzlov výrazov (`AstExpr`) ich výsledné dátové typy (`AstType`).

4. **Generovanie cieľového kódu (codegen).** Prechádza sémanticky overený a otypovaný strom `AstProgram*` a generuje výsledné inštrukcie cieľového medzikódu IFJcode26 na `stdout`.

## 2. Údaje medzi fázami

| Od | Komu | Odovzdávané údaje |
| :--- | :--- | :--- |
| scanner | parser | `Token` (typ, hodnota, riadok, `newline_before`) |
| parser | expr_parser | ukazovateľ `Token*` |
| expr_parser | parser | podstrom výrazu `AstExpr*` |
| parser | semantic | strom programu `AstProgram*` |
| semantic | codegen | otypovaný strom `AstProgram*` |
| codegen | `stdout` | inštrukcie IFJcode26 |
| ktorákoľvek fáza | `error_exit` | `ErrorCode` |