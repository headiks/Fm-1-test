# DARK FM 0.2 — physical controls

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
| SAMPLE | Start % | End % | Reverse | Level |

PRESETS always changes patch, SELECT changes bank or HOME patch; ALGORITHM changes track or engine in EDIT. SEL assigns patch in HOME/SEQ and advances banks elsewhere; on FX bank 3 SEL opens SAMPLE, SEL returns to FX. Repeat a menu button to cycle banks. MASTER is the platform volume control, not a second software attenuation. OCT± shifts live notes and new step notes. PLAY toggles sequencer. REC toggles step edit (first sixteen keys toggle notes; select an individual step with K1 in SEQ bank 2). FX+REC toggles hardware USB audio recording (2 s mono). SAVE saves all edited patches, track patterns, velocity, and project settings while stopped; EDIT+SAVE restores factory parameters for selected patch. HOME stops transport, capture and step edit, and releases voices. LEDs indicate active mode and played/recorded keys.

MIDI input CC1 modulation depth, CC7 mix, CC74 cutoff, CC91 echo, CC120/123 panic; program change selects sound. Arpeggiator reacts to physical/virtual keys (not external MIDI); it has its own internal timing at current BPM. Track chances are per-track and gate applies per track. Filter is a simple resonant low-pass approximation, not an analog circuit model. The acoustic engines are synthesized; no third-party sample library. The sample buffer is volatile, not stored by SAVE. Browser input capture, individual sample import into the C emulator, MIDI clock sync, polyphonic tracks, and multi-pattern projects are not implemented. Studio MIDI import still works separately. Physical hardware and real-time CPU budget remain unverified, so installer is disabled. Prior settings format is incompatible and defaults are loaded.
