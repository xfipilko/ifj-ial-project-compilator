#! /bin/bash

#Definicia farieb pre prehladnejsi vystup
GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m' # No Color

PASSED=0
TOTAL=0

#for every test file in the tests/inputs directory, run the ifj26 compiler and check the exit code
for file in tests/inputs/*/*.ifj26; do
  #check if the file exists ,is a regular file and increment the total number of tests
  [ -f "$file" ] || continue
  TOTAL=$((TOTAL + 1))

  #case statement to determine the expected exit code based on the file name
  case "$file" in
  *00_valid*) EXPECTED=0 ;;
  *01_lexical*) EXPECTED=1 ;;
  *02_syntax*) EXPECTED=2 ;;
  *03_semantic*) EXPECTED=3 ;;
  *) EXPECTED=0 ;;
  esac

  #run the ifj26 compiler and capture the exit code
  ./ifj26 <"$file" >/dev/null 2>&1
  ACTUAL=$?

  #compare the actual exit code with the expected exit code and print the result
  if [ "$ACTUAL" -eq "$EXPECTED" ]; then
    #print the success message in green
    echo -e "${GREEN}[PASS]${NC} $file (kod $ACTUAL)"
    PASSED=$((PASSED + 1))
  else
    #print the failure message in red
    echo -e "${RED}[FAIL]${NC} $file (Ocakavany: $EXPECTED, Skutocny: $ACTUAL)"
  fi
done

#final summary of the test results
echo "----------------------------------------"
echo "Vysledok: $PASSED / $TOTAL testov preslo."
[ "$PASSED" -eq "$TOTAL" ] && exit 0 || exit 1
