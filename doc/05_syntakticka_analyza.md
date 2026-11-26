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

## Vnútorná reprezentácia (AST) a riešenie chýb

## Zapracovanie rozšírení
