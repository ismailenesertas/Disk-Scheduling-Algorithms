# Disk Scheduling Simulator — C motoru
#
# Windows (MSYS2 UCRT64):  mingw32-make test
# Linux/macOS          :  make test
#
# Not: Proje küçük olduğu için kaynaklar tek gcc çağrısıyla derlenir;
# ara .o dosyaları kullanılmaz. Herhangi bir .c/.h değişirse yeniden derlenir.

CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude

ifeq ($(OS),Windows_NT)
  EXE = .exe
else
  EXE =
endif

# Motor çekirdeği (algoritmalar + ortak modüller)
CORE_SRC = src/sim_alloc.c \
           src/sim_common.c \
           src/validation.c \
           src/metrics.c \
           src/fcfs.c

TEST_SRC = tests/test_framework.c \
           tests/test_main.c \
           tests/test_fcfs.c

HEADERS  = $(wildcard include/*.h) $(wildcard tests/*.h)

TEST_BIN = bin/test_runner$(EXE)

.PHONY: all test clean

all: $(TEST_BIN)

$(TEST_BIN): $(CORE_SRC) $(TEST_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -Itests $(CORE_SRC) $(TEST_SRC) -o $@

test: $(TEST_BIN)
	$(TEST_BIN)

clean:
ifeq ($(OS),Windows_NT)
	-del /Q bin\*.exe 2>NUL
else
	rm -f bin/test_runner
endif
