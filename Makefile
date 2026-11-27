# Projekt: Prekladac jazyka IFJ26
# Subor: Makefile
# Autor: Luptak Marek xluptam00
# Popis: Preklad projektu, staticka kontrola kodu (clang-format, cppcheck) a spustenie testov
#
# Vyuzitie AI nastrojov:
# - Nastroj/modely: GitHub Copilot Pro (rozne modely)
#   Ucel: predovsetkym In-line suggestions pri pisani Makefile a uprave komentarov
#         (bez explicitnych promptov / rozne kratke prompty).
# - Nastroj/model: Gemini 3.8 Flash
#   Ucel: debugging cielov prekladu a konzultacia prepinacov pre server Merlin (rozne prompty).

# Konfiguracia prekladaca a zoznam zdrojovych suborov
#>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
CC ?= gcc
CFLAGS = -Wall -Wextra -std=c11 -pedantic -g
TARGET = ifj26
SRCS = $(wildcard src/*.c)
HDRS = $(wildcard src/*.h)

.PHONY: build all clean test check build-check
#<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

# Preklad vysledneho binarneho suboru (predvoleny ciel)
#>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
build: $(TARGET)

all: build

$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)
#<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

# Kontrola kvality kodu, cistenie a automaticke testy
#>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
check:
	clang-format --dry-run --Werror $(SRCS) $(HDRS)
	cppcheck --enable=warning,performance,portability --error-exitcode=1 $(SRCS)

build-check: check build

clean:
	rm -f $(TARGET)

test: build
	@bash tests/run_tests.sh
#<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
