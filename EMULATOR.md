# Try FM1 Dark without installing firmware

FM1 Dark targets the M-VAVE FM-1 only. Browser and desktop emulation let you try the instrument without writing to a real device.

## Browser

The [0.13.0 testing page](https://cindulasai.github.io/fm1-dark/v0.13.0/) loads this release in a separate browser URL. It embeds Joakim Eriksson’s pinned FM-1 CPU emulator and selects FM1 Dark at 160 MHz. Click Start to enable browser audio, then press PLAY on the panel. Tap a key and release it to invite a reply. HOME opens the main controls; FX opens Echo, Cloud, Room and Feedback.

Use the full-emulator link for its keyboard shortcuts, larger screen and diagnostics. Browser speed depends on the computer; its load display does not establish a physical FM-1 result. Saves belong to that browser’s emulator state, not to a connected instrument.

## Desktop

Download `fm1-live` from Joakim Eriksson’s fm1-emu project and use the exact package being tested:

```sh
fm1-live --fwsc fm1-dark-0.13.0.fwsc --mhz 160 --midi none
```

`tools/play_dark.sh` is a convenience wrapper. Set `FM1_EMULATOR` to your executable on another machine. Space controls PLAY; the panel supports mouse dragging and scrolling.

## Scripted host checks

The host simulator compiles the same C app/DSP against a simulated platform. It is useful for deterministic audio, UI and protocol regression, and is separate from executing the `.fwsc` in the CPU emulator:

```sh
PATH="$PWD/.venv/bin:$PATH" sh host/build_host.sh
mkdir -p build/host/manual-check
build/host/amb_host tests/scenarios/dark.amb build/host/manual-check
```

Run `sh tools/check_dark.sh` for the focused Dark gate. Screenshots go under `build/host/dark-screens`; set `DARK_CHECK_SHOTS` for another output directory. Release evidence is kept separately.

For a local browser page, follow the export steps in [RELEASING.md](docs/dark/RELEASING.md), then serve the output with `python3 -m http.server --bind 127.0.0.1 --directory OUTPUT`. AudioWorklets require localhost or HTTPS; opening the HTML as a file is insufficient.

[Verification](docs/dark/VERIFICATION.md) records exact results. [Device safety](docs/dark/DEVICE-SAFETY.md) records the hardware acceptance work still outstanding.
