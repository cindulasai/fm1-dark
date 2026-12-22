# FM1 Dark 1.1.2 verification

Package: `fm1-dark-1.1.2.fwsc`, 611,828 bytes, identity `FM-1_108001601`. Release checksums are in the release's `SHA256SUMS`.

## What 1.1.2 changes

Only the package's identity, so that the Firmware Hub takes the release. The Hub matches a release to FM1 Dark's card by identity, and the card knows `FM-1_108001601` (0.16.1's). From 1.0 to 1.1.1 every version carried its own (`FM-1_108XXYYZZ`), so the Hub's sync skipped them, and the card stayed at 0.16.1. From 1.1.2 every release carries that one identity (`RELEASE_ID` in `tools/build.py`). The version is in the release, the site and the firmware's version string.

The firmware is 1.1.1's: the same source apart from the build's identity, and 22 bytes of the package differ (the identity, the version string and their checksums). Every result in [VERIFICATION-1.1.1.md](VERIFICATION-1.1.1.md) applies.

## Checks on the exact package

| Check | Result |
| --- | --- |
| `tools/check_fwsc.py` | pass, product `FM-1_108001601` |
| `tests/package_test.py`, `tests/build_config_test.py`, `tests/install_test.py`, `tests/host/dark_site_test.py` | pass |
| `tools/check_idle.py` (scenes 1, 25, 59) | 34%, 32%, 55% of the time asleep: pass |
| Soak, scenes 1 and 22, 30 minutes each, with hands in the middle, on P25Q80 and UC25HQ80 | 4 runs, 0 late, 0 crashes, 1 boot each, still playing, ALGORITHM moved in every run; slowest block 6,022 µs (1.1.1: 6,022 µs) |

Evidence: `evidence/dark/release-1.1.2/`.
