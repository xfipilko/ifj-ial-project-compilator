<!-- Autor: Filip Bambura -->

<!-- 
AI pomoc: Prepis autorského návrhu gramatiky a tabuľky do vizuálne upraveného Markdownu a oprava diakritiky.
Nástroj/Model: Gemini 3.8 Flash - Antigravity
Prompt: "Pozri si subory Temp/gramatika.md a Temp/tabulka.md a prepis subory to vizualne pekneho markdown, oprav diaktritiku a formatovanie, navrh nemen. V castiach oznacenych ako 'pouzi latex', pouzi na vykreslenie vyrazov inline latex. Zachovaj povodne sekcie. Na zaciatok dokumentu daj html komentar do ktoreho napises, ze si pomohol s formatovanim tabulky, ze bol pouzity model 3.8 flash a napises doslovny prepis tohoto promptu, v mojom prompte mas zakazane cokolvek menit. Mas zaroven zakaze menit akukolvek strukturu navrhu."
-->
# Syntaktická analýza a LL gramatika

## 1. Rozdelenie syntaktickej analýzy

Syntaktická analýza prekladača je rozdelená na dve spolupracujúce časti podľa charakteru spracovávaných konštrukcií:

* **Rekurzívny zostup (`parser`)** spracúva celkovú kostru programu: prolog, hlavičky a telá funkcií, odsadené bloky, definície premenných, priradenia a riadiace konštrukcie (`if`, `while`, `return`). Riadi sa LL gramatikou definovanou v tejto časti.
* **Precedenčná syntaktická analýza (`expr_parser`)** spracúva výrazy vrátane aritmetických a relačných operácií, zátvoriek a volaní funkcií. V LL gramatike vystupuje celý výraz ako jeden symbol `<expr>`, pri ktorom hlavný parser odovzdá riadenie výrazovému parseru.

Výrazový parser číta tokeny, kým tvoria platný výraz, a zastaví sa na prvom tokene, ktorý už do výrazu nepatrí (napr. `eol`, `;`, `then`, `do`, `)`). Tento ukončujúci token zostáva pripravený pre hlavný parser.

---

## 2. Spracovanie koncov riadkov a odsadenia

Jazyk IFJ26 je citlivý na odsadenie a konce riadkov. Aby zostala gramatika prehľadná, lexikálny analyzátor (`scanner`) prevádza zmeny odsadenia a konce logických riadkov na explicitné tokeny:

1. Každý neprázdny logický riadok je ukončený jedným tokenom `eol`. Prázdne riadky a riadkové komentáre scanner preskakuje.
2. Pri zväčšení odsadenia na novom riadku (kde syntax očakáva blok) vydá scanner po `eol` predošlého riadku token `indent` (`TOKEN_BLOCK_BEG`).
3. Pri zmenšení odsadenia vydá scanner po `eol` jeden token `dedent` (`TOKEN_BLOCK_END`) za každú uzatváranú úroveň bloku. Za tokenom `dedent` sa už ďalší `eol` nevydáva.
4. Na konci súboru vydá scanner posledný `eol`, uzavrie otvorené bloky tokenmi `dedent` a vráti koncový token `$` (`TOKEN_EOF`).
5. Vnútri okrúhlych zátvoriek `(` a `)` sa konce riadkov spracúvajú ako biele znaky, takže tokeny `eol`, `indent` ani `dedent` tam nevznikajú.

---

## 3. Terminálne symboly

V zápise gramatiky a v LL tabuľke používame pre čitateľnosť skrátené označenia terminálov. Tabuľka nižšie uvádza ich mapovanie na typy tokenov v implementácii (`TokenType` v `scanner.h`).

### 3.1 Terminály spracovávané priamo v LL gramatike

| Terminál | Typ tokenu (`TokenType`) | Význam |
| :---: | :--- | :--- |
| `$` | `TOKEN_EOF` | koniec vstupu |
| `eol` | `TOKEN_EOL` | koniec logického riadku |
| `indent` | `TOKEN_BLOCK_BEG` | začiatok odsadeného bloku |
| `dedent` | `TOKEN_BLOCK_END` | koniec odsadeného bloku |
| `id` | `TOKEN_IDENTIFIER` | identifikátor |
| `@main` | `TOKEN_AT_MAIN` | anotácia vstupnej funkcie `@main` |
| `import` | `TOKEN_KW_IMPORT` | kľúčové slovo `import` |
| `def` | `TOKEN_KW_DEF` | kľúčové slovo `def` |
| `val` | `TOKEN_KW_VAL` | kľúčové slovo `val` (nemodifikovateľná premenná) |
| `var` | `TOKEN_KW_VAR` | kľúčové slovo `var` (modifikovateľná premenná) |
| `return` | `TOKEN_KW_RETURN` | kľúčové slovo `return` |
| `if` | `TOKEN_KW_IF` | kľúčové slovo `if` |
| `then` | `TOKEN_KW_THEN` | kľúčové slovo `then` |
| `else` | `TOKEN_KW_ELSE` | kľúčové slovo `else` |
| `while` | `TOKEN_KW_WHILE` | kľúčové slovo `while` |
| `do` | `TOKEN_KW_DO` | kľúčové slovo `do` |
| `Int` | `TOKEN_KW_INT` | typ `Int` |
| `Double` | `TOKEN_KW_DOUBLE` | typ `Double` |
| `String` | `TOKEN_KW_STRING` | typ `String` |
| `Unit` | `TOKEN_KW_UNIT` | typ `Unit` |
| `=` | `TOKEN_ASSIGN` | znak priradenia / definície `=` |
| `(` | `TOKEN_LPAREN` | ľavá okrúhla zátvorka |
| `)` | `TOKEN_RPAREN` | pravá okrúhla zátvorka |
| `:` | `TOKEN_COLON` | dvojbodka pred typom |
| `,` | `TOKEN_COMMA` | čiarka |
| `;` | `TOKEN_SEMICOLON` | bodkočiarka (oddeľovač príkazov na riadku) |
| `.` | `TOKEN_DOT` | bodka (v prologu) |
| `*` | `TOKEN_MUL` | hviezdička (v prologu a vo výrazoch) |

### 3.2 Terminály na rozhraní s výrazovým parserom

Samotné operátory a literály vo vnútri výrazov spracúva precedenčná analýza. Pre hlavný parser sú dôležité tie terminály, ktorými môže začínať výraz (`First(<expr>)`):

| Terminál | Typ tokenu (`TokenType`) | Význam |
| :---: | :--- | :--- |
| `id` | `TOKEN_IDENTIFIER` | premenná alebo volanie funkcie |
| `int_lit` | `TOKEN_INT_LIT` | celočíselný literál |
| `double_lit` | `TOKEN_DOUBLE_LIT` | desatinný literál |
| `str_lit` | `TOKEN_STRING_LIT` | reťazcový literál |
| `(` | `TOKEN_LPAREN` | zátvorkový výraz alebo literál `()` |
| `-` | `TOKEN_MINUS` | unárne mínus |
| `+` | `TOKEN_PLUS` | unárne plus |

### 3.3 Terminály pre rozšírenia

* `Boolean` (`TOKEN_KW_BOOL`), `true`, `false`, `!` – pre rozšírenie `BOOLTHEN`.
* `extension` (`TOKEN_KW_EXTENS`) – pre rozšírenie `EXTKW`.
* `for` (`TOKEN_KW_FOR`), `<-` – pre rozšírenie `CONTROL`.

---

## 4. Pravidlá LL gramatiky (základné zadanie)

Začiatočným neterminálom gramatiky je `<program>`. Prázdny reťazec sa značí `ε`.

### 4.1 Program a definície funkcií

| Č. | Pravidlo | Sémantická akcia v parseri |
| :-: | :--- | :--- |
| 1 | `<program> → <prolog> <top_list>` | Vytvorí sa koreňový uzol `AstProgram`. Po spracovaní zoznamu funkcií sa očakáva koniec vstupu `$`. |
| 2 | `<prolog> → import id . * eol` | Overí sa, že názov identifikátora je `"ifj26"`, inak syntaktická chyba 2. |
| 3 | `<top_list> → <def> <top_list>` | Uzol funkcie `AstFunc` sa pripojí na koniec zoznamu funkcií programu. |
| 4 | `<top_list> → ε` | Koniec zoznamu funkcií na najvyššej úrovni. |
| 5 | `<def> → @main <opt_eol> def id ( <params> ) <ret_type> = <func_body>` | Vytvorí sa uzol `AstFunc` s príznakom `is_main = true`. |
| 6 | `<def> → def id ( <params> ) <ret_type> = <func_body>` | Vytvorí sa uzol `AstFunc` s príznakom `is_main = false`. |
| 7 | `<opt_eol> → eol` | Anotácia `@main` bola na samostatnom riadku pred `def`. |
| 8 | `<opt_eol> → ε` | Anotácia `@main` je na rovnakom riadku ako `def`. |

### 4.2 Parametre a dátové typy

| Č. | Pravidlo | Sémantická akcia v parseri |
| :-: | :--- | :--- |
| 9 | `<params> → <param> <params_next>` | Prvý parameter vytvorí začiatok zoznamu parametrov funkcie. |
| 10 | `<params> → ε` | Funkcia nemá žiadne parametre (`params = NULL`). |
| 11 | `<params_next> → , <param> <params_next>` | Ďalší parameter sa pripojí na koniec zoznamu. |
| 12 | `<params_next> → ε` | Koniec zoznamu parametrov. |
| 13 | `<param> → id : <type>` | Vytvorí sa uzol `AstParam` s menom a typom. |
| 14 | `<type> → Int` | Typ `AST_TYPE_INT`. |
| 15 | `<type> → Double` | Typ `AST_TYPE_DOUBLE`. |
| 16 | `<type> → String` | Typ `AST_TYPE_STRING`. |
| 17 | `<type> → Unit` | Typ `AST_TYPE_UNIT`. |
| 18 | `<ret_type> → : <type>` | Funkcia má explicitne uvedený návratový typ. |
| 19 | `<ret_type> → ε` | Návratový typ nie je uvedený (`AST_TYPE_NONE`). |

*Poznámka ku koncovej čiarke:* Špecifikácia (sekcia 1.2) povoľuje za posledným parametrom voliteľnú čiarku, ak pred uzatváracou zátvorkou `)` nasleduje koniec riadku. Táto situácia je ošetrená priamo v implementácii pri spracovaní tokenu `,`. Vnútri zátvoriek však scanner koniec riadku nevydáva (sekcia 2, bod 5), preto súčasná implementácia prijme koncovú čiarku pred `)` vždy. Prísnejšia kontrola vyžaduje, aby scanner pri tokene oznámil, či mu predchádzal koniec riadku.

### 4.3 Telo funkcie a bloky príkazov

| Č. | Pravidlo | Sémantická akcia v parseri |
| :-: | :--- | :--- |
| 20 | `<func_body> → eol <block>` | Viacriadkové telo funkcie tvorené odsadeným blokom. |
| 21 | `<func_body> → <expr> eol` | Jednoriadkové telo funkcie tvorené jedným výrazovým príkazom `AST_STMT_EXPR`. |
| 22 | `<block> → indent <stmt_line> <stmt_lines> dedent` | Blok príkazov (musí obsahovať aspoň jeden príkaz). |
| 23 | `<stmt_lines> → <stmt_line> <stmt_lines>` | Ďalší riadok príkazov sa pripojí do zoznamu príkazov bloku. |
| 24 | `<stmt_lines> → ε` | Koniec bloku príkazov. |

### 4.4 Príkazy

| Č. | Pravidlo | Sémantická akcia v parseri |
| :-: | :--- | :--- |
| 25 | `<stmt_line> → <simple_stmt> <line_rest>` | Jednoduchý príkaz nasledovaný koncom riadku alebo `;`. |
| 26 | `<stmt_line> → <if_stmt>` | Podmienený príkaz `if` (končí tokenom `dedent` vnútri bloku). |
| 27 | `<stmt_line> → <while_stmt>` | Cyklus `while` (končí tokenom `dedent` vnútri bloku). |
| 28 | `<line_rest> → ; <stmt_line>` | Viac príkazov na jednom riadku oddelených bodkočiarkou. |
| 29 | `<line_rest> → eol` | Koniec logického riadku. |
| 30 | `<simple_stmt> → val id <opt_type> = <expr>` | Definícia nemodifikovateľnej premennej (`AST_STMT_VARDEF`, `is_var = false`). |
| 31 | `<simple_stmt> → var id <opt_type> = <expr>` | Definícia modifikovateľnej premennej (`AST_STMT_VARDEF`, `is_var = true`). |
| 32 | `<simple_stmt> → return <ret_value>` | Príkaz návratu z funkcie (`AST_STMT_RETURN`). |
| 33 | `<simple_stmt> → id = <expr>` | Priradenie do premennej (`AST_STMT_ASSIGN`). |
| 34 | `<simple_stmt> → <expr>` | Samostatný výraz alebo volanie funkcie (`AST_STMT_EXPR`). |
| 35 | `<opt_type> → : <type>` | Explicitne uvedený typ premennej. |
| 36 | `<opt_type> → ε` | Typ premennej sa odvodí z inicializačného výrazu (`AST_TYPE_NONE`). |
| 37 | `<ret_value> → <expr>` | Návrat z funkcie s návratovou hodnotou. |
| 38 | `<ret_value> → ε` | Návrat z funkcie bez hodnoty (`value = NULL`). |
| 39 | `<if_stmt> → if <expr> then eol <block> else eol <block>` | Uzol `AST_STMT_IF` s podmienkou, vetvou `then` a vetvou `else`. |
| 40 | `<while_stmt> → while <expr> do eol <block>` | Uzol `AST_STMT_WHILE` s podmienkou a telom cyklu. |

*Poznámka ku koncovej bodkočiarke:* Ak sa bodkočiarka nachádza tesne pred koncom riadku (`a = 1; eol`), parser pri spracovaní `;` voliteľný prázdny koniec riadku prijme.

---

## 5. Množiny `Empty`, `First`, `Follow` a `Predict`

Množiny sú zostrojené podľa algoritmov z prednášok:
* $\text{Empty}(X) = \{\varepsilon\}$, ak $X \Rightarrow^* \varepsilon$, inak $\emptyset$.
* $\text{First}(X)$ je množina terminálov, ktorými môže začínať reťazec odvodený z $X$.
* $\text{Follow}(A)$ je množina terminálov (vrátane ukončovača vstupu $\$$), ktoré môžu v niektorej vetnej forme stáť bezprostredne napravo od neterminálu $A$.
* $\text{Predict}(A \to \alpha) = \text{First}(\alpha) \cup \text{Follow}(A)$, ak $\text{Empty}(\alpha) = \{\varepsilon\}$, inak $\text{First}(\alpha)$.

Pre neterminál `<expr>` platí:
* $\text{Empty}(\langle\text{expr}\rangle) = \emptyset$
* $\text{First}(\langle\text{expr}\rangle) = \{ \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(}, \text{-}, \text{+} \}$

Podľa špecifikácie (sekcia 1.2) však **logický riadok nemôže začínať operátorom**. Na začiatku riadku príkazu (`<stmt_line>`, `<simple_stmt>`) sú preto unárne operátory `-` a `+` zakázané a samostatný výraz na začiatku riadku môže začínať len tokenmi $\{ \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(} \}$.

### 5.1 Množiny `Empty`, `First` a `Follow`

| Neterminál $A$ | $\text{Empty}(A)$ | $\text{First}(A)$ | $\text{Follow}(A)$ |
| :--- | :---: | :--- | :--- |
| `<program>` | $\emptyset$ | $\{ \text{import} \}$ | $\{ \$ \}$ |
| `<prolog>` | $\emptyset$ | $\{ \text{import} \}$ | $\{ \text{@main}, \text{def}, \$ \}$ |
| `<top_list>` | $\{\varepsilon\}$ | $\{ \text{@main}, \text{def} \}$ | $\{ \$ \}$ |
| `<def>` | $\emptyset$ | $\{ \text{@main}, \text{def} \}$ | $\{ \text{@main}, \text{def}, \$ \}$ |
| `<opt_eol>` | $\{\varepsilon\}$ | $\{ \text{eol} \}$ | $\{ \text{def} \}$ |
| `<params>` | $\{\varepsilon\}$ | $\{ \text{id} \}$ | $\{ \text{)} \}$ |
| `<params_next>` | $\{\varepsilon\}$ | $\{ \text{,} \}$ | $\{ \text{)} \}$ |
| `<param>` | $\emptyset$ | $\{ \text{id} \}$ | $\{ \text{,}, \text{)} \}$ |
| `<type>` | $\emptyset$ | $\{ \text{Int}, \text{Double}, \text{String}, \text{Unit} \}$ | $\{ \text{,}, \text{)}, \text{=} \}$ |
| `<ret_type>` | $\{\varepsilon\}$ | $\{ \text{:} \}$ | $\{ \text{=} \}$ |
| `<func_body>` | $\emptyset$ | $\{ \text{eol}, \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(}, \text{-}, \text{+} \}$ | $\{ \text{@main}, \text{def}, \$ \}$ |
| `<block>` | $\emptyset$ | $\{ \text{indent} \}$ | $\{ \text{@main}, \text{def}, \$, \text{else}, \text{dedent}, \text{val}, \text{var}, \text{return}, \text{if}, \text{while}, \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(} \}$ |
| `<stmt_lines>` | $\{\varepsilon\}$ | $\{ \text{val}, \text{var}, \text{return}, \text{if}, \text{while}, \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(} \}$ | $\{ \text{dedent} \}$ |
| `<stmt_line>` | $\emptyset$ | $\{ \text{val}, \text{var}, \text{return}, \text{if}, \text{while}, \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(} \}$ | $\{ \text{dedent}, \text{val}, \text{var}, \text{return}, \text{if}, \text{while}, \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(} \}$ |
| `<line_rest>` | $\emptyset$ | $\{ \text{;}, \text{eol} \}$ | $\text{Follow}(\langle\text{stmt\_line}\rangle)$ |
| `<simple_stmt>` | $\emptyset$ | $\{ \text{val}, \text{var}, \text{return}, \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(} \}$ | $\{ \text{;}, \text{eol} \}$ |
| `<opt_type>` | $\{\varepsilon\}$ | $\{ \text{:} \}$ | $\{ \text{=} \}$ |
| `<ret_value>` | $\{\varepsilon\}$ | $\{ \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(}, \text{-}, \text{+} \}$ | $\{ \text{;}, \text{eol} \}$ |
| `<if_stmt>` | $\emptyset$ | $\{ \text{if} \}$ | $\text{Follow}(\langle\text{stmt\_line}\rangle)$ |
| `<while_stmt>` | $\emptyset$ | $\{ \text{while} \}$ | $\text{Follow}(\langle\text{stmt\_line}\rangle)$ |

### 5.2 Množiny `Predict` pre jednotlivé pravidlá

| Č. | Pravidlo | $\text{Predict}$ |
| :-: | :--- | :--- |
| 1 | `<program> → <prolog> <top_list>` | $\{ \text{import} \}$ |
| 2 | `<prolog> → import id . * eol` | $\{ \text{import} \}$ |
| 3 | `<top_list> → <def> <top_list>` | $\{ \text{@main}, \text{def} \}$ |
| 4 | `<top_list> → ε` | $\{ \$ \}$ |
| 5 | `<def> → @main <opt_eol> def …` | $\{ \text{@main} \}$ |
| 6 | `<def> → def id ( <params> ) …` | $\{ \text{def} \}$ |
| 7 | `<opt_eol> → eol` | $\{ \text{eol} \}$ |
| 8 | `<opt_eol> → ε` | $\{ \text{def} \}$ |
| 9 | `<params> → <param> <params_next>` | $\{ \text{id} \}$ |
| 10 | `<params> → ε` | $\{ \text{)} \}$ |
| 11 | `<params_next> → , <param> <params_next>` | $\{ \text{,} \}$ |
| 12 | `<params_next> → ε` | $\{ \text{)} \}$ |
| 13 | `<param> → id : <type>` | $\{ \text{id} \}$ |
| 14 | `<type> → Int` | $\{ \text{Int} \}$ |
| 15 | `<type> → Double` | $\{ \text{Double} \}$ |
| 16 | `<type> → String` | $\{ \text{String} \}$ |
| 17 | `<type> → Unit` | $\{ \text{Unit} \}$ |
| 18 | `<ret_type> → : <type>` | $\{ \text{:} \}$ |
| 19 | `<ret_type> → ε` | $\{ \text{=} \}$ |
| 20 | `<func_body> → eol <block>` | $\{ \text{eol} \}$ |
| 21 | `<func_body> → <expr> eol` | $\{ \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(}, \text{-}, \text{+} \}$ |
| 22 | `<block> → indent <stmt_line> <stmt_lines> dedent` | $\{ \text{indent} \}$ |
| 23 | `<stmt_lines> → <stmt_line> <stmt_lines>` | $\{ \text{val}, \text{var}, \text{return}, \text{if}, \text{while}, \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(} \}$ |
| 24 | `<stmt_lines> → ε` | $\{ \text{dedent} \}$ |
| 25 | `<stmt_line> → <simple_stmt> <line_rest>` | $\{ \text{val}, \text{var}, \text{return}, \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(} \}$ |
| 26 | `<stmt_line> → <if_stmt>` | $\{ \text{if} \}$ |
| 27 | `<stmt_line> → <while_stmt>` | $\{ \text{while} \}$ |
| 28 | `<line_rest> → ; <stmt_line>` | $\{ \text{;} \}$ |
| 29 | `<line_rest> → eol` | $\{ \text{eol} \}$ |
| 30 | `<simple_stmt> → val id <opt_type> = <expr>` | $\{ \text{val} \}$ |
| 31 | `<simple_stmt> → var id <opt_type> = <expr>` | $\{ \text{var} \}$ |
| 32 | `<simple_stmt> → return <ret_value>` | $\{ \text{return} \}$ |
| 33 | `<simple_stmt> → id = <expr>` | $\{ \text{id} \}$ *(ak nasleduje `=`)* |
| 34 | `<simple_stmt> → <expr>` | $\{ \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(} \}$ *(pri `id` ak nenasleduje `=`)* |
| 35 | `<opt_type> → : <type>` | $\{ \text{:} \}$ |
| 36 | `<opt_type> → ε` | $\{ \text{=} \}$ |
| 37 | `<ret_value> → <expr>` | $\{ \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(}, \text{-}, \text{+} \}$ |
| 38 | `<ret_value> → ε` | $\{ \text{;}, \text{eol} \}$ |
| 39 | `<if_stmt> → if <expr> then eol <block> else eol <block>` | $\{ \text{if} \}$ |
| 40 | `<while_stmt> → while <expr> do eol <block>` | $\{ \text{while} \}$ |

---

## 6. Riešenie syntaktických konfliktov

1. **Priradenie vs. výraz alebo volanie funkcie na začiatku príkazu (pravidlá 33 a 34):**
   Príkaz priradenia `id = <expr>`, volanie funkcie `id(...)` aj výraz začínajúci premennou `id + 1` začínajú rovnakým terminálom `id`. Pretože množiny $\text{Predict}(33)$ a $\text{Predict}(34)$ majú spoločný prvok `id`, čisto z jedného tokenu nie je možné rozhodnúť. V rekurzívnom zostupe tento konflikt riešime **nahliadnutím na nasledujúci token (lookahead $k=2$)**: ak za `id` bezprostredne nasleduje token `=`, uplatní sa pravidlo 33 (priradenie); v opačnom prípade sa uplatní pravidlo 34 a spracovanie prevezme precedenčná analýza výrazov.
2. **Pravá strana priradenia (`id = id` vs. `id = id(...)`):**
   Keďže volania funkcií spracúva priamo precedenčná analýza v rámci `<expr>` (súčasť rozšírenia `FUNEXP`), pravá strana priradenia aj inicializácie premennej je vždy jednotne neterminál `<expr>` a v LL gramatike nevzniká kolízia.
3. **Príkaz `return` s voliteľnou hodnotou (pravidlá 37 a 38):**
   Ak za kľúčovým slovom `return` nasleduje `eol` alebo `;`, uplatní sa $\varepsilon$-pravidlo 38 (návrat bez hodnoty). Ak nasleduje token z $\text{First}(\langle\text{expr}\rangle)$, volá sa precedenčný analyzátor podľa pravidla 37.
4. **Jednoriadkové vs. blokové telo funkcie (pravidlá 20 a 21):**
   Ak za znakom `=` v hlavičke funkcie nasleduje `eol`, telo funkcie tvorí odsadený blok (pravidlo 20). Ak nasleduje začiatok výrazu, ide o jednoriadkovú definíciu funkcie (pravidlo 21).
5. **Priraďovanie vetvy `else` (dangling else):**
   Keďže sú bloky príkazov explicitne ohraničené tokenmi `indent` a `dedent` podľa odsadenia, token `else` sa vždy viaže k tomu príkazu `if`, ktorého blok práve skončil tokenom `dedent`. Nejednoznačnosť visiaceho `else` preto v gramatike nevzniká.

---

## 7. Rozšírenia jazyka

Pravidlá pre podporované rozšírenia nadväzujú na číslovanie základnej gramatiky. Rozšírenia `FUNEXP`, `VALMEM` a `INTERPOLATEDS` sa prejavujú vo vnútri výrazov `<expr>` a nemenia štruktúru LL gramatiky príkazov.

### 7.1 Rozšírenie `BOOLTHEN`

Pravidlo 42 nahrádza základné pravidlo 39 (umožňuje `if` bez `else` a reťazenie `else if`). Do $\text{First}(\langle\text{expr}\rangle)$ pribúdajú terminály `true`, `false` a `!`.

| Č. | Pravidlo | Význam |
| :-: | :--- | :--- |
| 41 | `<type> → Boolean` | Podpora typu `Boolean` (`AST_TYPE_BOOL`). |
| 42 | `<if_stmt> → if <expr> then eol <block> <else_part>` | Podmienený príkaz s voliteľnou vetvou `else`. |
| 43 | `<else_part> → else <else_body>` | Vetva `else` je prítomná. |
| 44 | `<else_part> → ε` | Príkaz `if` bez vetvy `else` (`else_block = NULL`). |
| 45 | `<else_body> → eol <block>` | Klasická bloková vetva `else`. |
| 46 | `<else_body> → <if_stmt>` | Konštrukcia `else if` bez nutnosti ďalšieho odsadenia. |

Množiny $\text{Predict}$ pre nové pravidlá:
* $\text{Predict}(43) = \{ \text{else} \}$
* $\text{Predict}(44) = \text{Follow}(\langle\text{if\_stmt}\rangle) = \{ \text{dedent}, \text{val}, \text{var}, \text{return}, \text{if}, \text{while}, \text{id}, \text{int\_lit}, \text{double\_lit}, \text{str\_lit}, \text{(} \}$
* $\text{Predict}(45) = \{ \text{eol} \}$, $\text{Predict}(46) = \{ \text{if} \}$

### 7.2 Rozšírenie `PARAMLISTS`

Pravidlá 47 a 48 nahrádzajú pravidlá 5 a 6 zo základnej gramatiky (umožňujú viac zoznamov parametrov alebo funkciu úplne bez zátvoriek).

| Č. | Pravidlo | Význam |
| :-: | :--- | :--- |
| 47 | `<def> → @main <opt_eol> def id <param_lists> <ret_type> = <func_body>` | Vstupná funkcia s voliteľnými zoznamami parametrov. |
| 48 | `<def> → def id <param_lists> <ret_type> = <func_body>` | Bežná funkcia s nula, jedným alebo viacerými zoznamami parametrov. |
| 49 | `<param_lists> → ( <params> ) <param_lists>` | Jeden zoznam parametrov v zátvorkách nasledovaný prípadnými ďalšími. |
| 50 | `<param_lists> → ε` | Koniec zoznamov parametrov (alebo funkcia bez zátvoriek). |

Množiny $\text{Predict}$:
* $\text{Predict}(49) = \{ \text{(} \}$
* $\text{Predict}(50) = \text{Follow}(\langle\text{param\_lists}\rangle) = \{ \text{:}, \text{=} \}$

### 7.3 Rozšírenie `EXTKW`

| Č.  | Pravidlo                                                                    | Význam                                                 |
| :-: | :---                                                                        | :---                                                   |
| 51  | `<top_list> → <extension> <top_list>`                                       | Blok `extension` na najvyššej úrovni programu.         |
| 52  | `<extension> → extension ( <param> ) eol indent <method> <methods> dedent`  | Definícia rozširujúcich metód pre daný typ parametra.  |
| 53  | `<methods> → <method> <methods>`                                            | Ďalšia metóda v bloku `extension`.                     |
| 54  | `<methods> → ε`                                                             | Koniec bloku metód.                                    |
| 55  | `<method> → def id <param_lists> <ret_type> = <func_body>`                  | Definícia jednej rozširujúcej metódy. |

Množiny $\text{Predict}$:
* $\text{Predict}(51) = \{ \text{extension} \}$, $\text{Predict}(52) = \{ \text{extension} \}$
* $\text{Predict}(53) = \{ \text{def} \}$, $\text{Predict}(54) = \{ \text{dedent} \}$, $\text{Predict}(55) = \{ \text{def} \}$


---

# TODO: Naformatovat sekciu

### 7.4 Rozšírenie `CONTROL`

<!-- K74
Pravidla 60, 61 a 79 pouzivaju <line_rest> (pravidla 28, 29) namiesto holeho eol.
Dovod: jednoriadkove telo je jediny prikaz a bodkociarka ukoncuje cely if (alebo for).
Zdroj: forum IFJ, diskusia 8 "Jednorádková těla v rozšíření CONTROL" (discuss.php?d=7956),
odpoved 4.1, Ondryas Ondrej, 7. 11. 2026, 17.44:
"Ne, protože středník v tomto případě ukončuje celý blok if. [...] if 2 > 3 then print("a"); print("b")
vždy vypíše b, protože už to není součástí toho těla příkazu if. Kdybych v takovém případě pokračoval
klíčovým slovem else, byla by to syntaktická chyba, protože patřiný if už „skončil“."
-->
<!-- 60, 61, 62 su podovne 32, 33, 34 -->
| C   | Pravidlo                                      | Vyznam                                                             |
| :-: | :---                                          | :---                                                               |
| 56  | `<if_stmt> -> if <expr> then <then part>`     | `if` s vetvou `then` v lubovolnom tvare (nahradza 42)              |
| 57  | `<then part> -> eol <block> <else part>`      | `then` ako blok. za blok `EOL` nie je, pouzije sa 43 a 44          |
| 58  | `<then part> -> <inline_stmt> <then_tail>`    | `then` v jednom riadku                                             |
| 59  | `<then_tail> -> else <else body>`             | za jednoriadkovym `then` nasleduje `else` na tom istom riadku      | 
| 60  | `<then_tail> -> <line_rest>`                  | za jednoriadkovym `then` je koniec riadku alebo `;`, `else` nie je |
| 61  | `<else_body> -> <inline_stmt>` <line_rest>    | jednoriadkovy `else`. tu sa spotrebuje `EOL`                       |
| 62  | `<inline_stmt> -> return <ret_value>`         | Navrat funkcie v jednoriadkovej vetve                              |
| 63  | `<inline_stmt> -> id = <expr>`                | Pripradenie v jednoriadkovej vete                                  |
| 64  | `<inline_stmtm> -> <expr>`                    | Vyraz alebo volanie funcmie v jednoriadkovej vetve                 |
| 65  | `<stmt_line> -> <for_stmt>`                   | Cyklus `for` ako prikaz (konci telom, `EOL` riesi pravidlo 79)     |
| 66  | `<for_stmt> -> for <for_head> do <for_body>`  | Uzol `AST_STMT_FOR`                                                |
| 67  | `<for_head> -> <generator> <guards>`          | Jednoriadkova hlavicke, guards na tom istom riadku                 |
| 68  | `<for_head> → eol indent <generator> eol <guard_lines> dedent`  | Viacradkova hlavicka, generator a guards kazdy na svojom riadku          |
| 69  | `<generator> → id <- <expr> <range_op> <expr> <opt_step>`       | Premenna zaciatok rozsahu, typ rozshoah horna hranica a volitelny krok   |
| 70  | `<range_op> → to`                             | Horna hradnica je zahrnuta (`is_inclusive = true`)                 |
| 71  | `<range_op> → until`                          | horna hranica nieje zahrnuta (is_inclusive = false)                |
| 72  | `<opt_step> → by <expr>`                      | Krok                                                               |
| 73  | `<opt_step> → ε`                              | Bez kroku ( `step_expr = NULL`)                                    |
| 74  | `<guards> -> if <expr> <guards>`              | guards v jednoriadkovej hlacike (moze byt viac)                    |
| 75  | `<guards> -> ε`                               | koniec gaurds (dalej ide `do`)                                     |
| 76  | `<guard_lines> -> if <expr> eol <guard_lines` | guards na vlastnom riadku vo viacradkovej hlavbicke                |
| 77  | `<guard_lines> -> ε`                          | koniec guards (dalej `dedent`)                                     |
| 78  | `<for_body> -> eol <block>`                   | blokova forma tela                                                 |
| 79  | `<for_body> -> <inline_stmt> <line_rest>`     | jednoriadkove telo, koniec riadku alebo `;` sa spotrebuje          |
| 80  | `<if_expr> -> if <expr> then <val_body> else <val_body>`        | `if` ako vyraz, `else` je povinne (`AST_EXPR_IF`)|
| 81  | `<val_body> -> eol <block>`                   | vetva ako blok.                                                    |
| 82  | `<val_body> -> <expr>`                        | vetva aji hidbita v jednom riadku. Tym je pokryte aj `else if`, lebo `<expr> moze byt znova `if` |
| 83  | `<line_rest> -> ε`                            | prikaz s `if` na konci, kory skonci blokom: `eol` uz neni          |
...

<!-- TODO: sformatovat na ltex-->
* Predict(56) = {if}
* Predict(57) = {eol}
* Predict(58) = First(⟨inline_stmt⟩)={return,id,int_lit,double_lit,str_lit,(,-,+,true,false,!}
* Predict(59) = {else}
* Predict(60) = {;,eol}
* Predict(61) = First(⟨inline_stmt⟩) (rovnako ako 58)
* Predict(62) = {return}
* Predict(63) = {id} ak nasleduje `=`
* Predict(64) = {id,int_lit,double_lit,str_lit,(,-,+,true,false,!} pri id ak nenasleduje `=`
* Predict(65) = {for}, Predict(66) = {for}
* Predict(67) = {id}, Predict(68) = {eol}
* Predict(69) = {id}
* Predict(70) = {to}, Predict(71) = {until}, Predict(72) = {by}
* Predict(73) = Follow(<opt_step>) = {if, do, eol}
* Predict(74) = {if}, Predict(75) = {do}
* Predict(76) = {if}, Predict(77) = {dedent}
* Predict(78) = {eol}, Predict(79) = First(<inline_stmt>)
* Predict(80) = {if}
* Predict(81) = {eol}
* Predict(82) = First(<expr>) = {id, int_lit, doubel_lit, str_lit, (, -, +, true, false, !, if}
* Predict(83) = Follow(<stmt_line>) (zaciatky prkaz a `dedent`)

Pri CONTROL sa mnzoina Preditct(38) rozsire o `else` lebo po `return` v jednoriadkovej vetve moze nasledovat este `else`