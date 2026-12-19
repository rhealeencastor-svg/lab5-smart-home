#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmpdir=$(mktemp -d)
trap 'rm -f "$tmpdir/test_smart_home"; rmdir "$tmpdir"' EXIT
cc -std=c11 -Wall -Wextra -Werror \
    -IBreadboard-1-WROOM-Smart-Plug/src \
    -IBreadboard-2-WROOM-OLED-Multisensor/src \
    tests/test_smart_home.c -lm -o "$tmpdir/test_smart_home"
"$tmpdir/test_smart_home"
