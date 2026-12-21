# DARK FM

Экспериментальная рабочая станция для M-VAVE FM-1. Независимый проект, не связан с M-VAVE или артистом Хаски. Original sound design for dark experimental hip-hop and industrial electronics; no recordings, melodies or lyrics from existing tracks are bundled.

**Status: source preview v0.6.1, NOT safe to flash.** Native GCC/UBSan tests and MIDI parser tests run locally; PI32v2 and WebAssembly builds require FOMA's Docker toolchain. Hardware testing is pending.

## Try / Попробовать

- GitHub Pages: https://headiks.github.io/Fm-1-test/ (after deployment).
- Local preview: `python3 -m http.server 8000 --directory site`, then http://localhost:8000.
- The standalone web instrument is an approximate WebAudio implementation. The generated FOMA emulator, when CI succeeds, runs the **same C source** compiled to WASM at `emulator/`; not a CPU-level emulator. To test a real .fwsc candidate, use [FM1 Emulator](https://github.com/joakimeriksson/fm1-emu).
- 48 original synthesized sounds + user sample: flute, violin, cello, accordion/reed, piano, 808 bass, pad, bell, kick, snare, hats and noise. Acoustic sounds are synthetic approximations, not multisampled recordings.
- 3 projects, 16 patterns per project, 4 tracks/up to 64 steps per pattern (4 pages of 16) plus live keys, 12-voice engine target, BPM 40–200, adjustable stereo echo, 2 seconds mono USB audio capture at 22.05 kHz. Browser MIDI import plays files locally or streams notes to chosen MIDI port; device does not parse SMF files itself. Samples on-device are volatile. No automatic song arrangement or copyrighted track content.

### Controls on FM-1
See [full control map](docs/CONTROLS.md). All 14 buttons, seven encoders, master volume and 27 keys are assigned. The four numbered screen fields correspond to K1–K4 and SELECT changes the menu bank. Three independent project slots hold sixteen patterns each, bar-quantized launch, pattern copy/clear, a 16-position looping song chain and compressed persistent settings in v6 (12,276 byte budget). v0.3 and v0.2 settings migrate into project 0/pattern 0. v0.1 settings are not migrated. Samples remain volatile. The browser studio remains a separate approximate WebAudio implementation, not a patch editor for the C engine.

### Build
```bash
make test
npm test
bash tools/build-foma.sh    # requires git, Docker and network
python3 tools/stage-site.py # preview, excludes all .fwsc
```
Windows: use WSL with Docker Desktop integration. FOMA pinned to 885100f027356014b42a1d9c7d9902eb3ac41801. Do not change the chip's bootloader. The provisional product identity FM-1_96 must be checked for collisions before any installation. The workflow retains a candidate package only as an Actions artifact; not a release. See [release gate](docs/RELEASE-GATE.md).

License: GPL-3.0-only. FOMA's hardware layer, SDK and dependencies retain their respective licenses; see [upstream](docs/UPSTREAM.md). The project does not ship third-party music.

### Virtual FM-1 panel

The homepage hosts an interactive, responsive FM-1 panel with the upstream FOMA C/WASM emulation: 27 pads, 14 switches, 7 encoders plus master volume, original DARK FM skin, actual firmware display and audio. Press POWER, drag the knobs or use scrolling; on narrow phones, pan the panel horizontally. The expanded WebAudio editor remains at `studio.html`. The 240x240 display shows four-track velocity grids, playheads, stereo meters, pattern / song / project / page views, piano roll and 11-lane drum grid, ADSR and LFO previews, a live oscilloscope and sample waveform. The homepage mirrors the real framebuffer. All physical controls now have firmware actions; sample capture uses hardware USB input only. Flashing remains disabled in the preview.

### Illustrated Russian guide
[Online manual](https://headiks.github.io/Fm-1-test/manual.html) · [PDF](https://headiks.github.io/Fm-1-test/DARK-FM-0.6-manual-ru.pdf). CI captures actual C/WASM screens and generates the PDF before deployment.

SEQ bank 8 edits every track in piano-roll or fixed drum-grid mode for track 1: BD SD CH OH CP RS TM RD CY CB SH. Track 2 is bass-only (four original bass presets), tracks 3–4 melodic only; each melodic track is monophonic. All 11 drum lanes are independent on every step, sharing velocity, gate, chance and level; 12 total DSP voices are shared. Piano roll has exactly 27 chromatic rows, one per physical key: F3–G5 by default. K4 or SEL+OCT± shifts the entire fixed window one octave, F0–G2 through F7–G9; out-of-window notes remain stored and playable. Dense projects may exceed compressed flash capacity; SAVE refuses instead of overwriting the last stored snapshot.

### 0.6 performance controls
16 natural keys map to steps, black keys to editor commands, hold SEL for direct pages, track assignment and coarse edits. Held-step editing and single-step undo/redo. Browser shortcut bar sends actual hardware chords to WASM. Settings format v6; legacy v4/0.5 converts in RAM without overwriting storage until SAVE. Multiple old percussion tracks merge, first bass and first two melodic tracks retained; excess tracks and per-drum track settings cannot be represented. Back up prior projects before migration.
