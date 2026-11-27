<!-- Autor: Filip Bambura -->

<!-- 
AI pomoc: Prepis autorského návrhu gramatiky a tabuľky do vizuálne upraveného Markdownu a oprava diakritiky.
Nástroj/Model: Gemini 3.8 Flash - Antigravity
Prompt: "Pozri si subory Temp/gramatika.md a Temp/tabulka.md a prepis subory to vizualne pekneho markdown, oprav diaktritiku a formatovanie, navrh nemen. V castiach oznacenych ako 'pouzi latex', pouzi na vykreslenie vyrazov inline latex. Zachovaj povodne sekcie. Na zaciatok dokumentu daj html komentar do ktoreho napises, ze si pomohol s formatovanim tabulky, ze bol pouzity model 3.8 flash a napises doslovny prepis tohoto promptu, v mojom prompte mas zakazane cokolvek menit. Mas zaroven zakaze menit akukolvek strukturu navrhu."
-->


\blandscape
\setlength{\tabcolsep}{4pt}

# LL tabuľka pre syntaktickú analýzu

Riadky tabuľky zodpovedajú neterminálnym symbolom $A \in N$ a stĺpce terminálnym symbolom $a \in T \cup \{\$\}$. V každom políčku $\alpha(A, a)$ je uvedené číslo pravidla z kapitoly LL gramatika, pre ktoré platí $a \in \text{Predict}(A \to \alpha)$. Prázdne políčko znamená syntaktickú chybu (návratový kód 2).

Pre prehľadnosť je tabuľka rozdelená na logické celky, pričom v každej časti sú uvedené len tie stĺpce terminálov, ktoré v daných riadkoch obsahujú aspoň jedno pravidlo. Terminály, ktoré sa nachádzajú len vo vnútri pravej strany jedného pravidla (`then`, `do`, `.`, `*`, `<-`), parser priamo overí a spotrebuje počas vykonávania daného pravidla.

## Program, definície funkcií a parametre

\footnotesize

| Neterminál | `import` | `@main` | `def` | `id` | `(` | `)` | `,` | `:` | `=` | `eol` | `int_lit` | `double_lit` | `str_lit` | `-` | `+` | `$` |
| :-------------- | :-------: | :------: | :----: | :---: | :---: | :---: | :---: | :---: | :---: | :----: | :--------: | :-----------: | :--------: | :---: | :---: | :---: |
| `<program>` | 1 | | | | | | | | | | | | | | | |
| `<prolog>` | 2 | | | | | | | | | | | | | | | |
| `<top_list>` | | 3 | 3 | | | | | | | | | | | | | 4 |
| `<def>` | | 5 | 6 | | | | | | | | | | | | | |
| `<opt_eol>` | | | 8 | | | | | | | 7 | | | | | | |
| `<params>` | | | | 9 | | 10 | | | | | | | | | | |
| `<params_next>` | | | | | | 12 | 11 | | | | | | | | | |
| `<param>` | | | | 13 | | | | | | | | | | | | |
| `<ret_type>` | | | | | | | | 18 | 19 | | | | | | | |
| `<func_body>` | | | | 21 | 21 | | | | | 20 | 21 | 21 | 21 | 21 | 21 | |

\normalsize

## Dátové typy

| Neterminál | `Int` | `Double` | `String` | `Unit` | `Boolean` |
| :----------- | :----: | :-------: | :-------: | :-----: | :--------: |
| `<type>` | 14 | 15 | 16 | 17 | 41 |

Stĺpec `Boolean` s pravidlom 41 platí pre rozšírenie `BOOLTHEN`.

## Bloky a príkazy

\footnotesize

| Neterminál | `indent` | `dedent` | `val` | `var` | `return` | `if` | `while` | `id` | `int_lit` | `double_lit` | `str_lit` | `(` | `-` | `+` | `:` | `=` | `;` | `eol` |
| :-------------- | :-------: | :-------: | :----: | :----: | :-------: | :---: | :------: | :---------: | :--------: | :-----------: | :--------: | :---: | :---: | :---: | :---: | :---: | :---: | :----: |
| `<block>` | 22 | | | | | | | | | | | | | | | | | |
| `<stmt_lines>` | | 24 | 23 | 23 | 23 | 23 | 23 | 23 | 23 | 23 | 23 | 23 | | | | | | |
| `<stmt_line>` | | | 25 | 25 | 25 | 26 | 27 | 25 | 25 | 25 | 25 | 25 | | | | | | |
| `<line_rest>` | | | | | | | | | | | | | | | | | 28 | 29 |
| `<simple_stmt>` | | | 30 | 31 | 32 | | | 33 / 34\* | 34 | 34 | 34 | 34 | | | | | | |
| `<opt_type>` | | | | | | | | | | | | | | | 35 | 36 | | |
| `<ret_value>` | | | | | | | | 37 | 37 | 37 | 37 | 37 | 37 | 37 | | | 38 | 38 |
| `<if_stmt>` | | | | | | 39 | | | | | | | | | | | | |
| `<while_stmt>` | | | | | | | 40 | | | | | | | | | | | |

\normalsize

\* **Rozhodnutie v bunke `[<simple_stmt>, id]`:** Pri tokene `id` na začiatku jednoduchého príkazu sa parser pozrie ešte na token za ním (lookahead $k=2$). Ak nasleduje `=`, použije sa pravidlo **33** (`<simple_stmt> → id = <expr>`). Ak nasleduje iný token, použije sa pravidlo **34** (`<simple_stmt> → <expr>`) a spracovanie prevezme precedenčná analýza.

*Poznámka k stĺpcom `-` a `+`:* Keďže podľa špecifikácie (sekcia 1.2) logický riadok nemôže začínať operátorom, bunky pre `-` a `+` sú v riadkoch `<stmt_lines>`, `<stmt_line>` a `<simple_stmt>` prázdne (syntaktická chyba 2). Za kľúčovým slovom `return` (`<ret_value>`) a za `=` v tele funkcie (`<func_body>`) sú unárne operátory povolené.

## Rozšírenie `BOOLTHEN`

Riadok `<if_stmt>` nahrádza riadok z tabuľky Bloky a príkazy. Do stĺpcov začiatku výrazu v predchádzajúcich tabuľkách sa pri rozšírení `BOOLTHEN` pridávajú aj terminály `true`, `false` a `!` (s rovnakými pravidlami ako pre `int_lit`).

\footnotesize

| Neterminál | `if` | `else` | `eol` | `dedent` | `val` | `var` | `return` | `while` | `id` | `int_lit` | `double_lit` | `str_lit` | `(` | `true` | `false` | `!` |
| :------------ | :---: | :-----: | :----: | :-------: | :----: | :----: | :-------: | :------: | :---: | :--------: | :-----------: | :--------: | :---: | :-----: | :------: | :---: |
| `<if_stmt>` | 42 | | | | | | | | | | | | | | | |
| `<else_part>` | 44 | 43 | | 44 | 44 | 44 | 44 | 44 | 44 | 44 | 44 | 44 | 44 | 44 | 44 | 44 |
| `<else_body>` | 46 | | 45 | | | | | | | | | | | | | |

\normalsize

## Rozšírenia `PARAMLISTS` a `EXTKW`

Riadky `<top_list>` a `<def>` nahrádzajú príslušné riadky z tabuľky Program, definície funkcií a parametre.

| Neterminál | `@main` | `def` | `extension` | `(` | `:` | `=` | `dedent` | `$` |
| :-------------- | :------: | :----: | :----------: | :---: | :---: | :---: | :-------: | :---: |
| `<top_list>` | 3 | 3 | 51 | | | | | 4 |
| `<def>` | 47 | 48 | | | | | | |
| `<param_lists>` | | | | 49 | 50 | 50 | | |
| `<extension>` | | | 52 | | | | | |
| `<methods>` | | 53 | | | | | 54 | |
| `<method>` | | 55 | | | | | | |

## Rozšírenie `CONTROL`: vetvy a `if` ako výraz

Riadok `<if_stmt>` nahrádza riadok z tabuľky rozšírenia `BOOLTHEN` a riadok `<else_body>` sa rozširuje o pravidlo 61. Jednoriadková vetva (`<inline_stmt>`) začína ako príkaz na začiatku riadku, preto nesmie začínať operátorom `-`, `+` ani kľúčovým slovom `if`. Výraz vo vetve `if`-výrazu (`<val_body>`) a hodnota za `return` takto obmedzené nie sú.

\footnotesize

| Neterminál | `if` | `else` | `eol` | `;` | `return` | `id` | `int_lit` | `double_lit` | `str_lit` | `(` | `-` | `+` | `true` | `false` | `!` |
| :-------------- | :---: | :-----: | :----: | :---: | :-------: | :---------: | :--------: | :-----------: | :--------: | :---: | :---: | :---: | :-----: | :------: | :---: |
| `<if_stmt>` | 56 | | | | | | | | | | | | | | |
| `<then_part>` | | | 57 | | 58 | 58 | 58 | 58 | 58 | 58 | | | 58 | 58 | 58 |
| `<then_tail>` | | 59 | 60 | 60 | | | | | | | | | | | |
| `<else_body>` | 46 | | 45 | | 61 | 61 | 61 | 61 | 61 | 61 | | | 61 | 61 | 61 |
| `<inline_stmt>` | | | | | 62 | 63 / 64\* | 64 | 64 | 64 | 64 | | | 64 | 64 | 64 |
| `<ret_value>` | 37 | 38 | 38 | 38 | | 37 | 37 | 37 | 37 | 37 | 37 | 37 | 37 | 37 | 37 |
| `<for_body>` | | | 78 | | 79 | 79 | 79 | 79 | 79 | 79 | | | 79 | 79 | 79 |
| `<if_expr>` | 80 | | | | | | | | | | | | | | |
| `<val_body>` | 82 | | 81 | | | 82 | 82 | 82 | 82 | 82 | 82 | 82 | 82 | 82 | 82 |

\normalsize

\* Rozhodnutie medzi pravidlami 63 a 64 prebieha rovnako ako pri pravidlách 33 a 34 (lookahead $k=2$).

Riadok `<line_rest>` sa rozširuje o $\varepsilon$-pravidlo 83, ktoré platí vo všetkých stĺpcoch $\text{Follow}(\langle\text{stmt\_line}\rangle)$, teda pre `dedent` a pre terminály, ktorými začína príkaz.

## Rozšírenie `CONTROL`: cyklus `for`

Terminál `for` pribúda medzi začiatky príkazov, preto sa stĺpec `for` dopĺňa aj do riadkov `<stmt_lines>` (pravidlo 23), `<else_part>` (pravidlo 44) a `<line_rest>` (pravidlo 83).

| Neterminál | `for` | `id` | `eol` | `if` | `do` | `dedent` | `to` | `until` | `by` |
| :-------------- | :----: | :---: | :----: | :---: | :---: | :-------: | :---: | :------: | :---: |
| `<stmt_lines>` | 23 | | | | | | | | |
| `<stmt_line>` | 65 | | | | | | | | |
| `<for_stmt>` | 66 | | | | | | | | |
| `<for_head>` | | 67 | 68 | | | | | | |
| `<generator>` | | 69 | | | | | | | |
| `<range_op>` | | | | | | | 70 | 71 | |
| `<opt_step>` | | | 73 | 73 | 73 | | | | 72 |
| `<guards>` | | | | 74 | 75 | | | | |
| `<guard_lines>` | | | | 76 | | 77 | | | |

\elandscape
