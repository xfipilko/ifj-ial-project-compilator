<!-- Autor: Filip Bambura -->

<!-- 
AI pomoc: Prepis autorského návrhu gramatiky a tabuľky do vizuálne upraveného Markdownu a oprava diakritiky.
Nástroj/Model: Gemini 3.8 Flash - Antigravity
Prompt: "Pozri si subory Temp/gramatika.md a Temp/tabulka.md a prepis subory to vizualne pekneho markdown, oprav diaktritiku a formatovanie, navrh nemen. V castiach oznacenych ako 'pouzi latex', pouzi na vykreslenie vyrazov inline latex. Zachovaj povodne sekcie. Na zaciatok dokumentu daj html komentar do ktoreho napises, ze si pomohol s formatovanim tabulky, ze bol pouzity model 3.8 flash a napises doslovny prepis tohoto promptu, v mojom prompte mas zakazane cokolvek menit. Mas zaroven zakaze menit akukolvek strukturu navrhu."
-->

# LL gramatika

## Terminálne symboly

V zápise gramatiky a v LL tabuľke používame pre čitateľnosť skrátené označenia terminálov. Tabuľka nižšie uvádza ich mapovanie na typy tokenov v implementácii (`TokenType` v `scanner.h`).

### Terminály spracovávané priamo v LL gramatike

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

### Terminály na rozhraní s výrazovým parserom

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

### Terminály pre rozšírenia

* `Boolean` (`TOKEN_KW_BOOL`), `true`, `false`, `!` – pre rozšírenie `BOOLTHEN`.
* `extension` (`TOKEN_KW_EXTENS`) – pre rozšírenie `EXTKW`.
* `for` (`TOKEN_KW_FOR`), `<-` – pre rozšírenie `CONTROL`.

---

## Pravidlá LL gramatiky (základné zadanie)

Začiatočným neterminálom gramatiky je `<program>`. Prázdny reťazec sa značí `ε`.

### Program a definície funkcií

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

### Parametre a dátové typy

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

*Poznámka ku koncovej čiarke:* Špecifikácia (sekcia 1.2) povoľuje za posledným parametrom voliteľnú čiarku, ak pred uzatváracou zátvorkou `)` nasleduje koniec riadku. Vnútri zátvoriek scanner token `eol` nevydáva, preto to gramatika nevyjadruje a kontrola je priamo v implementácii pri spracovaní tokenu `,`: ak za čiarkou nasleduje `)`, parser overí príznak `newline_before` tokenu `)`. Ak koniec riadku chýba, ide o syntaktickú chybu.

### Telo funkcie a bloky príkazov

| Č. | Pravidlo | Sémantická akcia v parseri |
| :-: | :--- | :--- |
| 20 | `<func_body> → eol <block>` | Viacriadkové telo funkcie tvorené odsadeným blokom. |
| 21 | `<func_body> → <expr> eol` | Jednoriadkové telo funkcie tvorené jedným výrazovým príkazom `AST_STMT_EXPR`. |
| 22 | `<block> → indent <stmt_line> <stmt_lines> dedent` | Blok príkazov (musí obsahovať aspoň jeden príkaz). |
| 23 | `<stmt_lines> → <stmt_line> <stmt_lines>` | Ďalší riadok príkazov sa pripojí do zoznamu príkazov bloku. |
| 24 | `<stmt_lines> → ε` | Koniec bloku príkazov. |

### Príkazy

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

## Množiny `Empty`, `First`, `Follow` a `Predict`

Množiny sú zostrojené podľa algoritmov z prednášok [3]:

* $\text{Empty}(X) = \{\varepsilon\}$, ak $X \Rightarrow^* \varepsilon$, inak $\emptyset$.
* $\text{First}(X)$ je množina terminálov, ktorými môže začínať reťazec odvodený z $X$.
* $\text{Follow}(A)$ je množina terminálov (vrátane ukončovača vstupu $\$$), ktoré môžu v niektorej vetnej forme stáť bezprostredne napravo od neterminálu $A$.
* $\text{Predict}(A \to \alpha) = \text{First}(\alpha) \cup \text{Follow}(A)$, ak $\text{Empty}(\alpha) = \{\varepsilon\}$, inak $\text{First}(\alpha)$.

Pre neterminál `<expr>` platí:

* $\text{Empty}(\langle\text{expr}\rangle) = \emptyset$
* $\text{First}(\langle\text{expr}\rangle) = \{ \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(},\allowbreak \text{-},\allowbreak \text{+} \}$

Podľa špecifikácie (sekcia 1.2) však **logický riadok nemôže začínať operátorom**. Na začiatku riadku príkazu (`<stmt_line>`, `<simple_stmt>`) sú preto unárne operátory `-` a `+` zakázané a samostatný výraz na začiatku riadku môže začínať len tokenmi $\{ \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(} \}$.

\blandscape

### Množiny `Empty`, `First` a `Follow`

| Neterminál $A$ | $\text{Empty}(A)$ | $\text{First}(A)$ | $\text{Follow}(A)$ |
| :------------ | :--------: | :------------------------------ | :--------------------------------------------------------- |
| `<program>` | $\emptyset$ | $\{ \text{import} \}$ | $\{ \$ \}$ |
| `<prolog>` | $\emptyset$ | $\{ \text{import} \}$ | $\{ \text{@main},\allowbreak \text{def},\allowbreak \$ \}$ |
| `<top_list>` | $\{\varepsilon\}$ | $\{ \text{@main},\allowbreak \text{def} \}$ | $\{ \$ \}$ |
| `<def>` | $\emptyset$ | $\{ \text{@main},\allowbreak \text{def} \}$ | $\{ \text{@main},\allowbreak \text{def},\allowbreak \$ \}$ |
| `<opt_eol>` | $\{\varepsilon\}$ | $\{ \text{eol} \}$ | $\{ \text{def} \}$ |
| `<params>` | $\{\varepsilon\}$ | $\{ \text{id} \}$ | $\{ \text{)} \}$ |
| `<params_next>` | $\{\varepsilon\}$ | $\{ \text{,} \}$ | $\{ \text{)} \}$ |
| `<param>` | $\emptyset$ | $\{ \text{id} \}$ | $\{ \text{,},\allowbreak \text{)} \}$ |
| `<type>` | $\emptyset$ | $\{ \text{Int},\allowbreak \text{Double},\allowbreak \text{String},\allowbreak \text{Unit} \}$ | $\{ \text{,},\allowbreak \text{)},\allowbreak \text{=} \}$ |
| `<ret_type>` | $\{\varepsilon\}$ | $\{ \text{:} \}$ | $\{ \text{=} \}$ |
| `<func_body>` | $\emptyset$ | $\{ \text{eol},\allowbreak \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(},\allowbreak \text{-},\allowbreak \text{+} \}$ | $\{ \text{@main},\allowbreak \text{def},\allowbreak \$ \}$ |
| `<block>` | $\emptyset$ | $\{ \text{indent} \}$ | $\{ \text{@main},\allowbreak \text{def},\allowbreak \$, \text{else},\allowbreak \text{dedent},\allowbreak \text{val},\allowbreak \text{var},\allowbreak \text{return},\allowbreak \text{if},\allowbreak \text{while},\allowbreak \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(} \}$ |
| `<stmt_lines>` | $\{\varepsilon\}$ | $\{ \text{val},\allowbreak \text{var},\allowbreak \text{return},\allowbreak \text{if},\allowbreak \text{while},\allowbreak \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(} \}$ | $\{ \text{dedent} \}$ |
| `<stmt_line>` | $\emptyset$ | $\{ \text{val},\allowbreak \text{var},\allowbreak \text{return},\allowbreak \text{if},\allowbreak \text{while},\allowbreak \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(} \}$ | $\{ \text{dedent},\allowbreak \text{val},\allowbreak \text{var},\allowbreak \text{return},\allowbreak \text{if},\allowbreak \text{while},\allowbreak \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(} \}$ |
| `<line_rest>` | $\emptyset$ | $\{ \text{;},\allowbreak \text{eol} \}$ | $\text{Follow}(\langle\text{stmt\_line}\rangle)$ |
| `<simple_stmt>` | $\emptyset$ | $\{ \text{val},\allowbreak \text{var},\allowbreak \text{return},\allowbreak \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(} \}$ | $\{ \text{;},\allowbreak \text{eol} \}$ |
| `<opt_type>` | $\{\varepsilon\}$ | $\{ \text{:} \}$ | $\{ \text{=} \}$ |
| `<ret_value>` | $\{\varepsilon\}$ | $\{ \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(},\allowbreak \text{-},\allowbreak \text{+} \}$ | $\{ \text{;},\allowbreak \text{eol} \}$ |
| `<if_stmt>` | $\emptyset$ | $\{ \text{if} \}$ | $\text{Follow}(\langle\text{stmt\_line}\rangle)$ |
| `<while_stmt>` | $\emptyset$ | $\{ \text{while} \}$ | $\text{Follow}(\langle\text{stmt\_line}\rangle)$ |

### Množiny `Predict` pre jednotlivé pravidlá

| Č. | Pravidlo | $\text{Predict}$ |
| :-: | :------------------------------------------ | :---------------------------------------------------- |
| 1 | `<program> → <prolog> <top_list>` | $\{ \text{import} \}$ |
| 2 | `<prolog> → import id . * eol` | $\{ \text{import} \}$ |
| 3 | `<top_list> → <def> <top_list>` | $\{ \text{@main},\allowbreak \text{def} \}$ |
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
| 21 | `<func_body> → <expr> eol` | $\{ \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(},\allowbreak \text{-},\allowbreak \text{+} \}$ |
| 22 | `<block> → indent <stmt_line> <stmt_lines> dedent` | $\{ \text{indent} \}$ |
| 23 | `<stmt_lines> → <stmt_line> <stmt_lines>` | $\{ \text{val},\allowbreak \text{var},\allowbreak \text{return},\allowbreak \text{if},\allowbreak \text{while},\allowbreak \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(} \}$ |
| 24 | `<stmt_lines> → ε` | $\{ \text{dedent} \}$ |
| 25 | `<stmt_line> → <simple_stmt> <line_rest>` | $\{ \text{val},\allowbreak \text{var},\allowbreak \text{return},\allowbreak \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(} \}$ |
| 26 | `<stmt_line> → <if_stmt>` | $\{ \text{if} \}$ |
| 27 | `<stmt_line> → <while_stmt>` | $\{ \text{while} \}$ |
| 28 | `<line_rest> → ; <stmt_line>` | $\{ \text{;} \}$ |
| 29 | `<line_rest> → eol` | $\{ \text{eol} \}$ |
| 30 | `<simple_stmt> → val id <opt_type> = <expr>` | $\{ \text{val} \}$ |
| 31 | `<simple_stmt> → var id <opt_type> = <expr>` | $\{ \text{var} \}$ |
| 32 | `<simple_stmt> → return <ret_value>` | $\{ \text{return} \}$ |
| 33 | `<simple_stmt> → id = <expr>` | $\{ \text{id} \}$ *(ak nasleduje `=`)* |
| 34 | `<simple_stmt> → <expr>` | $\{ \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(} \}$ *(pri `id` ak nenasleduje `=`)* |
| 35 | `<opt_type> → : <type>` | $\{ \text{:} \}$ |
| 36 | `<opt_type> → ε` | $\{ \text{=} \}$ |
| 37 | `<ret_value> → <expr>` | $\{ \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(},\allowbreak \text{-},\allowbreak \text{+} \}$ |
| 38 | `<ret_value> → ε` | $\{ \text{;},\allowbreak \text{eol} \}$ |
| 39 | `<if_stmt> → if <expr> then eol <block> else eol <block>` | $\{ \text{if} \}$ |
| 40 | `<while_stmt> → while <expr> do eol <block>` | $\{ \text{while} \}$ |

\elandscape

---

## Riešenie syntaktických konfliktov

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

## Rozšírenia jazyka

Pravidlá pre podporované rozšírenia nadväzujú na číslovanie základnej gramatiky. Rozšírenia `FUNEXP`, `VALMEM` a `INTERPOLATEDS` sa prejavujú vo vnútri výrazov `<expr>` a nemenia štruktúru LL gramatiky príkazov.

### Rozšírenie `BOOLTHEN`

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
* $\text{Predict}(44) = \text{Follow}(\langle\text{if\_stmt}\rangle) = \{ \text{dedent},\allowbreak \text{val},\allowbreak \text{var},\allowbreak \text{return},\allowbreak \text{if},\allowbreak \text{while},\allowbreak \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(} \}$
* $\text{Predict}(45) = \{ \text{eol} \}$, $\text{Predict}(46) = \{ \text{if} \}$

### Rozšírenie `PARAMLISTS`

Pravidlá 47 a 48 nahrádzajú pravidlá 5 a 6 zo základnej gramatiky (umožňujú viac zoznamov parametrov alebo funkciu úplne bez zátvoriek).

| Č. | Pravidlo | Význam |
| :-: | :--- | :--- |
| 47 | `<def> → @main <opt_eol> def id <param_lists> <ret_type> = <func_body>` | Vstupná funkcia s voliteľnými zoznamami parametrov. |
| 48 | `<def> → def id <param_lists> <ret_type> = <func_body>` | Bežná funkcia s nula, jedným alebo viacerými zoznamami parametrov. |
| 49 | `<param_lists> → ( <params> ) <param_lists>` | Jeden zoznam parametrov v zátvorkách nasledovaný prípadnými ďalšími. |
| 50 | `<param_lists> → ε` | Koniec zoznamov parametrov (alebo funkcia bez zátvoriek). |

Množiny $\text{Predict}$:

* $\text{Predict}(49) = \{ \text{(} \}$
* $\text{Predict}(50) = \text{Follow}(\langle\text{param\_lists}\rangle) = \{ \text{:},\allowbreak \text{=} \}$

### Rozšírenie `EXTKW`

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

### Rozšírenie `CONTROL`


<!-- K74
Pravidla 60, 61 a 79 pouzivaju <line_rest> (pravidla 28, 29) namiesto holeho eol.
Dovod: jednoriadkove telo je jediny prikaz a bodkociarka ukoncuje cely if (alebo for).
Zdroj: forum IFJ, diskusia 8 "Jednorádková těla v rozšíření CONTROL" (discuss.php?d=7956),
odpoved 4.1, Ondryas Ondrej, 7. 11. 2026, 17.44:
"Ne, protože středník v tomto případě ukončuje celý blok if. [...] if 2 > 3 then print("a"); print("b")
vždy vypíše b, protože už to není součástí toho těla příkazu if. Kdybych v takovém případě pokračoval
klíčovým slovem else, byla by to syntaktická chyba, protože patřiný if už „skončil“."
-->
<!-- 62, 63, 64 su podobne 32, 33, 34 -->

Pravidlo 56 nahrádza pravidlo 42 z rozšírenia `BOOLTHEN`. Jednoriadkové vetvy a telo cyklu končia neterminálom `<line_rest>`, pretože bodkočiarka za jednoriadkovou vetvou ukončuje celý príkaz `if` (resp. `for`) [5]. Jednoriadková vetva aj jednoriadkové telo cyklu (`<inline_stmt>`) sa spracúvajú ako príkaz na začiatku riadku, preto rovnako ako `<simple_stmt>` nesmú začínať operátorom `-` ani `+`. Za `return` je unárny operátor povolený.

| Č. | Pravidlo | Význam |
| :-: | :--- | :--- |
| 56 | `<if_stmt> → if <expr> then <then_part>` | `if` s vetvou `then` v ľubovoľnom tvare (nahrádza 42). |
| 57 | `<then_part> → eol <block> <else_part>` | Vetva `then` ako blok. Za blokom nenasleduje `eol`, pokračuje sa pravidlami 43 a 44. |
| 58 | `<then_part> → <inline_stmt> <then_tail>` | Vetva `then` na jednom riadku. |
| 59 | `<then_tail> → else <else_body>` | Za jednoriadkovou vetvou `then` nasleduje `else` na tom istom riadku. |
| 60 | `<then_tail> → <line_rest>` | Za jednoriadkovou vetvou `then` je koniec riadku alebo `;`, vetva `else` chýba. |
| 61 | `<else_body> → <inline_stmt> <line_rest>` | Jednoriadková vetva `else`, tu sa spotrebuje `eol`. |
| 62 | `<inline_stmt> → return <ret_value>` | Návrat z funkcie v jednoriadkovej vetve. |
| 63 | `<inline_stmt> → id = <expr>` | Priradenie v jednoriadkovej vetve. |
| 64 | `<inline_stmt> → <expr>` | Výraz alebo volanie funkcie v jednoriadkovej vetve. |
| 65 | `<stmt_line> → <for_stmt>` | Cyklus `for` ako príkaz (končí telom, `eol` rieši pravidlo 79). |
| 66 | `<for_stmt> → for <for_head> do <for_body>` | Uzol `AST_STMT_FOR`. |
| 67 | `<for_head> → <generator> <guards>` | Jednoriadková hlavička, stráže na tom istom riadku. |
| 68 | `<for_head> → eol indent <generator> eol <guard_lines> dedent` | Viacriadková hlavička, generátor a každá stráž na vlastnom riadku. |
| 69 | `<generator> → id <- <expr> <range_op> <expr> <opt_step>` | Premenná, začiatok rozsahu, typ rozsahu, horná hranica a voliteľný krok. |
| 70 | `<range_op> → to` | Horná hranica je zahrnutá (`is_inclusive = true`). |
| 71 | `<range_op> → until` | Horná hranica nie je zahrnutá (`is_inclusive = false`). |
| 72 | `<opt_step> → by <expr>` | Krok cyklu. |
| 73 | `<opt_step> → ε` | Bez kroku (`step_expr = NULL`). |
| 74 | `<guards> → if <expr> <guards>` | Stráž v jednoriadkovej hlavičke (môže ich byť viac). |
| 75 | `<guards> → ε` | Koniec stráží (ďalej nasleduje `do`). |
| 76 | `<guard_lines> → if <expr> eol <guard_lines>` | Stráž na vlastnom riadku vo viacriadkovej hlavičke. |
| 77 | `<guard_lines> → ε` | Koniec stráží (ďalej nasleduje `dedent`). |
| 78 | `<for_body> → eol <block>` | Bloková forma tela cyklu. |
| 79 | `<for_body> → <inline_stmt> <line_rest>` | Jednoriadkové telo, spotrebuje sa koniec riadku alebo `;`. |
| 80 | `<if_expr> → if <expr> then <val_body> else <val_body>` | `if` ako výraz, `else` je povinné (`AST_EXPR_IF`). |
| 81 | `<val_body> → eol <block>` | Vetva ako blok. |
| 82 | `<val_body> → <expr>` | Vetva ako výraz na jednom riadku. Pokrýva aj `else if`, lebo `<expr>` môže byť opäť `if`. |
| 83 | `<line_rest> → ε` | Príkaz s `if` na konci, ktorý skončil blokom, za ktorým už `eol` nie je. |

Kontextové slová `to`, `until` a `by` nie sú vyhradené kľúčové slová. Parser ich rozpoznáva ako identifikátory s daným textom.

Množiny $\text{Predict}$:

* $\text{Predict}(56) = \{ \text{if} \}$, $\text{Predict}(57) = \{ \text{eol} \}$
* $\text{Predict}(58) = \text{First}(\langle\text{inline\_stmt}\rangle) = \{ \text{return},\allowbreak \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(},\allowbreak \text{true},\allowbreak \text{false},\allowbreak \text{!} \}$
* $\text{Predict}(59) = \{ \text{else} \}$, $\text{Predict}(60) = \{ \text{;},\allowbreak \text{eol} \}$
* $\text{Predict}(61) = \text{First}(\langle\text{inline\_stmt}\rangle)$ (rovnako ako pri pravidle 58)
* $\text{Predict}(62) = \{ \text{return} \}$
* $\text{Predict}(63) = \{ \text{id} \}$ *(ak nasleduje `=`)*
* $\text{Predict}(64) = \{ \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(},\allowbreak \text{true},\allowbreak \text{false},\allowbreak \text{!} \}$ *(pri `id` ak nenasleduje `=`)*
* $\text{Predict}(65) = \text{Predict}(66) = \{ \text{for} \}$
* $\text{Predict}(67) = \{ \text{id} \}$, $\text{Predict}(68) = \{ \text{eol} \}$, $\text{Predict}(69) = \{ \text{id} \}$
* $\text{Predict}(70) = \{ \text{to} \}$, $\text{Predict}(71) = \{ \text{until} \}$, $\text{Predict}(72) = \{ \text{by} \}$
* $\text{Predict}(73) = \text{Follow}(\langle\text{opt\_step}\rangle) = \{ \text{if},\allowbreak \text{do},\allowbreak \text{eol} \}$
* $\text{Predict}(74) = \{ \text{if} \}$, $\text{Predict}(75) = \{ \text{do} \}$
* $\text{Predict}(76) = \{ \text{if} \}$, $\text{Predict}(77) = \{ \text{dedent} \}$
* $\text{Predict}(78) = \{ \text{eol} \}$, $\text{Predict}(79) = \text{First}(\langle\text{inline\_stmt}\rangle)$
* $\text{Predict}(80) = \{ \text{if} \}$, $\text{Predict}(81) = \{ \text{eol} \}$
* $\text{Predict}(82) = \text{First}(\langle\text{expr}\rangle) = \{ \text{id},\allowbreak \text{int\_lit},\allowbreak \text{double\_lit},\allowbreak \text{str\_lit},\allowbreak \text{(},\allowbreak \text{-},\allowbreak \text{+},\allowbreak \text{true},\allowbreak \text{false},\allowbreak \text{!},\allowbreak \text{if} \}$
* $\text{Predict}(83) = \text{Follow}(\langle\text{stmt\_line}\rangle)$ (začiatky príkazov a `dedent`)

Pri rozšírení `CONTROL` sa množina $\text{Predict}(38)$ rozšíri o `else`, pretože po `return` v jednoriadkovej vetve môže ešte nasledovať `else`.
