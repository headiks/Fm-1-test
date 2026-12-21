# Source and license review
- [m-vave/fm1_open](https://github.com/m-vave/fm1_open): V14, GPLv3 app with SDK linking exception; binary engine separate terms. Windows PI32v2 toolchain 2.5.3. Eight tracks, eight shared sample slots and ~19.55 s. Official workbench is the recovery route, no vendor binary embedded in DARK FM.
- [FOMA](https://github.com/konsumer/foma/tree/885100f027356014b42a1d9c7d9902eb3ac41801): GPL-3.0-only plus third-party notices. Provides genuine target build, C API and WASM preview. Default Felucca platform chosen because of space constraints; vendor SDK platform has much less flash space for extra application.
- [FM1 Emulator](https://github.com/joakimeriksson/fm1-emu): MIT, independent PI32 emulator, accepts actual .fwsc binaries. Separate validation tool, not bundled.
- [Lunar Modulator](https://github.com/ip2k/lunar-modulator): MIT, examples of sequencer and browser interface; upstream itself warns device testing was pending. No copied source or assets.
- [Optimist](https://github.com/w0ts/optimist): GPL-3.0-only, some radio code dual licensed, assets separately licensed. Inspiration for modular design; not bundled.
- `tests/include/fm1.h`: exact FOMA public header at pin above, GPL-3.0-only; host tests use stubs and do not simulate board hardware. Full upstream source and notices are staged alongside the WASM if compilation succeeds.
- Project code and sound parameters are original; no copied musical compositions or recordings.

## 0.2 control design
Feature references: [Lunar manual / credits](https://ip2k.github.io/lunar-modulator/manual/14-credits-and-licences.html), [Lunar engines](https://github.com/ip2k/lunar-modulator/tree/main/engines), [Optimist](https://github.com/w0ts/optimist), [FOMA](https://github.com/konsumer/foma). DARK FM implements its own simple fixed-point ADSR, FM, LFO, FX, arp and sequencer extensions; no Lunar/Optimist source or assets were incorporated.

## 0.3 arrangement and visual design
References: [SLOOP control guide](https://les.audio/guides/m-vave-fm-1/firmware/sloop) (track overview and visualiser), [Elektron Digitakt manual](https://elektron.se/wp-content/uploads/2026/09/Digitakt-User-Manual_ENG_OS1.53_260909.pdf) (pattern occupancy, pending pattern change, chains). The color system, UI layout and C implementation are original DARK FM, no firmware assets copied.

## 0.5 workflow study
[Lunar panel tour](https://ip2k.github.io/lunar-modulator/manual/03-panel-tour.html), [Lunar sequencer](https://ip2k.github.io/lunar-modulator/manual/07-sequencer.html), [Optimist shortcuts](https://w0ts.github.io/optimist/webapp/manual/shortcuts.html), [Optimist sequencer](https://w0ts.github.io/optimist/webapp/manual/sequencer.html). Adopted general interaction patterns: white keys for steps, secondary functions on held modifiers, contextual knob edits and fast navigation. Original DARK FM implementation, no upstream code or visual assets copied.
