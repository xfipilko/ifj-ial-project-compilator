CC ?= gcc
CFLAGS = -Wall -Wextra -std=c11 -pedantic -g
TARGET = ifj26
SRCS = $(wildcard src/*.c)
HDRS = $(wildcard src/*.h)

.PHONY: build all clean test check build-check

build: $(TARGET)

all: build

$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

check:
	clang-format --dry-run --Werror $(SRCS) $(HDRS)
	cppcheck --enable=warning,performance,portability --error-exitcode=1 $(SRCS)

build-check: check build

clean:
	rm -f $(TARGET)

test: build
	@bash tests/run_tests.sh
