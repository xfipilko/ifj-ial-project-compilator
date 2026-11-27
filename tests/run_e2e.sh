#!/bin/bash

# Projekt: Prekladac jazyka IFJ26
# Subor: run_e2e.sh
# Autor: Bambura Filip xbambuf00
# Popis: end-to-end testy celeho prekladaca (testy v tests/e2e/)
#
# Kazdy test je subor tests/e2e/<kategoria>/<meno>.ifj26 s hlavickou:
#   // kod: 2        ocakavany navratovy kod prekladaca (viac kodov = uzna sa ktorykolvek)
#   // beh: 57       ocakavany kod interpretu (nepovinne, predvolene 0), len pri kode 0
#   // spec: ...     kapitola specifikacie, z ktorej test vychadza
#   // popis: ...    co test overuje
# Pri kode 0 sa vygenerovany IFJcode26 spusti v interprete ic26int (vstup z <meno>.in,
# ak existuje) a jeho standardny vystup sa porovna s <meno>.output cez diff.
# Pri chybovom kode sa (rovnako ako pri hodnoteni) kontroluje len navratovy kod.
#
# Pouzitie: bash tests/run_e2e.sh [filter]
#   filter       spusti len testy, ktorych cesta obsahuje dany retazec (napr. err_syn)
#   IC26INT      premenna prostredia s cestou k interpretu (inak ic26int v PATH alebo na Merlinovi)

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[0;33m'
NC='\033[0m'

FILTER="${1:-}"
TIMEOUT=5

if [ ! -x "./ifj26" ]; then
  echo -e "${RED}[ERROR]${NC} Spustitelny subor ./ifj26 neexistuje (spusti make)." >&2
  exit 1
fi

# Najdenie interpretu ic26int
INTERPRET=""
if [ -n "${IC26INT:-}" ]; then
  INTERPRET="$IC26INT"
elif command -v ic26int >/dev/null 2>&1; then
  INTERPRET="$(command -v ic26int)"
elif [ -x /pub/courses/ifj/ic26int/linux/ic26int ]; then
  INTERPRET=/pub/courses/ifj/ic26int/linux/ic26int
fi
if [ -z "$INTERPRET" ]; then
  echo -e "${YELLOW}[WARN]${NC} Interpret ic26int nenajdeny, nechybove testy sa preskocia (nastav IC26INT)." >&2
fi

TMP_DIR=$(mktemp -d) || exit 1
trap 'rm -rf "$TMP_DIR"' EXIT

# Precita hodnotu polozky hlavicky (napr. "kod") z prvych riadkov testu
header_value() {
  sed -n "1,10s|^// $1: *||p" "$2" | head -n 1
}

# Zisti, ci sa hodnota $1 nachadza v zozname kodov $2 (oddelene medzerou)
code_in_list() {
  for c in $2; do
    [ "$c" = "$1" ] && return 0
  done
  return 1
}

PASSED=0
FAILED=0
SKIPPED=0

for file in tests/e2e/*/*.ifj26; do
  [ -f "$file" ] || continue
  case "$file" in *"$FILTER"*) ;; *) continue ;; esac

  base="${file%.ifj26}"
  name="${file#tests/e2e/}"
  expected=$(header_value kod "$file")
  expected_run=$(header_value beh "$file")
  [ -z "$expected_run" ] && expected_run=0

  if [ -z "$expected" ]; then
    echo -e "${RED}[FAIL]${NC} $name (chyba hlavicka // kod:)"
    FAILED=$((FAILED + 1))
    continue
  fi

  # Preklad testovaneho programu
  timeout "$TIMEOUT" ./ifj26 <"$file" >"$TMP_DIR/code.ifjc" 2>/dev/null
  actual=$?

  if ! code_in_list "$actual" "$expected"; then
    echo -e "${RED}[FAIL]${NC} $name (prekladac: ocakavany $expected, skutocny $actual)"
    FAILED=$((FAILED + 1))
    continue
  fi

  # Chybovy test: staci spravny kod prekladaca
  if [ "$actual" -ne 0 ]; then
    echo -e "${GREEN}[PASS]${NC} $name (kod $actual)"
    PASSED=$((PASSED + 1))
    continue
  fi

  if [ -z "$INTERPRET" ]; then
    echo -e "${YELLOW}[SKIP]${NC} $name (chyba interpret)"
    SKIPPED=$((SKIPPED + 1))
    continue
  fi

  # Nechybovy test: spustenie v interprete a porovnanie vystupu
  input=/dev/null
  [ -f "$base.in" ] && input="$base.in"
  timeout "$TIMEOUT" "$INTERPRET" -s "$TMP_DIR/code.ifjc" <"$input" >"$TMP_DIR/out.txt" 2>/dev/null
  run_code=$?

  if ! code_in_list "$run_code" "$expected_run"; then
    echo -e "${RED}[FAIL]${NC} $name (interpret: ocakavany $expected_run, skutocny $run_code)"
    FAILED=$((FAILED + 1))
  elif [ -f "$base.output" ] && ! diff -q "$base.output" "$TMP_DIR/out.txt" >/dev/null; then
    echo -e "${RED}[FAIL]${NC} $name (iny vystup)"
    diff "$base.output" "$TMP_DIR/out.txt" | head -n 10
    FAILED=$((FAILED + 1))
  else
    echo -e "${GREEN}[PASS]${NC} $name (kod 0, vystup OK)"
    PASSED=$((PASSED + 1))
  fi
done

echo "----------------------------------------"
echo "Vysledok: $PASSED preslo, $FAILED zlyhalo, $SKIPPED preskocene."
[ "$FAILED" -eq 0 ] && exit 0 || exit 1
