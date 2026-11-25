Generátor prechádza AST po sémantickej analýze a priamo na stdout vypisuje IFJcode26. Vstupným bodom je funkcia `codegen_generate`.

## Štruktúra výstupu

Program začína hlavičkou `.IFJcode26`, definíciou dvoch globálnych pomocných premenných `GF@$-tmp1` a `GF@$-tmp2` a volaním funkcie označenej `@main`. Po jej návrate sa skočí na koniec programu a vykoná sa `EXIT int@0`. Medzi tým je kód vstavaných a používateľských funkcii a rozšírujúcich metód. Všetky interné náveštia (podmienky, cykly, pomocné skoky) začínajú prefixom `$$`. Identifikátor z IFJ26 nemôže obsahovat znak `$`, takže také návestie sa nikdy nezrazí s názvom používateľskej funkcie.

## Lokálne premenné

Každá jedna funkcia má jeden lokálny rámec a opakované `DEFVAR` v cykle by skončilo chybou interpreta. IFJ26 navyše dovoľuje v podbloku zakryť premennú rovnakého mena. Telo funkcie preto generujeme na dva prechody.

V prvom prechode (`codegen_emit_locals`) prejdeme celý strom a na začiatku funkcie vypíšeme všetky `DEFVAR`. Každá premenná dostane unikátne číslo a v kóde sa volá `meno$číslo`. V druhom prechode (`codegen_generate_statement_list`) generujeme samotné príkazy. Viditeľné premenné držíme v zásobníku `var_stack` (meno, číslo, typ). Pri vstupe do bloku si zapamatáme jeho vrchol a pri odchode ho obnovíme, takže vnorená premenná zakrýva vonkajšiu len počas svojho bloku. Čísla v oboch prechodoch sedia, lebo oba isú stromom v rovnakom poradí.

## Volanie funkcií

Argumenty aj návratové hodnoty idú cez dátový zásobník. Volajúci vyhodnotí argumenty zľava doprava a uloží ich na zásobník. Ak je parameter `Double` a argument `Int`, tak pridá `INT2FLOATS`. Volaná funkcia vytvorí rámec (`CREATEFRAME`, `PUSHFRAME`) a argumenty vyberie v opačnom poradí. Výsledok nechá pred `POPFRAME` a `RETURN` na vrchole zásobnika. Funkcia s typom `UNIT` vracia `nil@nil`. Rovnako sa vráti posledný výraz tela funkcie bez `return`. Na to slúži príkaz `isTail`, ktorý sa aj odovzdáva do vetiev `if`.

## Výrazy

Výrazy sa generujú zásobnikovými inštrukciami (`ADDS`, `SUBS`, `MULS`, `DIVS`, `LTS`, `GTS`, `EQS`, `NOTS`). Pri zmiešaných operandoch `Int` a `Double` sa `Int` prevedie na `Double` cez `INT2FLOATS`. Spájanie reťazcov nemá zásobnikovú verziu, preto operandy berieme ako `GF@$-tmp1` a `GF@$-tmp2`, spojíme ich cez `CONCAT` a výsledok vrátime na zásobnik. Celočíselné delenie používa funckiu `IDIVS`, ktorá zaokruhluje k nule.

## Rozšírenia

- **BOOLTHEN:** operátory `&&` a `||` sa vyhodnocujú skratovo pomocou `JUMPIFEQS`, negácia cez `NOTS`.
- **CONTROL:** `if` ako výraz používa ten istý mechanizmus `isTail`, takže hodnota zvolenej vetvy ostane na zásobniku. Cyklus `for` podporuje rozsahy `to` a `until`, kladný aj záporný krok a stráže. Nulový krok, ktorý nevieme ukončiť pri preklade, sa ukončí cez `EXIT int@40`.
- **FUNEXP:** volanie vo výraze nepotrebuje osobitnú podporu, lebo argumenty aj výsledok idú cez zásobnik.
- **VALMEM, EXTKW:** pri zápise `objekt.člen` sa objekt vyhodnotí ako prvý a cez `CALL` zavolá buď vstavaná funkcia, alebo rozširujúca metóda s návestím `$Typ$názov`. Prijímač metody je prvá hodnota na zásobniku.
- **INTERPOLATEDS:** časti reťazca sa vyhodnocujú postupne, nereťazce sa prevedú cez `$toStr` a výsledok sa spája cez `CONCAT`
- **PARAMLISTS:** pri volaní aj pri výbere paramterov zo zásobnika prechádzame zoznamy podľa `list_index`.