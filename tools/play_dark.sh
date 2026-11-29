#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
EMU="${FM1_EMULATOR:-/Users/bot/Claude/Projects/fm1-composer/vendor/fm1-emu/fm1-live}"
exec "$EMU" --fwsc "${1:-dist/fm1-dark.fwsc}" --mhz 160 --midi none
