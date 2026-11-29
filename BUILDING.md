# Build FM1 Dark for the M-VAVE FM-1

The target is JieLi **pi32v2, CPU r3**. This is the AISLING/Felucca platform; it does not use M-VAVE Official Open’s Windows binary-engine SDK. Keep each SDK and its matching build instructions separate.

## Prerequisites

- Python 3 with Pillow for screen fonts. Native benchmark analysis additionally uses NumPy.
- The JieLi Linux x86-64 toolchain, tested here at `jieli-linux-toolchains-20260730.1`; see `tools/get_toolchain.sh` for its download.
- JieLi AC79 SDK tag `AC79NN_SDK_V1.2.1_2023-12-13`, commit `d179b4484759423312073f5fbb232501aa491047`, from https://github.com/Jieli-Tech/fw-AC79_AIoT_SDK.
- On macOS, a running Docker-compatible Linux VM with x86-64 execution support. The tested Apple Silicon setup uses Colima with Rosetta. Linux x86-64 can run the compiler directly.
- A native C compiler for host tests.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install Pillow numpy
export JIELI_TOOLCHAIN=/absolute/path/to/jieli-linux-toolchains-20260730.1
export AC79_SDK=/absolute/path/to/fw-AC79_AIoT_SDK
./tools/build_dark.sh --release 0.8.0-rc1
./tools/check_dark.sh
python3 tests/package_test.py
python3 tests/build_config_test.py
```

The wrapper uses `.venv/bin/python` unless `PYTHON` is set. On the existing development Mac, toolchain and SDK default to the adjacent `../toolchain` directory. `EN_FONT_NORAQM=1` selects the existing Pillow fallback; the build does not require libraqm.

## Outputs and checks

- `build/fm1-dark-0.8.0-rc1.fwsc`: install-format package containing the instrument and its update loader.
- `build/amb.bin`, `build/amb.elf`, `build/amb.dis`: application and symbols used by native verification.
- `build/loader/ota.bin`: the RAM-resident update helper.

The build checks application/main/pool memory bounds, RAM flash routines, register access, absence of software double-precision routines, and package structure/CRCs/stored spans. The three SDK inputs are SHA-256 pinned in `tools/build.py`; unexpected inputs stop the build. Do not bypass those checks to produce a release.

Building a package does not verify physical installation or recovery. See [DEVICE-SAFETY.md](docs/dark/DEVICE-SAFETY.md), [EMULATOR.md](EMULATOR.md), and [RELEASING.md](docs/dark/RELEASING.md). Reproduce a released binary with its tagged source, toolchain, SDK and version, rather than a moving development branch.
