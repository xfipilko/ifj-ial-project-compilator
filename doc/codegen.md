## Generátor kódu

Generátor prechádza AST po sémantickej analýze a priamo na stdout vypisuje IFJcode26. Vstupným bodom je funkcia `codegen_generate`.

## Štruktúra výstupu

Program začína hlavičkou `.IFJcode26`, definíciou dvoch globálnych pomocných premenných `GF@$-tmp1` a `GF@$-tmp2` a volaním funkcie označenej `@main`. Po jej návrate sa skočí na koniec programu a vykoná sa `EXIT int@0`. Medzi tým je kód vstavaných a používateľských funkcií a rozširujúcich metód. Všetky interné návestia (podmienky, cykly, pomocné skoky) začínajú prefixom `$$`. Identifikátor z IFJ26 nemôže obsahovať znak `$`, takže také návestie sa nikdy nezrazí s názvom používateľskej funkcie.

Hodnotu `()` typu `Unit` reprezentujeme v IFJcode26 ako `nil@nil`, pretože špecifikácia jej reprezentáciu nepredpisuje.

## Lokálne premenné

Každá funkcia má jeden lokálny rámec a opakované `DEFVAR` v cykle by skončilo chybou interpreta. IFJ26 navyše dovoľuje v podbloku zakryť premennú rovnakého mena. Telo funkcie preto generujeme na dva prechody.

V prvom prechode (`codegen_emit_locals`) prejdeme celý strom a na začiatku funkcie vypíšeme všetky `DEFVAR`. Každá lokálna premenná dostane unikátne číslo a v kóde sa volá `meno$číslo`. Parametre funkcie príponu nemajú, volajú sa priamo `LF@meno`. V tomto prechode sa definujú aj pomocné premenné cyklu `for` (`$$for_end_N` pre hornú hranicu a `$$for_step_N` pre krok).

V druhom prechode (`codegen_generate_statement_list`) generujeme samotné príkazy. Viditeľné premenné držíme v zásobníku `var_stack` (meno, číslo, typ). Pri vstupe do bloku si zapamätáme jeho vrchol a pri odchode ho obnovíme, takže vnorená premenná zakrýva vonkajšiu len počas svojho bloku. Čísla v oboch prechodoch sedia, lebo oba idú stromom v rovnakom poradí.

## Volanie funkcií

Argumenty aj návratové hodnoty idú cez dátový zásobník. Volajúci vyhodnotí argumenty zľava doprava a uloží ich na zásobník. Ak je parameter `Double` a argument `Int`, pridá `INT2FLOATS`. Volaná funkcia vytvorí rámec (`CREATEFRAME`, `PUSHFRAME`) a argumenty vyberie v opačnom poradí. Výsledok nechá pred `POPFRAME` a `RETURN` na vrchole zásobníka.

Funkcia s návratovým typom `Unit` vždy vracia `nil@nil`. Ostatné funkcie vracajú hodnotu `return`, alebo hodnotu posledného príkazu tela, ktorá ostane na zásobníku. Či je príkaz posledný v tele, určuje parameter `isTail`, ktorý sa odovzdáva aj do vetiev `if`. Príkaz, ktorý nie je posledný, svoju hodnotu zo zásobníka odstráni.

## Výrazy

Výrazy sa generujú zásobníkovými inštrukciami (`ADDS`, `SUBS`, `MULS`, `DIVS`, `LTS`, `GTS`, `EQS`, `NOTS`). Operátory `<=` a `>=` nemajú vlastnú inštrukciu, preto ich skladáme ako negáciu opačného porovnania (`GTS` a `NOTS`, resp. `LTS` a `NOTS`). Unárne mínus vynásobí operand hodnotou `-1`. Pri zmiešaných operandoch `Int` a `Double` sa `Int` prevedie na `Double` cez `INT2FLOATS`. Spájanie reťazcov nemá zásobníkovú verziu, preto operandy vyberieme do `GF@$-tmp1` a `GF@$-tmp2`, spojíme ich cez `CONCAT` a výsledok vrátime na zásobník. Celočíselné delenie používa inštrukciu `IDIVS`, ktorá zaokrúhľuje k nule.

## Vstavané funkcie

Kód vstavaných funkcií sa generuje vždy, ako samostatné funkcie s rovnakou volacou konvenciou ako používateľské funkcie. Funkcie `readInt`, `readDouble`, `readLine` a `readBoolean` používajú inštrukciu `READ` a ak vráti `nil`, nahradia ho hodnotou `0`, `0.0`, prázdnym reťazcom alebo `false`. Funkcia `toStr` zistí typ hodnoty cez `TYPE` a podľa neho použije `INT2STR`, `FLOAT2STR` alebo vráti reťazec `"true"`, `"false"` či `"()"`. Funkcia `print` vypíše hodnotu cez `WRITE`, iba pre `nil` vypíše `()`. Funkcia `subStr` najprv overí všetky podmienky zo zadania a pri chybe ukončí program cez `EXIT int@40`. Funkcia `ord` pri prázdnom reťazci alebo indexe mimo rozsahu vráti `-1`.

## Rozšírenia

- **BOOLTHEN:** operátory `&&` a `||` sa vyhodnocujú skratovo pomocou `JUMPIFEQS`, negácia cez `NOTS`.
- **CONTROL:** `if` ako výraz používa ten istý mechanizmus `isTail`, takže hodnota zvolenej vetvy ostane na zásobníku. Cyklus `for` podporuje rozsahy `to` a `until`, kladný aj záporný krok a stráže. Nulový krok zadaný literálom odhalí už sémantická analýza (chyba 10). Ak krok nie je známy pri preklade, vygenerovaný kód ho overí a pri nule ukončí program cez `EXIT int@40`.
- **FUNEXP:** volanie vo výraze nepotrebuje osobitnú podporu, lebo argumenty aj výsledok idú cez zásobník.
- **VALMEM, EXTKW:** pri zápise `objekt.člen` sa objekt vyhodnotí ako prvý a cez `CALL` sa zavolá buď vstavaná funkcia, alebo rozširujúca metóda s návestím `$Typ$názov`. Pomocná funkcia pre člen `floor` nie je vstavanou funkciou IFJ26, preto má návestie `$$floor`, aby sa nezrazila s používateľskou funkciou `floor`. Príjemca sa na zásobník vloží ako prvý, takže metóda ho vyberá až po svojich parametroch.
- **INTERPOLATEDS:** začína sa prázdnym reťazcom, časti reťazca sa vyhodnocujú postupne, nereťazcové hodnoty sa prevedú cez `$toStr` a výsledok sa spája cez `CONCAT`.
- **PARAMLISTS:** pri volaní aj pri výbere parametrov zo zásobníka prechádzame zoznamy podľa `list_index`.
