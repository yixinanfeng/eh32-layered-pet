#!/bin/sh
# Run at repo root with a normal C compiler. No ESP hardware is emulated.
set -eu
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
cc=${CC:-cc}
mock=host/step02_mock
for defs in '' '-DCONFIG_EH32_HERMES=1' '-DCONFIG_EH32_HERMES=1 -DCONFIG_EH32_CORE=1'; do
    "$cc" -std=c11 -O2 -Wall -Wextra -Werror -I"$mock/include" -Imain $defs -fsyntax-only main/demo.c
done
echo "demo.c syntax: benchmark, legacy Hermes, and Core Hermes passed (mock headers only)"
"$cc" -std=c11 -O2 -Wall -Wextra -Werror -I"$mock/include" -Imain \
    -Dfcntl=step02_fcntl -Dread=step02_read main/core.c "$mock/test_core.c" -o "$work/check"
"$work/check"

# Every invocation is a cold boot. Use the real no-panel BSP and renderer.
"$cc" -std=c11 -O2 -Wall -Wextra -Werror -I"$mock/include" -Imain \
    -Dfcntl=step02_fcntl -Dread=step02_read -DCONFIG_EH32_HERMES=1 -DCONFIG_EH32_CORE=1 \
    main/core.c main/board.c main/eh.c "$mock/test_fallback.c" -lm -o "$work/fallback"
for scenario in F_GETFL F_SETFL queue task preexisting restore normal; do
    "$work/fallback" "$scenario"
done
