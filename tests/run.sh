#!/bin/sh
# Builds the tests on a computer and runs them at the same time.
cd "$(dirname "$0")" || exit 1
out=$(mktemp -d) || exit 1
trap 'rm -rf "$out"' EXIT
modem=../components/modem

# run NAME TEST ARGUMENT SOURCES...
run() {
    name=$1 test=$2 argument=$3
    shift 3
    (
        ${CC:-cc} -std=gnu11 -O2 -Wall -Wextra -Wno-unused-parameter -Werror -fsanitize=undefined,address -fno-sanitize-recover=undefined \
            -I$modem/include -I../main -Istubs "$test" "$@" -lm -lpthread -o "$out/$name" >"$out/$name.txt" 2>&1 &&
            "$out/$name" $argument >>"$out/$name.txt" 2>&1 || touch "$out/failed"
    ) &
}
run fx25 test_fx25.c "" $modem/fx25.c
run kiss test_kiss.c "" $modem/kiss.c
run modem test_modem.c sound $modem/*.c
run noise test_modem.c noise $modem/*.c
run tcp test_tcp.c "" ../main/tcp.c $modem/kiss.c
run screen test_screen.c "" ../main/screen.c ../main/font.c
run menu test_menu.c "" ../main/menu.c
wait
for name in fx25 kiss modem noise tcp screen menu; do
    echo "== $name"
    cat "$out/$name.txt"
done
[ ! -e "$out/failed" ]
