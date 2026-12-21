import test from 'node:test';import assert from 'node:assert/strict';import {parseMidi} from '../site/midi.js';import {presets} from '../site/presets.js';
test('48 instruments plus sample',()=>{assert.equal(presets.length,49);assert.equal(new Set(presets.map(x=>x.name)).size,49);for(let e of ['FLUTE','BOW','CELLO','REED','PIANO','BASS','KICK','SNARE','HAT','NOISE'])assert.ok(presets.some(x=>x.engine===e));});
test('MIDI PPQN, running status and duration',()=>{let b=Uint8Array.from([77,84,104,100,0,0,0,6,0,0,0,1,1,224,77,84,114,107,0,0,0,12,0,144,60,100,131,96,60,0,0,255,47,0]);let e=parseMidi(b.buffer);assert.equal(e.length,2);assert.equal(e[1].time,.5);assert.equal(e[1].vel,0);});
test('Reject malformed MIDI',()=>assert.throws(()=>parseMidi(new Uint8Array([0,1]).buffer)));
