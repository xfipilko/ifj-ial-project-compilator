<!-- Autor: Filip Bambura -->

# Syntaktická analýza

## Návrh a použitá metóda

Syntaktickú analýzu sme rozdelili na dve časti:

* rekurzívny zostup (`parser.c/h`) riadený LL gramatikou pre štruktúru programu a príkazov,

* precedenčnú syntaktickú analýzu (`expr_parser.c/h`) -- výrazy. V LL gramatike je celý výraz zastúpený jedným neterminálom `<expr>`.

Každému neterminálu zodpovedá jedna statická funkcia (napr. `parse_def`, `parse_block`, `parse_if`). Derivačný strom v pamäti nevzniká. Jeho úlohu nahrádza zásobník volaní funkcií a výsledkom analýzy je priamo AST (abstraktný syntaktický strom). Aktuálny token (náhľad o jeden token dopredu) drží štruktúra `Parser` v poli `current`, ktorú si funkcie odovzdávajú ako parameter namiesto globálnej premennej.

## Riešenie odsadenia, koncov riadkov a výhľadu

**Parser** pracuje priamo so syntaktickými tokenmi `eol`, `indent` a `dedent` (`TOKEN_EOL`, `TOKEN_BLOCK_BEG`, `TOKEN_BLOCK_END`), ktoré generuje lexikálny analyzátor (kapitola Lexikálna analýza). Odsadenie, ktoré samo osebe nie je bezkontextové, tak rieši už scanner a LL gramatika pracuje s tokenmi `indent` a `dedent` ako so zátvorkami bez počítania medzier.

Jediné miesto, ktoré nie je LL(1), je rozlíšenie priradenia `id = <expr>` od výrazu začínajúceho identifikátorom. Vyriešili sme ho náhľadom o dva tokeny dopredu pomocou `scanner_peek_token` (podrobnejšie v kapitole o LL gramatike). Koncovú čiarku pred `)` vnútri zátvoriek, kde nevzniká `eol`, parser overuje cez príznak `newline_before` pri tokene. Kontextové slová `to`, `until` a `by` nie sú vyhradené kľúčové slová, preto ich parser rozpoznáva porovnaním textu identifikátora.

## Napojenie na precedenčnú analýzu

Pri netermináli `<expr>` odovzdá rekurzívny zostup ukazovateľ na `current` funkcii `parse_expression`. Tá postaví podstrom `AstExpr` a v `current` nechá prvý token, ktorý už do výrazu nepatrí. Volania funkcií a prístup k členom (`FUNEXP`, `VALMEM`, `EXTKW`) rieši priamo `expr_parser`. Vďaka tomu nevznikajú konflikty na pravej strane priradenia v LL gramatike.

Pri `if`-výrazoch (`CONTROL`) sa oba analyzátory volajú navzájom. Keď `expr_parser` narazí na mieste operandu na `if`, zavolá `parse_if_expr` z `parser.h`. Ten s lokálnou štruktúrou `Parser` spracuje podmienku aj obe povinné vetvy do uzla `AST_EXPR_IF` a vráti riadenie aj nasledujúci token späť. Ak posledná vetva skončí odsadeným blokom (`TOKEN_BLOCK_END`), nenasleduje za ňou `eol`. Parser si preto pamätá typ posledného spotrebovaného tokenu v statickej premennej modulu `last_consumed`, aby vedel riadok ukončiť aj bez `eol`.

## Vnútorná reprezentácia (AST) a riešenie chýb

Funkcia `parser_parse` vracia koreň AST typu `AstProgram` (`ast.h`), ktorý drží zoznam funkcií (`AstFunc`) a blokov `extension` (`AstExtension`) zložených z uzlov príkazov (`AstStmt`) a výrazov (`AstExpr`). Namiesto generovania kódu priamo počas parsovania najprv postavíme celý AST, pretože v **IFJ26** je možné funkciu volať pred jej definíciou a typy premenných sa odvodzujú. Sémantická analýza tak najprv zaregistruje hlavičky funkcií, potom doplní typy do uzlov stromu a nad overeným AST spustí generátor (`codegen_generate`).

Zotavenie z chýb sme neimplementovali, keďže ho zadanie nevyžadovalo. Prvá syntaktická chyba hneď ukončí preklad cez `error_exit` s kódom `2` (`ERR_SYNTAX`). Ak scanner pri načítaní tokenu vráti chybu (`1` -- `ERR_LEX`, `99` -- `ERR_INTERNAL`), parser preklad okamžite ukončí cez `error_exit` s rovnakým kódom.

## Zapracovanie rozšírení

Rozšírenia vo výrazoch (`FUNEXP`, `VALMEM`, `INTERPOLATEDS`) LL gramatiku nemenia. Zvyšné rozšírenia sme doplnili priamo do pravidiel rekurzívneho zostupu (viac v sekcii Rozšírenia jazyka v kapitole LL gramatika):

`BOOLTHEN`: Pridanie typu `Boolean`, voliteľného `else` a reťazenia `else if` bez ďalšieho odsadenia.

`PARAMLISTS`: Uloženie ľubovoľného počtu zoznamov parametrov do jedného zoznamu s indexom `list_index` a počtom `param_list_count` (pre `@main` najviac jeden zoznam).

`CONTROL`: Jednoriadkové vetvy, cyklus `for` s jednoriadkovou aj blokovou hlavičkou a vzájomné volanie cez `parse_if_expr`.

`EXTKW`: Bloky `extension` na najvyššej úrovni uložené v samostatnom zozname v `AstProgram`.
