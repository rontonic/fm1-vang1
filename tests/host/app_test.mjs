// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Charles Vestal
// The web app's engine (build/app/amb.wasm) in Node: the pieces' recipes, the parameters' texts, a minute
// of a piece rendered (sound, no NaN, bounded), a piece change, the state the page draws.
import fs from "fs";
const bytes = fs.readFileSync(process.argv[2]);
const stub = new Proxy({}, { get: () => () => 0 });
const { instance } = await WebAssembly.instantiate(bytes, { env: stub, wasi_snapshot_preview1: stub });
const ex = instance.exports;
if (ex._initialize) ex._initialize();
const cstr = (p) => { const m = new Uint8Array(ex.memory.buffer); let e = p; while (m[e]) e++; return new TextDecoder().decode(m.subarray(p, e)); };
let fails = 0;
const check = (ok, what) => { if (!ok) { console.log("FAIL", what); fails++; } };
check(ex.app_npieces() === 8, "eight pieces");
check(cstr(ex.app_piece_name(7)) === "End Titles", "piece 7 is End Titles");
check(cstr(ex.app_piece_name(6)) === "Grain", "piece 6 is Grain");
check(cstr(ex.app_piece_name(2)) === "Replicant", "piece 2 is Replicant (Neon, as it was)");
check(ex.app_piece_par(1, 18) === 60, "Departures' tempo 60");
check(cstr(ex.app_param_text(6, 100)) === "5:00", "Drift's text");
check(cstr(ex.app_chord_name(2, 2, 5, 9, 0, 0)) === "Dm7", "a chord's name: " + cstr(ex.app_chord_name(2, 2, 5, 9, 0, 0)));
check(cstr(ex.app_chord_name(2, 2, 5, 9, 0, 3 * 16 + 2)) === "Bm7/D", "a written chord's name: " + cstr(ex.app_chord_name(2, 2, 5, 9, 0, 50)));
ex.app_init();
for (let p = 0; p < ex.app_nparams(); p++) ex.app_set(p, ex.app_piece_par(0, p));
ex.app_pool(ex.app_piece_pool(0));
ex.app_play(1);
let peak = 0, bad = 0;
const run = (secs) => { for (let i = 0; i < secs * 44100 / 128; i++) { ex.app_render(128, 2400);
  for (const a of [ex.app_out_l(), ex.app_out_r()]) for (const v of new Float32Array(ex.memory.buffer, a, 128)) { if (v !== v) bad++; peak = Math.max(peak, Math.abs(v)); } } };
run(30);
check(!bad && peak > 0.05 && peak < 1, `a piece plays (peak ${peak.toFixed(3)})`);
const st = new Float32Array(ex.memory.buffer, ex.app_state(), ex.app_state_len());
check(st[0] === 1 && st[16] > 100, "the state: playing, the grid running");
for (let p = 0; p < ex.app_nparams(); p++) ex.app_set(p, ex.app_piece_par(2, p));   /* Replicant (was Neon) */
ex.app_pool(ex.app_piece_pool(2));
ex.app_regrow();
peak = 0;
run(20);
check(!bad && peak > 0.02 && peak < 1, `another piece plays (peak ${peak.toFixed(3)})`);
for (let p = 0; p < ex.app_nparams(); p++) ex.app_set(p, ex.app_piece_par(4, p));   /* Tears: the written form */
ex.app_pool(ex.app_piece_pool(4));
ex.app_regrow();
run(1);
const sf = new Float32Array(ex.memory.buffer, ex.app_state(), ex.app_state_len());
const nm = cstr(ex.app_chord_name(sf[2], sf[4], sf[5], sf[6], sf[7], sf[32 + 4 * 29 + 3]));
check(nm === "Dsus2", "Tears starts on Dsus2: " + nm);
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
console.log(fails ? `app: ${fails} FAILED` : "app: ok");
process.exit(fails ? 1 : 0);
