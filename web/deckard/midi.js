// ------------------------------------------------------------------ MIDI: out to a port, and a recording as a .mid file
// The engine's own MIDI out, as on the FM-1: channel 1 the pad, 2 the chimes and celesta, 3 the bass, 4 the lead, 10 the boom.
// Each quantum of audio brings its messages with the audio clock's time; clock, start and stop are left out here.
const MCH = [[0, "Pad"], [1, "Chimes"], [2, "Bass"], [3, "Lead"], [5, "Drone"], [9, "Boom"]];
let midiOut = null, midiAccess = null, rec = null, recTimer = 0, midiSent = 0, midiTimer = 0;
const midiWanted = () => !!(midiOut || rec);
const midiParam = () => send({ t: "set", p: P.MIDI, v: midiWanted() ? 1 : 0 });
function midiIn(m) {
  const ev = m.ev;
  for (let i = 0; i < ev.length; i += 3) {
    const st = ev[i], d1 = ev[i + 1], d2 = ev[i + 2];
    if (st === 0xf4) {                              // End Titles has played to its end (and would begin again): a recording ends there
      if (rec && rec.on) { if (playing) setPlaying(false); recToggle(); }
      continue;
    }
    if (st >= 0xf8) continue;
    if (midiOut) {
      midiSent++;
      const ts = ac.getOutputTimestamp(), when = ts.performanceTime ? ts.performanceTime + (m.at - ts.contextTime) * 1000 + 30 : 0;
      try { midiOut.send([st, d1, d2], Math.max(when, performance.now())); } catch { /* the port went away */ }
    }
    if (rec && rec.on) recEvent(m.at - rec.t0, st, d1, d2);
  }
}
function recEvent(s, st, d1, d2) {
  const ch = st & 15, ty = st & 0xf0, key = ch * 128 + d1;
  rec.last = Math.max(rec.last, s);
  if (ty === 0x90 && d2 > 0) {
    if (rec.active.has(key)) rec.ev.push({ s, ch, on: 0, k: d1, v: 0 });       // a note struck again: the old one ends first
    rec.active.add(key);
    rec.ev.push({ s, ch, on: 1, k: d1, v: d2 });
    rec.notes++;
  } else if (ty === 0xb0) {
    if (d1 !== 123) rec.ev.push({ s, ch, on: 2, k: d1, v: d2 });                // a controller (not all-notes-off)
  } else if (ty === 0x80 || ty === 0x90) {
    if (!rec.active.has(key)) return;                                         // an end for a note that began before the recording
    rec.active.delete(key);
    rec.ev.push({ s, ch, on: 0, k: d1, v: 0 });
  }
}
function midiMark(m) { if (rec && !rec.on) { rec.on = true; rec.t0 = m.at; } }
function recInfo() {
  if (!rec) return;
  const s = Math.max(0, Math.round(rec.on ? ac.currentTime - rec.t0 : 0)), n = rec.notes;
  $("recInfo").textContent = `Recording ${Math.floor(s / 60)}:${String(s % 60).padStart(2, "0")}, ${n} notes`;
}
function recToggle() {
  if (!ready) { $("recInfo").textContent = "Press Play first."; return; }
  if (!rec) {
    if (ac.state !== "running") ac.resume();                 // a click is a gesture: the browser lets the sound start
    rec = { on: false, t0: 0, ev: [], active: new Set(), last: 0, notes: 0, bpm: par(P.TEMPO) || 72, scene: pieceName(S.piece), key: keyLine() };
    $("rec").textContent = "Stop and save"; $("rec").classList.add("on");
    const fresh = $("recFresh").checked;
    if (fresh) send({ t: "play", v: 0 });                  // the scene from its beginning, as when Play is pressed the first time: stop,
    midiParam();                                           // MIDI on, the piece home, and from silence (the pad's first notes are then in the recording)
    if (fresh) send({ t: "regrow" });
    send({ t: "mark" });                                   // what comes back after this reply belongs to the recording
    if (fresh) { if (!playing) setPlaying(true); else send({ t: "play", v: 1 }); }
    $("recInfo").textContent = "Starting...";
    recInfo(); recTimer = setInterval(recInfo, 500);
    setTimeout(() => {                                      // the sound did not start: say so, and let go
      if (rec && !rec.on) {
        clearInterval(recTimer); rec = null; midiParam();
        $("rec").textContent = "Record MIDI"; $("rec").classList.remove("on");
        $("recInfo").textContent = "The sound has not started. Press Play, then Record again.";
      }
    }, 3000);
    return;
  }
  clearInterval(recTimer);
  const r = rec;
  rec = null; midiParam();
  $("rec").textContent = "Record MIDI"; $("rec").classList.remove("on");
  const end = Math.max(r.last, ac.currentTime - r.t0 - 0.2);
  for (const key of r.active) r.ev.push({ s: end, ch: key >> 7, on: 0, k: key & 127, v: 0 });
  if (!r.notes) { $("recInfo").textContent = "Nothing was recorded. Is it playing?"; return; }
  const file = smf(r), name = `Deckard-${r.scene.replace(/[^A-Za-z0-9]+/g, "-")}-${new Date().toISOString().slice(0, 16).replace(/[-:]/g, "").replace("T", "-")}.mid`;
  const a = document.createElement("a");
  a.href = URL.createObjectURL(new Blob([file], { type: "audio/midi" })); a.download = name;
  document.body.appendChild(a); a.click(); a.remove();
  setTimeout(() => URL.revokeObjectURL(a.href), 10000);
  const s = Math.round(end);
  $("recInfo").textContent = `Saved ${name}: ${r.notes} notes, ${Math.floor(s / 60)}:${String(s % 60).padStart(2, "0")}`;
}
// a Standard MIDI File, format 1: a tempo track, then one track a voice, 480 ticks to the beat at the scene's tempo
function smf(r) {
  const PPQ = 480, tps = r.bpm / 60 * PPQ, out = [];
  const vlq = (n) => { const b = [n & 127]; while ((n >>= 7) > 0) b.unshift((n & 127) | 128); return b; };
  const txt = (s) => Array.from(new TextEncoder().encode(s));
  const meta = (type, d) => [0xff, type, ...vlq(d.length), ...d];
  const chunk = (id, d) => { out.push(...txt(id), d.length >>> 24, (d.length >> 16) & 255, (d.length >> 8) & 255, d.length & 255); for (let i = 0; i < d.length; i += 8192) out.push(...d.slice(i, i + 8192)); };
  const us = Math.round(60e6 / r.bpm);
  const tracks = [[0, ...meta(0x03, txt("Deckard")), 0, ...meta(0x01, txt(`${r.scene}, ${r.key}`)), 0, ...meta(0x51, [us >> 16, (us >> 8) & 255, us & 255]), 0, ...meta(0x58, [4, 2, 24, 8]), 0, ...meta(0x2f, [])]];
  for (const [ch, name] of MCH) {
    const ev = r.ev.filter((e) => e.ch === ch).map((e) => ({ ...e, tk: Math.max(0, Math.round(e.s * tps)) }));
    if (!ev.length) continue;
    ev.sort((a, b) => a.tk - b.tk || a.on - b.on);       // at the same tick the ends come first
    const d = [0, ...meta(0x03, txt(name))];
    let at = 0;
    for (const e of ev) { d.push(...vlq(e.tk - at), (e.on === 2 ? 0xb0 : e.on ? 0x90 : 0x80) | ch, e.k, e.v); at = e.tk; }
    d.push(0, ...meta(0x2f, []));
    tracks.push(d);
  }
  out.push(...txt("MThd"), 0, 0, 0, 6, 0, 1, 0, tracks.length, PPQ >> 8, PPQ & 255);
  for (const d of tracks) chunk("MTrk", d);
  return new Uint8Array(out);
}
async function midiFind() {
  if (!navigator.requestMIDIAccess) { $("recInfo").textContent = "A live MIDI port needs Chrome or Edge."; return; }
  try { midiAccess = await navigator.requestMIDIAccess({ sysex: false }); } catch { $("recInfo").textContent = "MIDI access was not allowed."; return; }
  midiAccess.onstatechange = fillPorts;
  fillPorts();
  if (midiAccess.outputs.size === 0) $("recInfo").textContent = "No MIDI port found. On Windows, loopMIDI adds one.";
}
function fillPorts() {
  const sel = $("midiPort"), keep = midiOut ? midiOut.id : "";
  sel.innerHTML = '<option value="">Off</option>';
  for (const o of midiAccess.outputs.values()) { const op = document.createElement("option"); op.value = o.id; op.textContent = o.name; sel.appendChild(op); }
  sel.disabled = false;
  if (keep && midiAccess.outputs.has(keep)) sel.value = keep; else if (midiOut) { midiOut = null; midiParam(); }
}
function midiShow() { if (midiOut) $("midiInfo").textContent = `Port open: ${midiOut.name}. Sent ${midiSent} messages.`; }
function midiTest() {
  if (!midiOut) return;
  try { midiOut.send([0x90, 60, 100]); setTimeout(() => { try { midiOut.send([0x80, 60, 0]); } catch { /* gone */ } }, 500); midiSent++; midiShow(); } catch { $("midiInfo").textContent = "The port did not accept the note."; }
}
function midiPick() {
  clearInterval(midiTimer); midiSent = 0; $("midiInfo").textContent = ""; $("midiTest").disabled = true;
  if (midiOut) { for (const [ch] of MCH) { try { midiOut.send([0xb0 | ch, 123, 0]); } catch { /* gone */ } } midiOut = null; }
  const id = $("midiPort").value;
  if (id && midiAccess) midiOut = midiAccess.outputs.get(id) || null;
  if (midiOut) { $("midiTest").disabled = false; midiShow(); midiTimer = setInterval(midiShow, 1000); }
  midiParam();
}

