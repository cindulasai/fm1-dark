#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
export PATH="$PWD/.venv/bin:$PATH"
mkdir -p build/host evidence/dark/ui
cc -O2 -ffp-contract=off -Wall -Wextra -Wdouble-promotion -Werror -DEN_HOST -Ifirmware/src/dsp -include stdlib.h \
  tests/host/dark_test.c firmware/src/dsp/amb.c -lm -o build/host/dark_test
build/host/dark_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -Ifirmware/src/dsp tests/host/dark_texture_test.c -lm -o build/host/dark_texture_test
build/host/dark_texture_test
sh host/build_host.sh
build/host/amb_host tests/scenarios/dark.amb evidence/dark/ui
build/host/amb_host tests/scenarios/dark_motion.amb evidence/dark/animation/host
python - <<'CHECK_FRAMES'
from PIL import Image,ImageChops
from pathlib import Path
p=Path('evidence/dark/animation/host')
for name in ['motion','ritual','industrial']:
    a=Image.open(p/f'{name}-a.png').crop((12,82,228,180))
    b=Image.open(p/f'{name}-b.png').crop((12,82,228,180))
    assert ImageChops.difference(a,b).getbbox(),name
print('Three visual families change actual rendered frames')
CHECK_FRAMES
cc -O2 tests/ota_test.c -o build/host/dark_ota_test
build/host/dark_ota_test dist/fm1-dark.fwsc
