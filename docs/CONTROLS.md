# DARK FM 0.6.1 — physical controls

The algorithms are original DARK FM code. Ideas: Lunar Modulator's envelopes, modulation and arpeggiation; Optimist's modular engine/FX/track pages; FOMA's physical controls and C/WASM API. See [UPSTREAM](UPSTREAM.md). Not a port of those complete instruments.

| Button / menu | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| HOME | Tempo | Echo | Mix | Live velocity |
| EDIT 1 | Engine (21) | Brightness | FM index | FM ratio |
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
| SEQ 2 | Step index (0–63) | MIDI note (0 = off) | Step velocity | New note |
| SEQ 3 | Track level | Mute | Patch index | Tempo |
| SEQ 4 PATTERN | Pattern 0–15 | Copy destination | Launch/copy/clear | Length 1–64 |
| SEQ 5 SONG | Chain slot | Pattern | Repeats 1–8 | Chain length 1–16 |
| SEQ 6 PROJECT | Project 0–2 | Open/copy/reset | Tempo | Swing |
| SEQ 7 PAGES | Page 1–4 | Follow | Destination | Copy/clear |
| SEQ 8 ROLL | Step 0–63 | Note within 27 keys | Velocity | Octave 0–7 |
| SEQ 8 DRUM | Step 0–63 | Drum lane | Shared velocity | Hit on/off |
| SAMPLE | Start % | End % | Reverse | Level |

PRESETS always changes patch, SELECT changes bank or HOME patch; ALGORITHM changes track or engine in EDIT. SEL assigns patch in HOME/SEQ banks 1–3 and advances banks elsewhere; on FX bank 3 SEL opens SAMPLE, SEL returns to FX. Repeat a menu button to cycle banks. MASTER is the platform volume control, not a second software attenuation. OCT± shifts live notes outside the sequencer; on step pages it selects the page. PLAY toggles sequencer. REC toggles step edit (16 white keys toggle notes; select an individual step with K1 in SEQ bank 2). FX+REC toggles hardware USB audio recording (2 s mono). SAVE saves all edited patches and three project slots while stopped; EDIT+SAVE restores factory parameters for selected patch. HOME stops transport, capture and step edit, and releases voices. LEDs indicate active mode and played/recorded keys.

MIDI input CC1 modulation depth, CC7 mix, CC74 cutoff, CC91 echo, CC120/123 panic; program change selects sound. Arpeggiator reacts to physical/virtual keys (not external MIDI); it has its own internal timing at current BPM. Track chances are per-track and gate applies per track. Filter is a simple resonant low-pass approximation, not an analog circuit model. The acoustic engines are synthesized; no third-party sample library. The sample buffer is volatile, not stored by SAVE. Browser input capture, individual sample import into the C emulator, MIDI clock sync, polyphonic melodic tracks are not implemented. Studio MIDI import still works separately. Physical hardware and real-time CPU budget remain unverified, so installer is disabled. v0.2 settings migrate to project 0/pattern 0. v0.1 is not migrated.


## Arrangement workflow
- Eight SEQ pages: GRID, STEP, MIX, PATTERN, SONG, PROJECT, PAGES, ROLL. Tap SEQ repeatedly or turn SELECT. Leaving the step pages for an arrangement page exits REC. Screen indices start at zero (physical key 1 selects pattern 0).
- PATTERN: K1 selects the edit buffer independently of the active pattern; white keys 1–16 or SEL with LAUNCH request a change on the next 16-step boundary (stopped: immediate). A manual launch leaves song mode. K2 selects the destination for COPY; K3 chooses LAUNCH/COPY/CLEAR, SEL executes. Copy and clear only while stopped. K4 sets pattern duration 1–64 steps (a manual queued launch takes precedence at the next bar). Pattern data includes notes, velocity, track presets, length, probability, gate, level and mute.
- SONG: edit a sequence of up to 16 positions, selecting pattern and repeat count (1–8 per position). SEL toggles song mode while stopped; PLAY always starts at chain position 0. The song loops after the last position. Editing chain entries is blocked while playing. Repeated patterns run their configured step count.
- PROJECT: choose one of three independent arrangement slots with K1, OPEN/COPY/RESET with K2, confirm with SEL while stopped. Copy duplicates the current project into the destination and opens it. Reset clears the destination and opens it. Tempo and swing are per project, sound patches, effects and sample are shared. SAVE commits all slots and edited sounds to the settings store, not audio samples. The v6 snapshot is compressed into the 12,276 byte API budget. If it does not fit, SAVE refuses without overwriting the last successful save. Exact v3 (8,624 bytes) and v2 migration are tested.
- Visuals: four colored track rows, step velocity height, mute, current track/playhead, L/R peak meters, pattern occupancy / edit / active / queue, chain position and repeat counts, project occupancy, ADSR curve, LFO shape/depth, real output waveform, active voice count and sample crop. Orange = edit, green = playing, white = queued. The website has a live framebuffer mirror, not a second implementation.
- Default project 0 includes three example patterns and a three-position chain. Other slots and remaining patterns start empty. The standalone studio remains independent.

## Page and note editing
- OCT± changes the 16-step page in GRID, STEP, MIX, PAGES and ROLL. PAGES: K1 page, K2 follow, K3 destination, K4 COPY/CLEAR, SEL executes while stopped.
- ROLL: ALGORITHM selects DRM / BASS / INS1 / INS2. Three melodic tracks are monophonic; bass accepts only Sub 808, Crushed 808, Acid Crawl, Concrete Bass. K1 selects step, K2 selects a note in the 27-key window, K3 velocity, K4 base octave 0–7. SEL+OCT± also shifts the window. Default F3–G5, one row per physical key. Notes outside the window are hidden and never move the view. REC preserves all 27 distinct pitches.
- DRUM: 11 fixed rows (BD kick, SD snare, CH closed hat, OH open hat, CP clap, RS rimshot, TM tom, RD ride, CY crash, CB cowbell, SH shaker). K2 selects row; REC + white keys 1–16 toggle hits; K4 or SEL toggles the selected cell. Without REC the first 11 white keys audition individual drums. Velocity is shared by all hits at the step; gate/chance/level/mute by the kit.
- Illustrated Russian manual: [HTML](https://headiks.github.io/Fm-1-test/manual.html) / [PDF](https://headiks.github.io/Fm-1-test/DARK-FM-0.6-manual-ru.pdf).

## 0.6 shortcuts and step gestures
SEL tap retains context action; holding SEL opens the quick-navigation overlay. SEL+SEQ ROLL, ENV STEP, EDIT MIX, LFO PATTERN, ARP SONG, GLO PROJECT, FX PAGES, REC ROLL recording, HOME return without stopping. SEL+PRESETS assigns selected track sound, SEL+ALGORITHM changes track and selects its patch, SEL+K1–K4 coarse adjustment. White keys are natural notes F3–G5, step positions 1–16; black keys from left are page−/+, track−/+, mute, clear, audition, follow, undo/redo, rest/next, previous step. Hold a white step in grid REC or DRUM to edit without toggling; K1 note or drum lane, K2 velocity, K3 track gate, K4 track chance. Melodic ROLL REC maps all 27 physical keys one-to-one to the visible pitch rows; SEL+white selects a step, SEL+black executes commands. Undo is one note/velocity change, not a full project history. v6 storage migrates v4/0.5 only in RAM until SAVE. Original drum tracks merge; first bass and first two instruments are retained, extra tracks and distinct drum-track settings cannot be represented. Save overflow leaves the previous snapshot unchanged.
