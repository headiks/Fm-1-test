/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
/* Engine, attack/release ms, brightness, modulation, vibrato, noise, drive. */
typedef struct { const char *name; uint8_t engine; uint16_t attack, release; uint8_t bright, mod, vib, noise, drive; } Preset;
enum { FLUTE, BOW, CELLO, REED, PIANO, BASS, PAD, BELL, KICK, SNARE, HAT, NOISE, SAMPLE, TOM, RIM, RIDE, CRASH, COWBELL, CLAP, SHAKER, OPENHAT };
#define ENGINE_MAX OPENHAT
static const Preset presets[] = {
 {"Night Flute",FLUTE,42,220,38,12,24,18,0},{"Breath Pipe",FLUTE,22,150,78,20,13,38,0},{"Hollow Flute",FLUTE,85,380,22,7,30,10,0},{"Dust Whistle",FLUTE,12,90,95,33,8,45,12},
 {"Cold Violin",BOW,81,300,75,20,27,6,0},{"Broken Bow",BOW,32,220,112,40,17,28,21},{"Distant Strings",BOW,240,900,35,12,19,3,0},{"Tremolo Bow",BOW,48,180,90,54,60,8,8},
 {"Cellar Cello",CELLO,100,390,48,18,18,6,8},{"Low Lament",CELLO,180,690,28,7,32,8,0},{"Rough Cello",CELLO,25,170,102,40,11,30,22},{"Chamber Bass",CELLO,55,250,62,20,9,10,2},
 {"Old Accordion",REED,20,200,75,20,8,4,0},{"Leaky Bellows",REED,72,330,38,42,18,12,5},{"Street Reed",REED,12,100,112,22,7,8,25},{"Funeral Organ",REED,120,700,25,8,0,0,4},
 {"Dust Piano",PIANO,2,430,54,35,0,4,8},{"Broken Keys",PIANO,1,220,80,54,5,14,30},{"Felt Piano",PIANO,8,360,20,12,0,1,0},{"Electric Tines",PIANO,3,600,92,60,8,0,4},
 {"Sub 808",BASS,3,340,9,4,0,0,10},{"Crushed 808",BASS,2,250,43,24,0,4,72},{"Acid Crawl",BASS,1,95,112,61,0,0,34},{"Concrete Bass",BASS,15,160,70,42,4,5,47},
 {"Empty Hall",PAD,380,1000,45,18,12,4,0},{"Black Fog",PAD,600,1400,24,35,22,16,7},{"Frozen Choir",PAD,240,850,92,12,30,8,0},{"Rust Drone",PAD,400,1200,110,80,9,24,26},
 {"Iron Bell",BELL,1,550,80,95,0,0,12},{"Glass Hit",BELL,2,330,115,55,0,4,6},{"Dark Musicbox",BELL,1,420,39,23,3,0,0},{"Factory Gong",BELL,5,1000,68,120,0,14,22},
 {"Deep Kick",KICK,1,125,24,20,0,6,14},{"Dry Kick",KICK,1,70,60,52,0,7,10},{"Dist Kick",KICK,1,150,44,37,0,5,82},{"Dust Kick",KICK,1,100,100,63,0,15,37},
 {"Dark Snare",SNARE,1,115,45,10,0,96,10},{"Metal Snare",SNARE,1,150,110,65,0,100,25},{"Clap Rust",SNARE,2,88,85,25,0,120,20},{"Room Snare",SNARE,1,200,30,20,0,75,4},
 {"Closed Hat",HAT,1,42,120,60,0,122,5},{"Open Hat",HAT,1,240,102,40,0,114,4},{"Rust Hat",HAT,1,80,85,99,0,100,35},{"Shaker",HAT,3,95,45,12,0,96,3},
 {"Wind Tunnel",NOISE,240,680,20,10,12,115,3},{"Radio Dust",NOISE,25,280,75,45,2,125,30},{"Metal Scrape",NOISE,16,430,112,110,22,80,30},{"Tape Hiss",NOISE,150,470,40,5,4,110,6},
 {"User Sample",SAMPLE,2,180,64,0,0,0,0}
};
#define PRESET_COUNT ((int)(sizeof(presets)/sizeof(presets[0])))
