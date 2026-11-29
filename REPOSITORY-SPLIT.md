# Independent firmware repositories

This split supersedes the earlier plan to append Solar scenes to FM1 Dark.

- FM1 Dark: `/Users/bot/fm1_dark/fm1-dark`, branch `fm1-dark`, dark generative instrument and planned eight-channel development.
- FM1 Dark Solar: `/Users/bot/fm1_dark/fm1-dark-solar`, branch `fm1-dark-solar`, independent Solar-inspired drone instrument and its 16-scene development.

These are independent local Git repositories with separate object stores, indexes and working files. They are not linked worktrees or submodules. No GitHub repository was created or published. Shared AISLING ancestry and upstream license notices remain intact. Common fixes may be explicitly cherry-picked; neither repository automatically consumes the other.

## Preservation and provenance

The Solar repository starts at `d287386`, including the first Palimpsest Hall prototype. The Dark development branch starts at `65d6bb2`, retaining the packed-storage work and shared-phrase design before Solar DSP was added. The original combined prototype is retained in Dark as `archive/solar-prototype-d287386`. Existing ignored builds, backups and release archives remain in their original locations. Dark build outputs left from the previous branch are historical artifacts until rebuilt for the current branch.

The Solar checkout still contains inherited Dark engine scaffolding, historical documentation and Dark release binaries. Its shipped `dist/fm1-dark*.fwsc` files are Dark releases, not a completed standalone Solar firmware. Product branding, the standalone scene bank, default controls and separately named release artifacts remain development work. Do not install an inherited Dark binary expecting the new Solar instrument.

## Separate development scope

Solar: fix the reviewed oscillator companion-polarity handoff issue; finish the 16 original scenes; implement sequence persistence and save/load as appropriate; profile and listen; produce a separately named firmware and emulator instructions. The current prototype has one Solar scene, not all 16. Prior 160 MHz emulator measurements belong to the recorded prototype revisions and do not verify the future standalone release.

Dark: retain its existing 32 scenes; implement the requested preset ordinal, persistent authored sequence and save/load workflow; research and implement the eight-channel enhancement against Dark own measured resource budget. Solar completion is no longer a prerequisite imposed by a combined binary. Do not merge the Solar engine into this product by default.

Use the Mac mini for reproducible builds, render batches, regression comparisons and emulator measurements. Keep model work focused on decisions, targeted edits and failures; avoid duplicate agent review cycles unless requested or required by the selected workflow. Existing scripts can retain their historical names until the standalone build is deliberately adapted.
