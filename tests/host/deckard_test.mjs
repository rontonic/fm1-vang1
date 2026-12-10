// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Charles Vestal
// Deckard's engine (build/deckard/amb.wasm: the engine with -DDECKARD) in Node: the MIDI out and its controllers.
import fs from "fs";
const bytes = fs.readFileSync(process.argv[2]);
const stub = new Proxy({}, { get: () => () => 0 });
const { instance } = await WebAssembly.instantiate(bytes, { env: stub, wasi_snapshot_preview1: stub });
const ex = instance.exports;
if (ex._initialize) ex._initialize();
let fails = 0;
const check = (ok, what) => { if (!ok) { console.log("FAIL", what); fails++; } };
ex.app_init();
ex.app_play(1);
// the MIDI out: silent unless the MIDI parameter (17) is on; then a channel a voice (1 pad, 2 chimes, 3 bass), notes that begin and end
const drain = () => { const n = ex.app_midi_n(); const b = new Uint8Array(ex.memory.buffer, ex.app_midi_buf(), n * 3).slice(); ex.app_midi_clear(); return b; };
const midiRun = (secs) => { const c = { on: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], off: new Array(16).fill(0), other: 0, cc: {} };
  for (let i = 0; i < secs * 44100 / 128; i++) { ex.app_render(128, 2400); const b = drain();
    for (let k = 0; k < b.length; k += 3) { const ty = b[k] & 0xf0, ch = b[k] & 15;
      if (ty === 0xb0 && b[k + 1] !== 123) { c.cc[ch + ":" + b[k + 1]] = (c.cc[ch + ":" + b[k + 1]] || 0) + 1; } else if (ty === 0x90 && b[k + 2] > 0) c.on[ch]++; else if (ty === 0x80 || ty === 0x90) c.off[ch]++; else if (!(ty === 0xb0 && b[k + 1] === 123)) c.other++; } }   /* an all-notes-off is sent whatever the parameter says */
  return c; };
for (let p = 0; p < ex.app_nparams(); p++) ex.app_set(p, ex.app_piece_par(0, p));
ex.app_pool(ex.app_piece_pool(0));
ex.app_set(17, 0); midiRun(2); ex.app_regrow(); midiRun(1);   /* the recipes carry MIDI on, as on the device; the page turns it off */
let mc = midiRun(30);
check(mc.on.every((n) => n === 0) && mc.off.every((n) => n === 0) && mc.other === 0, "MIDI off: no messages " + JSON.stringify(mc));
ex.app_set(17, 1); ex.app_regrow();
mc = midiRun(150);
console.log("midi on per channel:", mc.on.map((n, i) => n ? `${i + 1}:${n}` : "").filter(Boolean).join(" "), "offs", mc.off.map((n, i) => n ? `${i + 1}:${n}` : "").filter(Boolean).join(" "));
check((mc.cc["0:11"] || 0) > 20 && (mc.cc["2:11"] || 0) >= 1 && (mc.cc["0:74"] || 0) >= 1 && (mc.cc["3:1"] || 0) >= 1, "MIDI on: controllers (pad and bass expression, brightness, the arc) " + JSON.stringify(mc.cc));
check(mc.on[0] > 3 && mc.on[1] > 3 && mc.on[2] >= 1, "MIDI on: pad, chimes and bass each have notes");
check(mc.off[0] > 0 && mc.off[1] > 0, "MIDI on: notes end too");
check(mc.on.every((n, i) => [0, 1, 2, 3, 9].includes(i) || n === 0), "only the voices' channels are used");
ex.app_set(17, 0);
console.log(fails ? `deckard: ${fails} FAILED` : "deckard: ok");
process.exit(fails ? 1 : 0);
