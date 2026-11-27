<!-- Autor: Marek Lupták -->

# Lexikálna analýza

Lexikálny analyzátor som navrhol ako deterministický konečný automat (DKA) s pravidlom najdlhšej zhody, ktorý načítava zdrojový program zo štandardného vstupu a po jednom vydáva tokeny. Kvôli čitateľnosti pri tlači na formát A4 je automat rozdelený na dva samostatné diagramy na nasledujúcich stranách, ktoré zdieľajú spoločný počiatočný stav `STATE_START` (jednoduchý okraj označuje nekoncový stav, dvojitý okraj koncový stav prijímajúci token).

## Odchýlky od čistého DKA a riešenie problematických situácií

- **Odsadenie a bloky (`INDENT`):** Keďže jazyk IFJ26 vymedzuje bloky odsadením, čistý konečný automat na sledovanie úrovní vnorenia nestačí. Doplnil som preto zásobník úrovní odsadenia a počítadlo uzatváraných blokov – pri zväčšení odsadenia vydám token začiatku bloku, pri zmenšení postupne uzavriem všetky opustené bloky a pri neplatnej úrovni alebo tabulátore na začiatku neprázdneho riadku nahlásim lexikálnu chybu. Prázdne riadky preskakujem, aby parser nedostal dva konce riadku za sebou.
- **Konce riadkov v zátvorkách a koncová čiarka (`++FUNEXP`, `++PARAMLISTS`, `++EXTKW`):** Vnútri okrúhlych zátvoriek počítam hĺbku ich vnorenia, potláčam vydávanie koncov riadkov a na pokračovacom riadku overujem, že má väčšie odsadenie než začiatok logického riadku (rovnaké odsadenie povoľujem len pre samotnú uzatváraciu zátvorku `)`, inak vraciam syntaktickú chybu 2). Pri tokene si zároveň značím, či pred ním bol v zátvorkách nový riadok, aby parser vedel povoliť koncovú čiarku pred `)`.
- **Interpolované reťazce (`++INTERPOLATEDS`):** Pri zápise `s"` alebo `s"""` sa jeden vstupný reťazec musí rozložiť na postupnosť viacerých tokenov (textové úseky, zreťazenie `+`, prevod na reťazec a vložené premenné `$id` či výrazy `${výraz}`). Vyriešil som to zásobníkom kontextov interpolácie (pre podporu vnorenia) a frontou čakajúcich tokenov, z ktorej skener postupne vracia rozložené tokeny bez nutnosti meniť hlavný parser. Znak `}` je pritom platný iba vnútri `${...}`, kde ukončí vložený výraz a vráti skener späť do čítania zvyšku reťazca.
- **Vnorené a viacriadkové blokové komentáre:** Vnorené blokové komentáre `/* ... */` nie sú regulárny jazyk, preto ich hĺbku sledujem počítadlom vnorenia. Zároveň si značím, či blokový komentár obsahoval koniec riadku – v takom prípade sa správa ako koniec riadku a za `*/` už na tom istom riadku nesmie nasledovať žiaden token okrem medzier alebo ďalšieho komentára.
- **Kľúčové slová, čísla a náhľad dopredu:** Kľúčové slová nerozpisujem do samostatných vetiev DKA, ale rozlišujem ich porovnaním až po načítaní celého identifikátora (samotné `_` vydávam ako osobitný token). Pri bodke za celým číslom bez nasledujúcej číslice (napr. `1.toString` pre `++VALMEM` a `++EXTKW`) vrátim bodku späť do vstupu, aby ostala pre ďalší token. Pri desatinných číslach kontrolujem platnosť prípony `d`/`D` aj pretečenie rozsahu a pri `@main` overujem, že nenasleduje písmeno, číslica ani `_`. Pre potreby parsera som navyše pridal jednotokenový náhľad bez spotrebovania vstupu.

```{=latex}
\begin{landscape}
```

![Konečný automat lexikálneho analyzátora – operátory, identifikátory a komentáre](DKA/DKA.pdf){ width=98% }

![Konečný automat lexikálneho analyzátora – reťazcové a číselné literály](DKA/DKA_additional.pdf){ width=98% }

```{=latex}
\end{landscape}
```
