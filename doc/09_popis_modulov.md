<!-- Autor: Filip Bambura, Marek Lupták, Aleš Gruber -->

# Popis modulov

| Modul | Popis |
| :------- | :------------------------------- |
| `main.c` | Riadi poradie fáz prekladu a pri chybe aj na konci uvoľní AST a tabuľku symbolov. |
| `scanner.c/h` | Konečný automat, ktorý zo zásobníka úrovní odsadenia generuje tokeny začiatku a konca bloku a dopredný náhľad zabezpečuje vyrovnávacou pamäťou tokenov. |
| `str.c/h` | Dynamický reťazec s počiatočnou kapacitou 8 znakov, ktorá sa pri zaplnení zdvojnásobí. |
| `error.c/h` | Funkcia `error_exit` vypíše hlásenie na `stderr` a ukončí program s daným návratovým kódom. |
| `parser.c/h` | Rekurzívny zostup podľa LL gramatiky, ktorý počas analýzy priamo stavia AST. |
| `expr_parser.c/h` | Precedenčná analýza výrazov s dynamicky zväčšovaným zásobníkom, ktorá pri redukciách vytvára uzly `AstExpr`. |
| `ast.c/h` | Uzly AST prepojené do jednosmerných zoznamov cez ukazovateľ `next`. |
| `hashtable.c/h` | TRP s otvorenou adresáciou a lineárnym hľadaním, hashovacou funkciou djb2 a zväčšením na ďaľšie prvočíslo pri zaplnení nad 70%. |
| `symtable.c/h` | Každý rozsah platnosti má hashovaciu vlastnú tabuľku s ukazovateľom na nadradený rozsah, v ktorom pokračuje vyhľadávanie. |
| `semantic.c/h` | Najprv zaregistruje všetky funkcie, aby šlo volať aj neskôr definované, a potom kontroluje telá funkcií a dopĺňa typy výrazov do AST. |
| `codegen.c/h` | Generuje zásobníkový kód IFJcode26, pričom lokálne premenné definuje vopred a prekrytým premenným dáva unikátnu príponu. |
