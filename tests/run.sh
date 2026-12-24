#!/bin/sh
# Builds the tests of the modem on a computer and runs them at the same time.
cd "$(dirname "$0")" || exit 1
out=$(mktemp -d) || exit 1
trap 'rm -rf "$out"' EXIT
for name in fx25 kiss modem; do
    (${CC:-cc} -std=gnu11 -O2 -Wall -Wextra -Werror -fsanitize=undefined,address -fno-sanitize-recover=undefined \
        -I../components/modem/include "test_$name.c" ../components/modem/*.c -lm -o "$out/$name" &&
        "$out/$name" >"$out/$name.txt" 2>&1 || touch "$out/failed"; echo "== $name" >>"$out/$name.txt") &
done
wait
cat "$out"/*.txt
[ ! -e "$out/failed" ]
