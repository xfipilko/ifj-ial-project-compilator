# Tabuľka symbolov a sémantická analýza

## 1. Hashovacia tabuľka (TRP-izp)

Podľa pridelenej varianty je tabuľka symbolov postavená nad tabuľkou s rozptýlenými položkami s implicitným zreťazením (TRP-izp). Kolízie sa riešia v samotnom poli (otvorená adresácia), bez zoznamov synonym. Implementácia je v `hashtable.c/h` a je nezávislá od obsahu symbolov: ukladá dvojice (reťazcový kľúč, ukazovateľ na dáta).

### 1.1 Dátová štruktúra

Tabuľka je pole `Table_Item`. Každá položka má kľúč, ukazovateľ na dáta a stav:

| Stav | Význam |
| :--- | :--- |
| `EMPTY` | miesto nebolo nikdy použité, vyhľadávanie sa tu končí |
| `TAKEN` | miesto obsahuje platnú položku |
| `DELETED` | položka bola zmazaná, vyhľadávanie pokračuje ďalej |

Štruktúra `Hash_Table` si pamätá pole, počet uložených prvkov, kapacitu a index aktuálnej veľkosti v poli prvočísel. Vnútorná štruktúra je pred ostatnými modulmi skrytá (v `hashtable.h` je len dopredná deklarácia).

### 1.2 Hashovacia funkcia

Použitá je funkcia djb2: začína sa hodnotou 5381 a pre každý znak kľúča sa počíta `hash = hash * 33 + znak`. Výsledok sa zmenší zvyškom po delení veľkosťou tabuľky. Veľkosť tabuľky je vždy prvočíslo, čo zlepšuje rozloženie kľúčov.

### 1.3 Riešenie kolízií

Pri kolízii sa skúšajú ďalšie miesta lineárne (`(pozícia + 1) mod veľkosť`). Pri vkladaní sa hľadá prvé miesto, ktoré nie je `TAKEN`, pričom sa po ceste kontroluje, či rovnaký kľúč už v tabuľke nie je. Vyhľadávanie končí na prvom `EMPTY` mieste alebo po obehnutí celej tabuľky. Lineárne pridávanie je jednoduché a vo vyrovnávacej pamäti rýchle, ale vytvára zhluky obsadených miest (primárne zhlukovanie). Preto sa tabuľka drží pomerne riedka.

### 1.4 Mazanie

Zmazanie nastaví položku na `DELETED` (nie na `EMPTY`), aby sa neprerušili reťazce kolízií, cez ktoré vedie vyhľadávanie ďalších kľúčov. Pri zmazaní sa uvoľní kľúč aj dáta a zníži sa počet prvkov.

### 1.5 Rehashovanie

Pred vložením sa kontroluje zaplnenie. Ak je počet prvkov aspoň 70 % kapacity, tabuľka sa zväčší na ďalšie prvočíslo z vopred pripraveného poľa (101, 211, 433, 887, 1753, 3511, 7057, 14081, 28163, 56347, 112703; každé je približne dvojnásobok predošlého). Všetky platné položky sa prehashujú do nového poľa a miesta `DELETED` sa pritom zahodia. Kľúče a dáta sa nekopírujú, len sa presúvajú ukazovatele. Ak už väčšie prvočíslo nie je alebo zlyhá alokácia, tabuľka ostane v pôvodnej veľkosti. Najväčšia kapacita (112703) je pre prekladač s dostatočnou rezervou.

### 1.6 Vlastníctvo pamäte

Tabuľka si pri vložení vytvorí vlastnú kópiu kľúča. Dáta, na ktoré ukazuje `data`, musia byť alokované na halde, pretože ich tabuľka pri zmazaní položky a pri `HT_Dispose` uvoľní. Zmazanie a zrušenie tabuľky teda uvoľní kľúče aj dáta.

### 1.7 Rozhranie

| Funkcia | Popis |
| :--- | :--- |
| `HT_Init` | vytvorí prázdnu tabuľku s počiatočnou veľkosťou 101 |
| `HT_InsertItem` | vloží kľúč a dáta, pri existujúcom kľúči vráti `false` |
| `HT_FindItem` | vráti dáta pre kľúč, alebo `NULL` |
| `HT_DeleteItem` | zmaže položku, vráti `false` ak kľúč neexistuje |
| `HT_Dispose` | uvoľní celú tabuľku |

### 1.8 Zložitosť

Zaplnenie tabuľky $\alpha$ nepresiahne približne 0,7. Pri rovnomernom rozložení kľúčov a lineárnom pridávaní je očakávaný počet pokusov:

| Operácia | Priemerný počet pokusov pri $\alpha = 0{,}7$ | Najhorší prípad |
| :--- | :-: | :-: |
| Úspešné vyhľadávanie | približne 2,2 | O(n) |
| Neúspešné vyhľadávanie a vloženie | približne 6,1 | O(n) |

Priemerná zložitosť vloženia, vyhľadania aj mazania je teda O(1), lebo počet pokusov závisí od \(\alpha\), nie od počtu prvkov. Najhorší prípad O(n) nastane, ak sa všetky kľúče zahashujú do jedného zhluku. Rehashovanie stojí O(n), ale vďaka približne dvojnásobnému zväčšovaniu sa jeho cena rozloží na viacero vložení, takže amortizovane ostáva O(1).

## 2. Tabuľka symbolov (symtable)

Tabuľka symbolov je abstraktný dátový typ nad hashovacou tabuľkou z kapitoly 1. Ostatné moduly (sémantická analýza) s ňou pracujú len cez funkcie `symtable_*`. Štruktúra `SymTable` je v `symtable.h` iba predčasne deklarovaná a jej definícia je v `symtable.c`, takže vnútorná reprezentácia je pred ostatnými modulmi skrytá.

### 2.1 Rozsahy platnosti

Každý rozsah platnosti (funkcia, blok `if`, `while`, `for`) má vlastnú hashovaciu tabuľku a ukazovateľ na tabuľku nadradeného rozsahu. Rozsahy tak tvoria strom, ktorého koreň je globálna tabuľka s funkciami.

- **Vloženie** (`symtable_insert`) pracuje len v aktuálnom rozsahu. Ak v ňom meno už existuje, vráti `false`, čo sémantika hlási ako redefiníciu (chyba 4). Rovnaké meno v nadradenom rozsahu vloženie nezablokuje, preto je možné prekrytie (shadowing).
- **Vyhľadanie** (`symtable_search`) začína v aktuálnom rozsahu a pri neúspechu pokračuje cez nadradené rozsahy až po globálny. Prvý nájdený symbol vyhráva, takže vnútorná definícia prekryje vonkajšiu.
- **Vstup a výstup** (`symtable_enter_scope`, `symtable_exit_scope`) vytvoria nový vnorený rozsah, resp. uvoľnia aktuálny a vrátia nadradený.
- **Globálny rozsah** nájde `symtable_get_global`. Používa sa pri odvodzovaní návratového typu funkcie, ktorá je definovaná neskôr.

### 2.2 Uložené údaje

Pre každé meno sa ukladá štruktúra `SymbolData`:

| Pole | Význam |
| :--- | :--- |
| `name`, `type` | meno a dátový typ (pri funkcii návratový typ) |
| `is_const` | `val` a parametre sú nemodifikovateľné |
| `is_initialized` | premenná už dostala hodnotu |
| `is_function`, `decl` | symbol je funkcia a ukazuje na jej definíciu v strome |
| `params`, `param_count`, `any_param` | parametre funkcie, `any_param` je pre `print` a `toStr` |
| `param_list_count` | počet zoznamov parametrov (PARAMLISTS) |
| `body_checked`, `body_in_progress` | odvodzovanie návratového typu a detekcia rekurzie |

Údaje sa pri vložení kopírujú na haldu, takže ukazovateľ vrátený z `symtable_search` ostáva platný aj po zväčšení hashovacej tabuľky. Reťazec `name` tabuľka nekopíruje a patrí stromu programu.

### 2.3 Zložitosť

Vloženie je v priemere O(1). Vyhľadanie je v priemere O(d), kde d je hĺbka vnorenia rozsahov (každý rozsah sa prehľadá v priemere v O(1)). Hĺbka je v bežných programoch malá.

## 3. Sémantická analýza
   kontroly, tabuľka chybových kódov, odvodenie návratového typu
## 4. Rozšírenia
   BOOLTHEN, CONTROL, VALMEM, PARAMLISTS (a EXTKW, ak ho dokončíš)