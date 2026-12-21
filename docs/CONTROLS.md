# DARK FM 0.3 — physical controls

The algorithms are original DARK FM code. Ideas: Lunar Modulator's envelopes, modulation and arpeggiation; Optimist's modular engine/FX/track pages; FOMA's physical controls and C/WASM API. See [UPSTREAM](UPSTREAM.md). Not a port of those complete instruments.

| Button / menu | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| HOME | Tempo | Echo | Mix | Live velocity |
| EDIT 1 | Engine (13) | Brightness | FM index | FM ratio |
| EDIT 2 | Cutoff | Resonance | Noise | Drive |
| EDIT 3 | Patch level | Brightness | FM index | Drive |
| ENV | Attack ms | Decay ms | Sustain | Release ms |
| LFO | Rate x0.1 Hz | Depth | Wave | Pitch/amp/filter |
| FX 1 | Echo mix | Delay (% of 250ms) | Feedback | Stereo width |
| FX 2 | Master drive | Bit reduction | Downsampling | Mix |
| FX 3 | Tremolo depth | Rate x0.1 Hz | Echo | Feedback |
| GLO | Mix | Live velocity | Transpose (+12 encoding) | LEDs |
| ARP 1 | On/off | Up/down/up-down/random | Division | Octaves |
| ARP 2 | Gate | Tempo | Velocity | On/off |
| SEQ 1 | Track length | Swing | Track chance | Gate |
| SEQ 2 | Step index (0–15) | MIDI note (0 = off) | Step velocity | New note |
| SEQ 3 | Track level | Mute | Patch index | Tempo |
| SEQ 4 PATTERN | Pattern 0–15 | Copy destination | Launch/copy/clear | Bars 1–4 |
| SEQ 5 SONG | Chain slot | Pattern | Repeats 1–8 | Chain length 1–16 |
| SEQ 6 PROJECT | Project 0–2 | Open/copy/reset | Tempo | Swing |
| SAMPLE | Start % | End % | Reverse | Level |

PRESETS always changes patch, SELECT changes bank or HOME patch; ALGORITHM changes track or engine in EDIT. SEL assigns patch in HOME/SEQ banks 1–3 and advances banks elsewhere; on FX bank 3 SEL opens SAMPLE, SEL returns to FX. Repeat a menu button to cycle banks. MASTER is the platform volume control, not a second software attenuation. OCT± shifts live notes and new step notes. PLAY toggles sequencer. REC toggles step edit (first sixteen keys toggle notes; select an individual step with K1 in SEQ bank 2). FX+REC toggles hardware USB audio recording (2 s mono). SAVE saves all edited patches and three project slots while stopped; EDIT+SAVE restores factory parameters for selected patch. HOME stops transport, capture and step edit, and releases voices. LEDs indicate active mode and played/recorded keys.

MIDI input CC1 modulation depth, CC7 mix, CC74 cutoff, CC91 echo, CC120/123 panic; program change selects sound. Arpeggiator reacts to physical/virtual keys (not external MIDI); it has its own internal timing at current BPM. Track chances are per-track and gate applies per track. Filter is a simple resonant low-pass approximation, not an analog circuit model. The acoustic engines are synthesized; no third-party sample library. The sample buffer is volatile, not stored by SAVE. Browser input capture, individual sample import into the C emulator, MIDI clock sync, polyphonic tracks, are not implemented. Studio MIDI import still works separately. Physical hardware and real-time CPU budget remain unverified, so installer is disabled. v0.2 settings migrate to project 0/pattern 0. v0.1 is not migrated.


## Arrangement workflow
- Six SEQ pages: GRID, STEP, MIX, PATTERN, SONG, PROJECT. Tap SEQ repeatedly or turn SELECT. Leaving the step pages for an arrangement page exits REC. Screen indices start at zero (physical key 1 selects pattern 0).
- PATTERN: K1 selects the edit buffer independently of the active pattern; keys 1–16 or SEL with LAUNCH request a change on the next 16-step boundary (stopped: immediate). A manual launch leaves song mode. K2 selects the destination for COPY; K3 chooses LAUNCH/COPY/CLEAR, SEL executes. Copy and clear only while stopped. K4 sets pattern duration 1–4 bars (a manual queued launch takes precedence at the next bar). Pattern data includes notes, velocity, track presets, length, probability, gate, level and mute.
- SONG: edit a sequence of up to 16 positions, selecting pattern and repeat count (1–8 per position). SEL toggles song mode while stopped; PLAY always starts at chain position 0. The song loops after the last position. Editing chain entries is blocked while playing. Repeated patterns run their configured bar count.
- PROJECT: choose one of three independent arrangement slots with K1, OPEN/COPY/RESET with K2, confirm with SEL while stopped. Copy duplicates the current project into the destination and opens it. Reset clears the destination and opens it. Tempo and swing are per project, sound patches, effects and sample are shared. SAVE commits all slots and edited sounds to the settings store, not audio samples. The v3 settings snapshot is 8624 bytes in host tests (12,276 byte API budget).
- Visuals: four colored track rows, step velocity height, mute, current track/playhead, L/R peak meters, pattern occupancy / edit / active / queue, chain position and repeat counts, project occupancy, ADSR curve, LFO shape/depth, real output waveform, active voice count and sample crop. Orange = edit, green = playing, white = queued. The website has a live framebuffer mirror, not a second implementation.
- Default project 0 includes three example patterns and a three-position chain. Other slots and remaining patterns start empty. The standalone studio remains independent.
