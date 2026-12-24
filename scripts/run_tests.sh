#!/bin/sh
# Build and run the INI parser unit tests with ASan and UBSan enabled.
set -eu

cd "$(dirname "$0")/.."
CC="${CC:-cc}"
OUT="test_ini_parser"

"$CC" -O1 -g -std=c11 -Wall -Wextra -Wpedantic -Werror \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -o "$OUT" tests/test_ini_parser.c ini_parser.c

./"$OUT"
rm -f "$OUT"
