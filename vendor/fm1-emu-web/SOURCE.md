# Browser emulator provenance

Unmodified fm1-emu browser build by Joakim Eriksson, MIT licensed.
Source: https://github.com/joakimeriksson/fm1-emu/tree/588db9e988ea818951dcf8fda8fdd11d5fcc77eb

Copied from the existing local fm1-composer browser distribution after verifying every hash in BUILD.txt. No Composer engine, AI service, project data or private configuration was copied. LICENSE and BUILD.txt are retained. The site builder supplies its own FM1 Dark firmware catalog; the original catalog remains here for provenance.

To rebuild the upstream browser assets, check out the source revision above and run `bash web/build.sh OUTPUT_DIRECTORY` with its documented Rust/WebAssembly prerequisites. Native CPU-emulator timing results and browser operation are separate measurements.
