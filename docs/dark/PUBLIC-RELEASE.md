# FM1 Dark public release checkpoint

The next deliverable is a focused FM1 Dark release and a playable GitHub Pages test page. Solar is parked until Dark is wrapped up; its future public repository name is `fm1-dark-solar`. No Solar development or publication is part of this checkpoint.

## Release scope to settle

The earlier cross-preset authored sequence retention and reusable sequence save/load request remains unfinished. A clarification is pending: complete that feature before the first final public release, or publish current functionality with the limitation clearly documented. Eight-channel expansion is deferred from this stabilization release.

Do not describe a current v0.7 browser preview as the finished new release. Do not claim subjective sound clarity, hardware operation or new sequence behavior from browser startup alone.

## Prepared locally

- Independent Dark and Solar local Git repositories; the original combined prototype remains archived.
- User-focused README with purpose, a first-minute guide, controls, actual downloads and explicit release limits.
- Pinned, unmodified Joakim Eriksson fm1-emu browser assets, MIT license, source revision and checked hashes in `vendor/fm1-emu-web/`.
- `tools/build_dark_site.py` exports a static page, actual firmware, corresponding-source archive and checksums. It preserves existing output directories rather than deleting them.
- `web/dark/index.html` embeds the emulator and provides scene, macro and FX testing instructions. The selected clock is 160 MHz.
- `tests/host/dark_site_test.py` verifies exported bytes, the catalog, source download, version substitution, provenance and existing-output preservation.

The initial local browser smoke test used the unchanged v0.7 firmware, SHA-256 `08a4f6dd54004884b846291f12aff0497be56fa82b0116943a0aad47fd3468f1`. Headless Chromium booted the real package, Play produced nonzero audio, a manual key press was sent, and there were no page errors. The status read 160 MHz. This does not verify every scene, effect, save/reload, final firmware or physical device. Regenerable screenshot/results are in `build/dark-browser-check/`.

## Before public final release

- Settle sequence feature scope and finish the selected implementation.
- Restore the requested one-based preset ordinal to the Dark interface without importing Solar DSP.
- Assess clarity with dry/wet renders and controlled comparisons; make only evidence-supported DSP corrections.
- Build a separately versioned Dark candidate and run affected host, storage and native 160 MHz timed-LCD tests. Report exact results and limits.
- Export that exact candidate with matching corresponding source; rerun browser controls, FX, save/reload and mobile layout checks.
- Create the public `cindulasai/fm1-dark` repository and deploy Pages only to it. The GitHub connector lacks repository creation/Pages configuration; use the authenticated GitHub CLI for those operations.
- Never run upstream `tools/publish_pages.sh` for this deployment: it targets AISLING origin and its Cloudflare project.
- Verify the public page and downloads, then put its live link and a clickable real screenshot at the top of README. Give the verified link to the user.

For a local preview of the existing release:

```sh
python3 tools/build_dark_site.py --firmware dist/fm1-dark-0.7.fwsc \
  --source dist/fm1-dark-0.7-source.tar.gz --version 0.7 --output build/dark-site-preview
python3 -m http.server 8765 --bind 127.0.0.1 --directory build/dark-site-preview
```

Open `http://127.0.0.1:8765/`. Choose a new output directory if the preview export already exists. The source archive is preserved locally and is not tracked by Git; a fresh clone must produce or obtain the corresponding source archive first.
