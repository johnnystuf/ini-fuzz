CC ?= clang
CFLAGS ?= -O1 -g -Wall -Wextra -Wpedantic -std=c11
FUZZ_FLAGS ?= -fsanitize=fuzzer,address -fno-omit-frame-pointer

all: fuzz_ini

fuzz_ini: fuzz_ini.c ini_parser.c ini_parser.h
	$(CC) $(CFLAGS) $(FUZZ_FLAGS) -o $@ fuzz_ini.c ini_parser.c

standalone: fuzz_ini.c ini_parser.c ini_parser.h
	$(CC) $(CFLAGS) -DSTANDALONE_MAIN -o fuzz_standalone fuzz_ini.c ini_parser.c

clean:
	rm -f fuzz_ini fuzz_standalone *.o crash-* leak-* oom-* timeout-*

.PHONY: all standalone clean
