# Release checklist — blocked until verified

- [x] Compile native C host target with -Wall -Wextra -Werror and undefined behavior sanitizer.
- [x] Exercise all 48 original synthesized sounds; release; clipping; sample capture; sequencer and queue saturation.
- [x] Validate MIDI parser and browser JS syntax.
- [ ] FOMA PI32v2 compile and package checks (CI); inspect map, CPU, stack, actual RAM/flash.
- [ ] FOMA WASM preview with actual build; test all controls and audio.
- [ ] CPU-level emulator boot, keys, encoders, settings, MIDI, audio and long session.
- [ ] Confirm package identity available, stock revision/display/flash compatibility, vendor recovery file and backup.
- [ ] Test on one physical FM-1; monitor audio underruns, no stuck notes, successful settings save, sample capture, 30 min playback and reliable reboot.
- [ ] Verify recovery on that specific unit, then review checksum and publish candidate as prerelease.
- [ ] Gate browser flasher on tested device revisions plus manifest and SHA-256, explicit consent and backup; use upstream protocol, not guessed SysEx.
- [ ] Only after successful repeat hardware tests, stable release.
No stable binary or enabled installer is shipped. Restore through official workbench documented for current device; no bootloader changes.

Local Chromium invocation was attempted but the executable itself was absent in the execution environment. Browser smoke test is configured for CI, not reported as passed locally.
