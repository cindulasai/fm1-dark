#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
export PATH="$PWD/.venv/bin:$PATH"
mkdir -p build/host evidence/dark/ui
cc -O2 -ffp-contract=off -Wall -Wextra -Wdouble-promotion -Werror -DEN_HOST -Ifirmware/src/dsp -include stdlib.h \
  tests/host/dark_test.c firmware/src/dsp/amb.c -lm -o build/host/dark_test
build/host/dark_test
sh host/build_host.sh
build/host/amb_host tests/scenarios/dark.amb evidence/dark/ui
cc -O2 tests/ota_test.c -o build/host/dark_ota_test
build/host/dark_ota_test dist/fm1-dark.fwsc
