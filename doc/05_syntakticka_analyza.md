<!-- Autor: Filip Bambura -->

# Syntaktická analýza

## Návrh a použitá metóda

Syntakticku analyzu sme rozdelili na dve casti:

* rekurzivny zostup (`parser.c/h`) riadeny LL gramatikou pre strukturu programu a prikazv

* precedencnu syntakticku analyzi (`expr_parser.c/h`) - vyrazy. V LL gramatike je cely vyraz zazsutpny jednym neterminalom `<expr>`.

Kazdemu neterminalu zodpoveda jedna staticka funkcia (napr. `parse_def`, `parse_block`, `parse_if`). Derivacny strom v pamatika nevznika. Jeho ulohou nahradza zasobnik volani funkcii a vysledkom analyzy je priamo AST (abstrakny syntakticky strom). Aktualny token (nahlad o jeden token dopredu) drzi struktura `Parser` v poli `current`, ktoru si funkcie odovzdavaju ako parameter namiesto globalnej premennej.

## Riešenie odsadenia, koncov riadkov a výhľadu

**Parser** spracuje priamo so syntaktickymi tokenmi `eol`, `indent` a `dedent` (`TOKEN_EOL`, `TOKEN_BLOCK_BEG`, `TOKEN_BLOCK_END`), ktore generuje lexikalny analyzator (kapitola lexikalna analyza). Vdaka tomu zostava LL gramatika bezkontextova a bloky sa spracuvaju ako zatvorky bez pocitania medzier.

Jedine miesto, ktore nieje LL(1), je rozlisenie priradenia `id = <expr>` od vyrazu zacinajuceho identifikatorom. Vyriesili sme ho nahladom o dva tokeny dopredu pomocou `scanner_peek_token` (podrobnejsie v kapitole o LL gramatike). Koncovu ciarku pred `)` vnutri zatvoriek, kde nevzika `eol`, arser overuje cez flag `newline_before` pri tokene. Kontextove slova `to`, `until` a `by` niesu vyhradene klucove slova, preto ich parser rozpoznava porovnanim textu indetifikatora.

## Napojenie na precedenčnú analýzu

Pri neterminali `<expr>` odovzda rekurzivny zostup ukazovatel na `current` funkcii `parse_expression`. Ta postavi podstrom `AstExpr` a v `current` necha prvy token, ktory uz do vyrazu nepatri. Volania funkcii a pristup k clemom (`FUNEXP`, `VALMEM`, `EXKTW`) riesi priamo `expr_parser`. Vdaka tomu nevznikaju konflikty na pravej strane priradenia v LL gramatike.

Pri `if`-vyrazoch (`CONTROL`) sa oba analyzatory volaju navzdajom. Ked `expr_parser` narazi na mieste operandu na `if`, zavola `parse_if_exrp` z `parser.h`. Ten s lokalnou strukturou `Parser` spracuje podmienku aj obe povinne vervy do uzla `AST_EXPR_IF` a vrati riadenie aj nasledujuce token spat. Ak posledna vetva skonci odsadenym blokom (`TOKEN_BLOCK_END`), nasleduje za nou `eol`. Parser si preto pamata posledny spotrebovany token v `last_consumed` aby vedel riadok ukoncit aj bez `eol`.

## Vnútorná reprezentácia (AST) a riešenie chýb

Funkcia `parser_parse` vracia koren AST tupu `ASTProgram` (ast.h), ktory drzi zoznam funkcii (`ASTFunc`) a blokov `extension` *astextension) zlozenych uzlov prikazov (`AStmtStmt`) a vyraz (`astexpr`). Namiesto generovania kodu priamo pocas parsovania najprv postavime cely AST, pretoze v **IFJ26** je mozne funkciu volat pred jej definiciou a typy premennych sa odvodzuju. Sematicka analyza tak najprv zaregistruje hlavicky funkcii, potom doplni typy do uzlov stromu a nad overenym AST spusti generator (`codegen_generate`).

Zotavenie z chyv sme neimplementovali, kedze ho zadanie nevyzdavalo. Prva syntaticka chyba hned ukonci preklad cez `error_exit` s kodom `2` (`ERR_SYNTAX`). Chyby vratene zo scannera (`1` - `ERR_LEX`, `99` - `ERR_INTERNAL`) parser hned posuva dalej.
 
## Zapracovanie rozšírení

Rozsirenia vo vyrazoch (`FUNEXP`, `VALMEM`, `INTERPOLATEDS`) LL gramatiku nemnia. Zvysne rozsnirenia sme doplnili priamo do pravideil rekurzivneho zostupu (viac v sekcii 7 kapitoly 6.):

`BOOLTHEN`: Pridanie typu `Boolean`, voltelneho `else` a retazenia `esle if` bez dalsieho odsadenia.

`PARAMLISTS`: Ulozene lubovolneho poctu zoznamov parametrov do jedneho zoznamu s indexom `list_index` a poctom `param_list_count` (pre `@main` najviac jeden zoznam).

`CONTROL`: jednoriadkove vetvy, cyklus `for` s jednoriadkovou aj blokovou hlabickou a vzjomne volanie cez `parse_if_expr`. 

`EXKTW`: bloky `extension` na najvyssej urvoni ulozene v samostatnom zozname v `AstProgram`.