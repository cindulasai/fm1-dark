#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$(cd .. && pwd)/toolchain/toolchain}"
export AC79_SDK="${AC79_SDK:-$(cd .. && pwd)/toolchain/ac79-sdk}"
export PYTHON="${PYTHON:-$PWD/.venv/bin/python}"
export EN_FONT_NORAQM="${EN_FONT_NORAQM:-1}"
exec sh build.sh "$@"
