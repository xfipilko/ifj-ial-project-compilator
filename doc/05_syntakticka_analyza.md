<!-- Autor: Filip Bambura -->

# Syntaktická analýza

## Návrh a použitá metóda

Syntakticku analyzu sme rozdelili na dve casti:

* rekurzivny zostup (`parser.c/h`) riadeny LL gramatikou pre strukturu programu a prikazv

* precedencnu syntakticku analyzi (`expr_parser.c/h`) - vyrazy. V LL gramatike je cely vyraz zazsutpny jednym neterminalom `<expr>`.

Kazdemu neterminalu zodpoveda jedna staticka funkcia (napr. `parse_def`, `parse_block`, `parse_if`). Derivacny strom v pamatika nevznika. Jeho ulohou nahradza zasobnik volani funkcii a vysledkom analyzy je priamo AST (abstrakny syntakticky strom). Aktualny token (nahlad o jeden token dopredu) drzi struktura `Parser` v poli `current`, ktoru si funkcie odovzdavaju ako parameter namiesto globalnej premennej.

## Riešenie odsadenia, koncov riadkov a výhľadu

## Napojenie na precedenčnú analýzu

## Vnútorná reprezentácia (AST) a riešenie chýb

## Zapracovanie rozšírení
