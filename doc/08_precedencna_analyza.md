<!-- Autor: Marek Lupták -->

# Precedenčná analýza výrazov

Výrazy spracúvam pomocou precedenčnej syntaktickej analýzy so zásobníkom, ktorá počas redukcií rovno stavia podstrom výrazu (AST). Riadky precedenčnej tabuľky zodpovedajú najvrchnejšiemu terminálu na zásobníku a stĺpce aktuálnemu vstupnému terminálu. Prázdne políčko znamená syntaktickú chybu (návratový kód 2).

![Precedenčná tabuľka výrazového parsera](PREC_TABLE/prec_table.pdf){ width=96% }

**Význam symbolov v tabuľke:** `.id` označuje prístup k členu alebo volanie metódy (`.id` / `.id(...)`), `u+/-!` unárne operátory, `rel` relačné operátory (`<`, `<=`, `>`, `>=`), `eq` rovnostné operátory (`==`, `!=`), `i` ľubovoľný operand (literál, identifikátor, volanie funkcie alebo `if`-výraz) a `$` dno zásobníka, resp. ukončovač výrazu.

**Redukčné pravidlá:** `E -> i`, `E -> E .id`, `E -> u+/-! E`, `E -> ()` (literál `Unit`), `E -> ( E )`, `E -> E op E`.

## Riešenie neštandardných situácií a rozšírení

- **Unárne verzus binárne `+`/`-` a ukončenie výrazu:** Keďže unárne a binárne `+`/`-` prichádzajú zo skenera ako rovnaké tokeny, sledujem si priebežne kontext, či práve očakávam operand alebo operátor. Rovnaký princíp som využil aj na detekciu konca výrazu bez konca riadku (napríklad pred oddeľovačmi cyklu `for`, strážou `if` alebo pred ďalším príkazom za koncom bloku) – ak po hotovom operande príde ďalší operand, výraz sa čisto ukončí a token ostane hlavnému parseru.
- **Volanie funkcií vo výrazoch (`++FUNEXP`, `++PARAMLISTS`):** Čistá precedenčná tabuľka nevie priamo spracovať zoznam argumentov oddelených čiarkou ani reťazené zoznamy zátvoriek `f(a)(b)`. Vyriešil som to jednotokenovým náhľadom – ak za identifikátorom nasleduje `(`, spracujem všetky jeho zoznamy argumentov mimo tabuľky, pričom pre každý argument vnútri zátvoriek rekurzívne zavolám samotný výrazový parser. V zozname argumentov zároveň kontrolujem koncovú čiarku pred `)`, ktorá je povolená len vtedy, ak pred zátvorkou nasledoval nový riadok. Celé volanie potom vstúpi do precedenčnej analýzy ako jediný operand `i`; volania bez zátvoriek ponechávam ako bežný identifikátor a odlíši ich až sémantická analýza.
- **Členy hodnôt a rozširujúce metódy (`++VALMEM`, `++EXTKW`):** Bodkový prístup som pridal do tabuľky ako ľavoasociatívny postfixový operátor `.id` s najvyššou prioritou. Pri jeho posune na zásobník rovno načítam meno člena a prípadné zoznamy argumentov metódy, vďaka čomu reťazenie typu `a.b(1).c` funguje prirodzene zľava doprava.
- **Podmienka `if` ako výraz (`++CONTROL`):** Pretože sa `if ... then ... else` môže vyskytnúť priamo uprostred výrazu, v prípade `if` na mieste očakávaného operandu odovzdám riadenie späť hlavnému parseru. Ten spracuje hlavičku aj vetvy podmienky a vráti výsledný podstrom, ktorý sa na zásobník uloží ako jeden operand `i`.
- **Vnútorné verzus vonkajšie zátvorky a `()`:** Prázdne zátvorky `()` som vyriešil samostatným redukčným pravidlom na literál typu `Unit`. Aby výrazový parser nespotreboval uzatváraciu zátvorku `)` patriacu vonkajšiemu volaniu funkcie, počítam si hĺbku vnútorne otvorených zátvoriek – ak príde `)` pri nulovej hĺbke, beriem ju ako ukončovač `$` a nechám ju volajúcemu.
- **Zákaz reťazenia relačných operátorov a booleovská logika (`++BOOLTHEN`):** Zákaz zápisov typu `a < b < c` alebo `a == b == c` zabezpečujú prázdne políčka na diagonále pre `rel` a `eq`, pričom `rel` má zámerne vyššiu prioritu než `eq`, aby fungovali zápisy typu `a < b == true`. Rozšírenie `++BOOLTHEN` som doplnil pridaním literálov `true` a `false` medzi operandy `i`, unárneho `!` medzi unárne operátory a ľavoasociatívnych `&&` a `||` s najnižšou prioritou.
