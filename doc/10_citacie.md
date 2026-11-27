<!-- Autor: Filip Bambura -->

# Citácie

**[1]** ONDRYÁŠ, Ondřej a KŘIVKA, Zbyněk. *Zadání projektu z předmětů IFJ a IAL* [online]. Brno: FIT VUT v Brně, 2026, revize z 8. 10. 2026 [cit. 2026-11-27].

**[2]** ONDRYÁŠ, Ondřej a KŘIVKA, Zbyněk. *Specifikace jazyků IFJ26 a IFJcode26* [online]. Brno: FIT VUT v Brně, 2026, revize z 11. 10. 2026 [cit. 2026-11-27].

**[3]** MEDUNA, Alexander a LUKÁŠ, Roman. *Formální jazyky a překladače: přednáškové slajdy* [online]. Brno: FIT VUT v Brně, 2026 [cit. 2026-11-27]. *(Algoritmy Empty, First, Follow, Predict, syntaktická analýza zhora nadol, precedenčná analýza a syntaxou riadený preklad.)*

**[4]** BURGETOVÁ, Ivana a HRANICKÝ, Radek. *Algoritmy (IAL): 6. přednáška -- Vyhledávací tabulky III* [online]. Brno: FIT VUT v Brně, 2026 [cit. 2026-11-27]. *(Tabuľka s rozptýlenými položkami s implicitným zreťazením.)*

**[5]** ONDRYÁŠ, Ondřej. Odpověď 4.1. In: *Jednorádková těla v rozšíření CONTROL* [online]. Diskusní fórum předmětu IFJ, Moodle FIT VUT v Brně, 7. 11. 2026 [cit. 2026-11-27].

**[6]** BERNSTEIN, Daniel J. djb2. In: YIGIT, Ozan. *Hash Functions* [online]. York University [cit. 2026-11-27]. Dostupné z: <http://www.cse.yorku.ca/~oz/hash.html> *(Hašovacia funkcia použitá v `hashtable.c`.)*

**[7]** *Understanding this hash function* [online]. Reddit, r/C_Programming [cit. 2026-11-27]. Dostupné z: <https://www.reddit.com/r/C_Programming/comments/2syijd/understanding_this_hash_function/> *(Vysvetlenie princípu hašovacej funkcie djb2.)*

## Využitie nástrojov umelej inteligencie

Pri vývoji a príprave dokumentácie boli čiastočne využité nástroje umelej inteligencie. Pri úpravách kódu a dokumentácie je presný rozsah pomoci a použité prompty uvedený priamo v komentároch jednotlivých súborov. Analýza zadania, ladenie a inline návrhy nástroja GitHub Copilot sa neviažu na konkrétny súbor, preto v komentároch uvedené nie sú.

| Nástroj / model | Použitie | Súbory |
| :--- | :--- | :--- |
| Gemini 3.8 Flash, Gemini 4 Hydrogen | pomocné funkcie, štruktúrovanie a refaktorovanie, debugging, kontrola okrajových prípadov, prázdna kostra `switch(state)`, formátovanie Markdownu | `parser.c`, `ast.c`, `scanner.c/h`, `str.c/h`, `error.c/h`, `main.c`, `.md` |
| Gemini Flash | návrh riešenia prekrývania lokálnych premenných a formátu interných návestí | `codegen.c` |
| Claude Sonnet 5 / 5.5, Claude Opus 5.5 (Claude Code) | doplnenie a úprava komentárov, čiastkové refaktorovanie, pomoc s rozšírením `EXTKW`, hľadanie a oprava chýb pri generovaní kódu pre rozšírenia | `parser.c/h`, `ast.c/h`, `codegen.c` |
| Claude (Anthropic) | konzultácia postupu, kontrola kódu a hľadanie chýb, návrh rozšírení, preusporiadanie súboru a komentáre | `semantic.c` |
| GitHub Copilot / Copilot Pro (inline návrhy) | dopĺňanie kódu a pomoc s komentármi | celý projekt |
| Claude Fable 5.2, Claude Opus 5.5, Gemini 4 Carbon, Gemini 4 Neon | analýza zadania, špecifikácie a podkladov predmetu, analýza kódu a ladenie (debug) | celý projekt |