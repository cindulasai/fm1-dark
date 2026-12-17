#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
export PATH="$PWD/.venv/bin:$PATH"
# Keep the screenshots of released firmware intact when exercising a development build.
shotdir=${DARK_CHECK_SHOTS:-build/host/dark-screens}
mkdir -p build/host "$shotdir/ui" "$shotdir/performance/ui" "$shotdir/engines/ui" "$shotdir/animation/host"
cc -O2 -ffp-contract=off -Wall -Wextra -Wdouble-promotion -Werror -DEN_HOST -Ifirmware/src/dsp -include stdlib.h \
  tests/host/dark_test.c firmware/src/dsp/amb.c -lm -o build/host/dark_test
build/host/dark_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -Ifirmware/src/dsp tests/host/dark_texture_test.c -lm -o build/host/dark_texture_test
build/host/dark_texture_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -Ifirmware/src/dsp tests/host/dark_drive_test.c -lm -o build/host/dark_drive_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_master_test.c -lm -o build/host/dark_master_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/usbtap_test.c firmware/src/dsp/amb.c -lm -o build/host/usbtap_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_evolve_test.c -lm -o build/host/dark_evolve_test
cc -O2 -Wall -Wextra -Werror -Ifirmware/src/dsp tests/host/dark_develop_test.c firmware/src/dsp/seq.c -o build/host/dark_develop_test
build/host/dark_develop_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_progression_test.c firmware/src/dsp/amb.c -lm -o build/host/dark_progression_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_load_test.c -lm -o build/host/dark_load_test
build/host/dark_load_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_journey_test.c -lm -o build/host/dark_journey_test
build/host/dark_journey_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_journey_engine_test.c firmware/src/dsp/amb.c -lm -o build/host/dark_journey_engine_test
build/host/dark_journey_engine_test
build/host/dark_progression_test
build/host/dark_evolve_test
build/host/usbtap_test
build/host/dark_master_test
build/host/dark_drive_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_variants_test.c -lm -o build/host/dark_variants_test
for t in dark_engines_test dark_engine_kit_test; do
  cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/$t.c -lm -o build/host/$t
  build/host/$t
done
build/host/dark_variants_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_solar_test.c -lm -o build/host/dark_solar_test
build/host/dark_solar_test
cc -O2 -ffp-contract=off -DEN_HOST -Ifirmware/src/dsp -include stdlib.h tools/render_dark.c firmware/src/dsp/amb.c -lm -o build/host/render_dark
python tests/host/check_legacy_renders.py build/host/render_dark
python tests/host/engine_legacy_audio.py build/host/render_dark
cc -std=c11 -O2 -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/scene_codec_test.c firmware/src/dsp/amb.c -lm -o build/host/scene_codec_test
build/host/scene_codec_test
cc -std=c11 -O2 -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/scene_storage_test.c firmware/src/dsp/amb.c -lm -o build/host/scene_storage_test
build/host/scene_storage_test
cc -std=c11 -O2 -Wall -Wextra -Werror tests/storage_test.c -o build/host/storage_test
build/host/storage_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -Ifirmware/src/dsp tests/host/dark_performance_test.c -lm -o build/host/dark_performance_test
build/host/dark_performance_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_arp_test.c firmware/src/dsp/amb.c -lm -o build/host/dark_arp_test
build/host/dark_arp_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_expression_test.c firmware/src/dsp/amb.c -lm -o build/host/dark_expression_test
build/host/dark_expression_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_smoothing_test.c -lm -o build/host/dark_smoothing_test
build/host/dark_smoothing_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_sculpt_test.c -lm -o build/host/dark_sculpt_test
build/host/dark_sculpt_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_live_tools_test.c -lm -o build/host/dark_live_tools_test
build/host/dark_live_tools_test
cc -O2 -ffp-contract=off -Wall -Wextra -Werror -DEN_HOST -Ifirmware/src/dsp tests/host/dark_drone_layers_test.c -lm -o build/host/dark_drone_layers_test
build/host/dark_drone_layers_test
sh host/build_host.sh
cc -D_GNU_SOURCE -O2 -ffp-contract=off -std=c99 -Wall -Wextra -Werror -Wno-unused-function -Wno-unused-parameter -DEN_HOST -Ifirmware/src -Ifirmware/src/dsp -Ibuild/gen tests/host/scene_link_test.c firmware/src/dsp/amb.c -lm -o build/host/scene_link_test
build/host/scene_link_test
build/host/amb_host tests/scenarios/dark.amb "$shotdir/ui"
build/host/amb_host tests/scenarios/dark_performance.amb "$shotdir/performance/ui"
build/host/amb_host tests/scenarios/dark_live_tools.amb "$shotdir/performance/ui"
build/host/amb_host tests/scenarios/dark_engines.amb "$shotdir/engines/ui"
mkdir -p "$shotdir/evolve/ui"
build/host/amb_host tests/scenarios/dark_evolve.amb "$shotdir/evolve/ui"
python3 tests/host/dark_card_test.py build/host/amb_host
build/host/amb_host tests/scenarios/dark_drone_layers.amb "$shotdir/performance/ui"
build/host/amb_host tests/scenarios/dark_motion.amb "$shotdir/animation/host"
python - "$shotdir/animation/host" <<'CHECK_FRAMES'
from PIL import Image,ImageChops
from pathlib import Path
import sys
p=Path(sys.argv[1])
for name in ['motion','ritual','industrial','solar']:
    a=Image.open(p/f'{name}-a.png').crop((12,82,228,180))
    b=Image.open(p/f'{name}-b.png').crop((12,82,228,180))
    assert ImageChops.difference(a,b).getbbox(),name
print('Four visual families change actual rendered frames')
CHECK_FRAMES
cc -O2 tests/ota_test.c -o build/host/dark_ota_test
build/host/dark_ota_test dist/fm1-dark.fwsc

python3 tests/package_test.py
python3 tests/build_config_test.py
python3 tests/host/dark_site_test.py
