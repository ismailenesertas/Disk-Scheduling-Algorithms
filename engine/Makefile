# Windows (MSYS2): mingw32-make test
# Linux:           make test

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude

ifeq ($(OS),Windows_NT)
  EXE = .exe
endif

SRC = src/sim_alloc.c src/sim_common.c src/validation.c src/metrics.c \
      src/fcfs.c src/sstf.c src/scan.c src/cscan.c src/look.c src/clook.c

TEST_SRC = tests/test_framework.c tests/test_main.c \
           tests/test_fcfs.c tests/test_sstf.c tests/test_scan.c tests/test_cscan.c \
           tests/test_look.c tests/test_clook.c

HEADERS = $(wildcard include/*.h) $(wildcard tests/*.h)

TEST_BIN = bin/test_runner$(EXE)

.PHONY: all test clean

all: $(TEST_BIN)

$(TEST_BIN): $(SRC) $(TEST_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -Itests $(SRC) $(TEST_SRC) -o $@

test: $(TEST_BIN)
	$(TEST_BIN)

clean:
ifeq ($(OS),Windows_NT)
	-del /Q bin\*.exe 2>NUL
else
	rm -f bin/test_runner
endif
