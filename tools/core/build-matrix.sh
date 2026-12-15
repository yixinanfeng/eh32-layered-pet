#!/bin/sh
# From the patched EH32 repo root, with an activated ESP-IDF v5.4.5 env.
# Offline build only. Never opens a serial device or writes flash.
set -eu
: "${IDF_PATH:?Activate ESP-IDF v5.4.5 first}"
src="$PWD"
out=${1:-"$src/build-step25-matrix"}
mkdir -p "$out"
out=$(CDPATH= cd -- "$out" && pwd)
test -f "$src/config/step25-16m.defaults"
test -f "$src/partitions/eh32_16m.csv"
for mode in bench hermes core; do
    conf="$out/$mode.sdkconfig"
    if [ -e "$conf" ] || [ -e "$out/$mode" ]; then
        printf >&2 '%s\n' "Choose a fresh output directory: $conf or $out/$mode already exists."
        exit 1
    fi
    extra="$out/$mode.defaults"
    : >"$extra"
    if [ "$mode" != bench ]; then
        printf '%s\n' 'CONFIG_EH32_HERMES=y' >>"$extra"
    fi
    if [ "$mode" = core ]; then
        printf '%s\n' 'CONFIG_EH32_CORE=y' >>"$extra"
    fi
    idf.py -B "$out/$mode" -D IDF_TARGET=esp32s3 -D PROJECT_VER=step25-compare \
        -D "SDKCONFIG=$conf" \
        -D "SDKCONFIG_DEFAULTS=$src/sdkconfig.defaults;$src/config/step25-16m.defaults;$extra" \
        build
done
