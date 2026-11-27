#!/bin/bash

# Projekt: Prekladac jazyka IFJ26
# Subor: run_tests.sh
# Autor: Luptak Marek xluptam00
# Popis: Automatizovany end-to-end testovaci skript pre prekladac ifj26 (s volitelnym valgrindom)
#
# Vyuzitie AI nastrojov:
# - Nastroj/modely: GitHub Copilot Pro (rozne modely)
#   Ucel: predovsetkym In-line suggestions pri pisani skriptu a uprave komentarov
#         (bez explicitnych promptov / rozne kratke prompty).
# - Nastroj/model: Gemini 3.8 Flash
#   Ucel: debugging bash podmienok, mapovania navratovych kodov a integracie valgrindu (rozne prompty).

# Definicia farieb pre prehladnejsi vystup
#>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m' # Reset farby
#<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

# Spracovanie argumentov a kontrola dostupnosti valgrindu a binarky
#>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
USE_VALGRIND=0
if [ "$#" -gt 1 ]; then
  echo -e "${RED}[ERROR]${NC} Prilis vela argumentov. Pouzitie: $0 [--valgrind]" >&2
  exit 1
elif [ "$#" -eq 1 ]; then
  if [ "$1" = "--valgrind" ]; then
    USE_VALGRIND=1
  else
    echo -e "${RED}[ERROR]${NC} Neznamy parameter '$1'. Pouzitie: $0 [--valgrind]" >&2
    exit 1
  fi
elif [ "${VALGRIND:-0}" = "1" ]; then
  USE_VALGRIND=1
fi

#==================================================
# Overenie pritomnosti valgrindu a vytvorenie docasneho logu
VALGRIND_LOG=""
if [ "$USE_VALGRIND" -eq 1 ]; then
  if ! command -v valgrind >/dev/null 2>&1; then
    echo -e "${RED}[ERROR]${NC} valgrind nie je nainstalovany." >&2
    exit 1
  fi
  VALGRIND_LOG=$(mktemp) || exit 1
  trap 'rm -f "$VALGRIND_LOG"' EXIT
fi

#==================================================
# Kontrola existencie spustitelneho prekladaca
if [ ! -x "./ifj26" ]; then
  echo -e "${RED}[ERROR]${NC} Spustitelny subor ./ifj26 neexistuje." >&2
  exit 1
fi
#<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

# Spustenie testov z adresara tests/inputs a kontrola navratovych kodov
#>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
PASSED=0
TOTAL=0

for file in tests/inputs/*/*.ifj26; do
  # Skontroluje, ci ide o regularny subor a zvysi celkovy pocet testov
  [ -f "$file" ] || continue
  TOTAL=$((TOTAL + 1))

  #==================================================
  # Urcenie ocakavaneho navratoveho kodu podla nazvu a kategorie suboru
  case "$file" in
  *00_valid*) EXPECTED=0 ;;
  *01_lexical/valid_*) EXPECTED=0 ;;
  *01_lexical*) EXPECTED=1 ;;
  *02_syntax*) EXPECTED=2 ;;
  *04_codegen*) EXPECTED=0 ;;
  *05_expr*err* | *05_expr*invalid*) EXPECTED=2 ;;
  *05_expr*) EXPECTED=0 ;;
  *semantic*err3* | *semantic*01* | *semantic*undef*) EXPECTED=3 ;;
  *semantic*err4* | *semantic*02* | *semantic*redef*) EXPECTED=4 ;;
  *semantic*err5* | *semantic*03* | *semantic*param* | *semantic*bad_params*) EXPECTED=5 ;;
  *semantic*err6* | *semantic*04* | *semantic*type* | *semantic*mismatch*) EXPECTED=6 ;;
  *semantic*err7* | *semantic*05_vval* | *semantic*07* | *semantic*vval* | *semantic*mutab*) EXPECTED=7 ;;
  *semantic*err10* | *semantic*10* | *semantic*other*) EXPECTED=10 ;;
  *03_semantic*) EXPECTED=3 ;;
  *) EXPECTED=0 ;;
  esac

  #==================================================
  # Spustenie prekladaca ifj26 a zachytenie navratoveho kodu (volitelne pod valgrindom)
  if [ "$USE_VALGRIND" -eq 1 ]; then
    valgrind --quiet --leak-check=full --errors-for-leak-kinds=definite,indirect,possible \
      --error-exitcode=199 --log-file="$VALGRIND_LOG" ./ifj26 <"$file" >/dev/null 2>&1
    ACTUAL=$?
  else
    ./ifj26 <"$file" >/dev/null 2>&1
    ACTUAL=$?
  fi

  #==================================================
  # Porovnanie skutocneho navratoveho kodu s ocakavanym a vypis vysledku
  if [ "$ACTUAL" -eq "$EXPECTED" ]; then
    echo -e "${GREEN}[PASS]${NC} $file (kod $ACTUAL)"
    PASSED=$((PASSED + 1))
  else
    echo -e "${RED}[FAIL]${NC} $file (Ocakavany: $EXPECTED, Skutocny: $ACTUAL)"
    if [ "$USE_VALGRIND" -eq 1 ] && [ "$ACTUAL" -eq 199 ] && [ -s "$VALGRIND_LOG" ]; then
      cat "$VALGRIND_LOG" >&2
    fi
  fi
done
#<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

# Finalne zhrnutie vysledkov testov
#>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
echo "----------------------------------------"
echo "Vysledok: $PASSED / $TOTAL testov preslo."
[ "$PASSED" -eq "$TOTAL" ] && exit 0 || exit 1
#<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
