# Releasing FM1 Dark

This repository targets the M-VAVE FM-1 only. Release candidates remain explicitly emulator-tested until physical installation and rollback checks have passed.

1. Run the focused checks: `sh tools/check_dark.sh`, `python3 tests/package_test.py`, `python3 tests/build_config_test.py`, and `python3 tests/host/dark_site_test.py`. After any change to the sound, also run `tools/scene_levels.py build/host/render_dark --check` (every scene within 1 dB of the loudness target), `tools/scene_trims.py build/host/render_dark --check` and `tools/engine_survey.py`. Build with `sh tools/build_dark.sh --release VERSION`. The output is `build/fm1-dark-VERSION.fwsc`.
2. Validate that exact package with `python3 tools/check_fwsc.py build/fm1-dark-VERSION.fwsc`. Use the pinned M-VAVE validator described in [DEVICE-SAFETY.md](DEVICE-SAFETY.md) as an independent check. Do not disable SDK hash checks or substitute a package with a different runtime USB identity.
3. Run the native FM-1 emulator against that package and matching `build/amb.dis`. Exercise scenes, macros, expressive pages, transitions and Save/reload with timed LCD at 160 MHz. Check both supported flash models. Report nominal-period overruns separately from late halves.
4. Commit the final source, recording the author and committer as the repository owner. Create the corresponding source with `git archive --format=tar.gz --prefix=fm1-dark-VERSION/ --output=build/fm1-dark-VERSION-source.tar.gz HEAD`. Preserve upstream notices and exact dependency revisions.
5. Export a fresh static directory with `python3 tools/build_dark_site.py --firmware build/fm1-dark-VERSION.fwsc --source build/fm1-dark-VERSION-source.tar.gz --version VERSION --output build/site-VERSION`. The output directory must not already exist. Test browser audio, buttons, macros, FX, browser persistence, downloads and mobile layout.
6. Push source only to `cindulasai/fm1-dark`. Publish the generated directory on that repository’s `gh-pages` branch and configure GitHub Pages for its root. Check the deployed page and SHA-256 of downloaded firmware and source. Keep the source branch and generated-site branch separate. The retired AISLING/Cloudflare publisher must not be used.
7. Attach the exact tested package, matching source and checksums to a versioned GitHub pre-release until hardware acceptance is complete. A signing/attestation claim requires an actual verified signing workflow; local builds are not described as attested.

## The Firmware Hub

`fmhub.json` prepares the card; it does not create a listing or certify compatibility. The `108` identity prefix was checked against the Hub’s current FM-1 and reserved identity patterns on 2026-11-29. Recheck before claiming it is registered or reserved for this project.

Before submission, complete the [Hub’s physical FM-1 tests](https://thefirmwarehub.com/submit/): install the exact release from V15 and another firmware, leave it again, verify USB identity, and follow its interrupted-update requirements with a known backup/recovery plan. Keep a factual record of firmware versions and results. Emulator tests cannot replace this confirmation.

Submit only after those results exist. The owner must also provide a contact address, open the Hub’s confirmation email, and supply its genuine ownership code for `fmhub.json`. Do not invent a code or report “published” merely because the form was sent; the Hub reviews new submissions.
