# Windows (MSYS2): mingw32-make        -> bin/disksim.exe
#                  mingw32-make test   -> birim testleri + uçtan uca CLI testleri
# Linux:           make / make test

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude

ifeq ($(OS),Windows_NT)
  EXE = .exe
endif

# main.c hariç motorun tüm kaynakları
SRC = src/sim_alloc.c src/sim_common.c src/validation.c src/metrics.c \
      src/fcfs.c src/sstf.c src/scan.c src/cscan.c src/look.c src/clook.c \
      src/algorithms.c src/parse.c src/cli.c src/json_output.c

TEST_SRC = tests/test_framework.c tests/test_main.c \
           tests/test_fcfs.c tests/test_sstf.c tests/test_scan.c tests/test_cscan.c \
           tests/test_look.c tests/test_clook.c tests/test_parse.c tests/test_cli_args.c

HEADERS = $(wildcard include/*.h) $(wildcard tests/*.h)

ENGINE   = bin/disksim$(EXE)
TEST_BIN = bin/test_runner$(EXE)
CLI_TEST = bin/cli_test$(EXE)

.PHONY: all test clean

all: $(ENGINE)

$(ENGINE): $(SRC) src/main.c $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) src/main.c -o $@

$(TEST_BIN): $(SRC) $(TEST_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -Itests $(SRC) $(TEST_SRC) -o $@

$(CLI_TEST): tests/test_cli.c tests/test_framework.c $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) -Itests $(SRC) tests/test_framework.c tests/test_cli.c -o $@

test: $(ENGINE) $(TEST_BIN) $(CLI_TEST)
	$(TEST_BIN)
	$(CLI_TEST)

clean:
ifeq ($(OS),Windows_NT)
	-del /Q bin\*.exe 2>NUL
else
	rm -f bin/disksim bin/test_runner bin/cli_test
endif
