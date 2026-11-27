<!-- Autor: Filip Bambura -->

<!-- 
AI pomoc: Prepis autorského návrhu gramatiky a tabuľky do vizuálne upraveného Markdownu a oprava diakritiky.
Nástroj/Model: Gemini 3.8 Flash - Antigravity
Prompt: "Pozri si subory Temp/gramatika.md a Temp/tabulka.md a prepis subory to vizualne pekneho markdown, oprav diaktritiku a formatovanie, navrh nemen. V castiach oznacenych ako 'pouzi latex', pouzi na vykreslenie vyrazov inline latex. Zachovaj povodne sekcie. Na zaciatok dokumentu daj html komentar do ktoreho napises, ze si pomohol s formatovanim tabulky, ze bol pouzity model 3.8 flash a napises doslovny prepis tohoto promptu, v mojom prompte mas zakazane cokolvek menit. Mas zaroven zakaze menit akukolvek strukturu navrhu."
-->

# LL tabuľka pre syntaktickú analýzu

Riadky tabuľky zodpovedajú neterminálnym symbolom $A \in N$ a stĺpce terminálnym symbolom $a \in T \cup \{\$\}$. V každom políčku $\alpha(A, a)$ je uvedené číslo pravidla z `ll_gramatika.md`, pre ktoré platí $a \in \text{Predict}(A \to \alpha)$. Prázdne políčko znamená syntaktickú chybu (návratový kód 2).

Pre prehľadnosť na formáte A4 je tabuľka rozdelená na logické celky, pričom v každej časti sú uvedené len tie stĺpce terminálov, ktoré v daných riadkoch obsahujú aspoň jedno pravidlo. Terminály, ktoré sa nachádzajú len vo vnútri pravej strany jedného pravidla (`then`, `do`, `.`, `*`), parser priamo overí a spotrebuje počas vykonávania daného pravidla.

---

## 1. Program, definície funkcií a parametre

| Neterminál | `import` | `@main` | `def` | `id` | `(` | `)` | `,` | `:` | `=` | `eol` | `int_lit` | `double_lit` | `str_lit` | `-` | `+` | `$` |
| :--- | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: |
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

---

## 2. Dátové typy

| Neterminál | `Int` | `Double` | `String` | `Unit` | `Boolean` |
| :--- | :-: | :-: | :-: | :-: | :-: |
| `<type>` | 14 | 15 | 16 | 17 | 41 |

*(Stĺpec `Boolean` s pravidlom 41 platí pre rozšírenie `BOOLTHEN`.)*

---

## 3. Bloky a príkazy

| Neterminál | `indent` | `dedent` | `val` | `var` | `return` | `if` | `while` | `id` | `int_lit` | `double_lit` | `str_lit` | `(` | `-` | `+` | `:` | `=` | `;` | `eol` |
| :--- | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: |
| `<block>` | 22 | | | | | | | | | | | | | | | | | |
| `<stmt_lines>` | | 24 | 23 | 23 | 23 | 23 | 23 | 23 | 23 | 23 | 23 | 23 | | | | | | |
| `<stmt_line>` | | | 25 | 25 | 25 | 26 | 27 | 25 | 25 | 25 | 25 | 25 | | | | | | |
| `<line_rest>` | | | | | | | | | | | | | | | | | 28 | 29 |
| `<simple_stmt>` | | | 30 | 31 | 32 | | | 33 / 34\* | 34 | 34 | 34 | 34 | | | | | | |
| `<opt_type>` | | | | | | | | | | | | | | | 35 | 36 | | |
| `<ret_value>` | | | | | | | | 37 | 37 | 37 | 37 | 37 | 37 | 37 | | | 38 | 38 |
| `<if_stmt>` | | | | | | 39 | | | | | | | | | | | | |
| `<while_stmt>` | | | | | | | 40 | | | | | | | | | | | |

\* **Rozhodnutie v bunke `[<simple_stmt>, id]`:** Pri tokene `id` na začiatku jednoduchého príkazu sa parser pozrie na nasledujúci token (lookahead o 1 token dopredu). Ak nasleduje `=`, použije sa pravidlo **33** (`<simple_stmt> → id = <expr>`). Ak nasleduje iný token, použije sa pravidlo **34** (`<simple_stmt> → <expr>`) a spracovanie prevezme precedenčná analýza.

*Poznámka k stĺpcom `-` a `+`:* Keďže podľa špecifikácie (sekcia 1.2) logický riadok nemôže začínať operátorom, bunky pre `-` a `+` sú v riadkoch `<stmt_lines>`, `<stmt_line>` a `<simple_stmt>` prázdne (syntaktická chyba 2). Za kľúčovým slovom `return` (`<ret_value>`) a za `=` v tele funkcie (`<func_body>`) sú unárne operátory povolené.

---

## 4. Rozšírenie `BOOLTHEN`

Riadok `<if_stmt>` nahrádza riadok z tabuľky 3. Do stĺpcov začiatku výrazu v tabuľkách 1 a 3 sa pri aktivovanom rozšírení `BOOLTHEN` pridávajú aj terminály `true`, `false` a `!` (s rovnakými pravidlami ako pre `int_lit`).

| Neterminál | `if` | `else` | `eol` | `dedent` | `val` | `var` | `return` | `while` | `id` | `int_lit` | `double_lit` | `str_lit` | `(` | `true` | `false` | `!` |
| :--- | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: |
| `<if_stmt>` | 42 | | | | | | | | | | | | | | | |
| `<else_part>` | 44 | 43 | | 44 | 44 | 44 | 44 | 44 | 44 | 44 | 44 | 44 | 44 | 44 | 44 | 44 |
| `<else_body>` | 46 | | 45 | | | | | | | | | | | | | |

---

## 5. Rozšírenia `PARAMLISTS` a `EXTKW`

Riadky `<top_list>` a `<def>` nahrádzajú príslušné riadky z tabuľky 1.

| Neterminál | `@main` | `def` | `extension` | `(` | `:` | `=` | `dedent` | `$` |
| :--- | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: |
| `<top_list>` | 3 | 3 | 51 | | | | | 4 |
| `<def>` | 47 | 48 | | | | | | |
| `<param_lists>` | | | | 49 | 50 | 50 | | |
| `<extension>` | | | 52 | | | | | |
| `<methods>` | | 53 | | | | | 54 | |
| `<method>` | | 55 | | | | | | |
