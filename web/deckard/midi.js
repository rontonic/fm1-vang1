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
function recEvent(s, st, d1, d2, r = rec) {
  const ch = st & 15, ty = st & 0xf0, key = ch * 128 + d1;
  r.last = Math.max(r.last, s);
  if (ty === 0x90 && d2 > 0) {
    if (r.active.has(key)) r.ev.push({ s, ch, on: 0, k: d1, v: 0 });       // a note struck again: the old one ends first
    r.active.add(key);
    r.ev.push({ s, ch, on: 1, k: d1, v: d2 });
    r.notes++;
  } else if (ty === 0xb0) {
    if (d1 !== 123) r.ev.push({ s, ch, on: 2, k: d1, v: d2 });                // a controller (not all-notes-off)
  } else if (ty === 0x80 || ty === 0x90) {
    if (!r.active.has(key)) return;                                         // an end for a note that began before the recording
    r.active.delete(key);
    r.ev.push({ s, ch, on: 0, k: d1, v: 0 });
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


// ------------------------------------------------------------------ the whole piece at once: a .mid and a WAV for every voice, in one .zip
// The piece is played offline (faster than it sounds), once for the notes and the full mix, and once for each voice alone, always from the same
// seed, so the notes are the same in every pass and a stem lies exactly under its MIDI track. The engine leaves a voice out of the mix but still plays it.
const STEMS = [["Full mix", 0x3f], ["Pad", 1], ["Bass", 2], ["Drone", 4], ["Chimes", 8], ["Lead", 16], ["Boom and sky", 32]];
async function offlinePass(secs, seed, cmds, mask, midi) {
  const oc = new OfflineAudioContext(2, Math.ceil(secs * 44100), 44100);
  if (typeof AMB_WORKLET === "undefined") await oc.audioWorklet.addModule("worklet.js");
  else {                                                     // as when the page starts: a blob, or, where the browser refuses one (a page opened as a file), a data: address
    try { await oc.audioWorklet.addModule(URL.createObjectURL(new Blob([AMB_WORKLET], { type: "text/javascript" }))); }
    catch { await oc.audioWorklet.addModule("data:text/javascript;charset=utf-8," + encodeURIComponent(AMB_WORKLET)); }
  }
  const nd = new AudioWorkletNode(oc, "amb-app", { numberOfInputs: 0, numberOfOutputs: 1, outputChannelCount: [2] });
  nd.connect(oc.destination);
  const ev = [];
  const ready = new Promise((res) => { nd.port.onmessage = (e) => { if (e.data.t === "ready") res(); else if (e.data.t === "midi") ev.push(e.data); }; });
  const queue = [{ t: "seed", v: seed }, { t: "vis", v: false }, ...cmds, { t: "set", p: P.MIDI, v: midi ? 1 : 0 }, { t: "stem", v: mask },
                 { t: "gain", v: S.gain }, { t: "regrow" }, { t: "play", v: 1 }];
  nd.port.postMessage({ t: "load", wasm: wasmBytes.slice(0), queue });
  await ready;
  const buf = await oc.startRendering();
  await new Promise((r) => setTimeout(r, 300));              // the last messages from the audio thread
  return { buf, ev };
}
function wavOf(buf, secs) {                                  // 16 bit, stereo, 44.1 kHz
  const n = Math.min(buf.length, Math.round(secs * 44100)), l = buf.getChannelData(0), r = buf.getChannelData(1);
  const out = new Uint8Array(44 + n * 4), dv = new DataView(out.buffer);
  const txt = (o, s) => { for (let i = 0; i < s.length; i++) out[o + i] = s.charCodeAt(i); };
  txt(0, "RIFF"); dv.setUint32(4, 36 + n * 4, true); txt(8, "WAVEfmt "); dv.setUint32(16, 16, true); dv.setUint16(20, 1, true); dv.setUint16(22, 2, true);
  dv.setUint32(24, 44100, true); dv.setUint32(28, 44100 * 4, true); dv.setUint16(32, 4, true); dv.setUint16(34, 16, true); txt(36, "data"); dv.setUint32(40, n * 4, true);
  let peak = 0;
  for (let i = 0; i < n; i++) {
    const a = Math.max(-1, Math.min(1, l[i])), b = Math.max(-1, Math.min(1, r[i]));
    peak = Math.max(peak, Math.abs(a), Math.abs(b));
    dv.setInt16(44 + i * 4, Math.round(a * 32767), true); dv.setInt16(46 + i * 4, Math.round(b * 32767), true);
  }
  return { bytes: out, peak };
}
function zipOf(files) {                                      // stored, not compressed: a WAV hardly shrinks
  const crcT = new Uint32Array(256);
  for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; crcT[n] = c >>> 0; }
  const crc = (d) => { let c = 0xffffffff; for (let i = 0; i < d.length; i++) c = crcT[(c ^ d[i]) & 255] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };
  const parts = [], central = [], enc = new TextEncoder(), d = new Date();
  const time = (d.getHours() << 11) | (d.getMinutes() << 5) | (d.getSeconds() >> 1), date = ((d.getFullYear() - 1980) << 9) | ((d.getMonth() + 1) << 5) | d.getDate();
  let off = 0;
  for (const f of files) {
    const nm = enc.encode(f.name), c = crc(f.data), h = new DataView(new ArrayBuffer(30));
    h.setUint32(0, 0x04034b50, true); h.setUint16(4, 20, true); h.setUint16(6, 0x0800, true); h.setUint16(8, 0, true); h.setUint16(10, time, true); h.setUint16(12, date, true);
    h.setUint32(14, c, true); h.setUint32(18, f.data.length, true); h.setUint32(22, f.data.length, true); h.setUint16(26, nm.length, true); h.setUint16(28, 0, true);
    parts.push(h.buffer, nm, f.data);
    const e = new DataView(new ArrayBuffer(46));
    e.setUint32(0, 0x02014b50, true); e.setUint16(4, 20, true); e.setUint16(6, 20, true); e.setUint16(8, 0x0800, true); e.setUint16(10, 0, true); e.setUint16(12, time, true); e.setUint16(14, date, true);
    e.setUint32(16, c, true); e.setUint32(20, f.data.length, true); e.setUint32(24, f.data.length, true); e.setUint16(28, nm.length, true); e.setUint32(42, off, true);
    central.push(e.buffer, nm);
    off += 30 + nm.length + f.data.length;
  }
  let csize = 0; for (const p of central) csize += p.byteLength || p.length;
  const end = new DataView(new ArrayBuffer(22));
  end.setUint32(0, 0x06054b50, true); end.setUint16(8, files.length, true); end.setUint16(10, files.length, true); end.setUint32(12, csize, true); end.setUint32(16, off, true);
  return new Blob([...parts, ...central, end.buffer], { type: "application/zip" });
}
let exporting = false;
async function exportAll() {
  if (!ready || exporting) return;
  exporting = true; $("exp").disabled = true;
  const info = (s) => { $("expInfo").textContent = s; };
  const wasPlaying = playing;
  try {
    if (playing) setPlaying(false);
    const scene = pieceName(S.piece), end = scene === "End Titles";
    const secs = end ? 440 : Math.max(10, Math.round((parseFloat($("expMin").value) || 5) * 60));
    const seed = (Date.now() & 0xffff) | 1, cmds = [], keep = send;
    send = (m) => cmds.push(m);
    try { sendAll(); } finally { send = keep; }
    info("Playing the piece for its notes...");
    const first = await offlinePass(secs, seed, cmds, 0x3f, true);
    let tEnd = secs;                                          // End Titles: to the moment it would begin again
    if (end) for (const m of first.ev) { for (let i = 0; i < m.ev.length; i += 3) if (m.ev[i] === 0xf4) { tEnd = Math.min(tEnd, m.at); } }
    const r = { on: true, t0: 0, ev: [], active: new Set(), last: 0, notes: 0, bpm: par(P.TEMPO) || 72, scene, key: keyLine() };
    for (const m of first.ev) for (let i = 0; i < m.ev.length; i += 3) {
      const st = m.ev[i];
      if (st >= 0xf8 || st === 0xf4 || m.at > tEnd) continue;
      recEvent(m.at, st, m.ev[i + 1], m.ev[i + 2], r);
    }
    for (const key of r.active) r.ev.push({ s: tEnd, ch: key >> 7, on: 0, k: key & 127, v: 0 });
    const base = `Deckard-${scene.replace(/[^A-Za-z0-9]+/g, "-")}`, files = [{ name: `${base}.mid`, data: smf(r) }], skipped = [];
    for (let i = 0; i < STEMS.length; i++) {
      const [name, mask] = STEMS[i];
      info(`Rendering ${name} (${i + 1} of ${STEMS.length})...`);
      const buf = i === 0 ? first.buf : (await offlinePass(tEnd, seed, cmds, mask, false)).buf;
      const w = wavOf(buf, tEnd);
      if (w.peak < 0.002) { skipped.push(name); continue; }
      files.push({ name: `Stems/${String(i).padStart(2, "0")} ${name}.wav`, data: w.bytes });
    }
    info("Packing...");
    const blob = zipOf(files), a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = `${base}-${new Date().toISOString().slice(0, 16).replace(/[-:]/g, "").replace("T", "-")}.zip`;
    document.body.appendChild(a); a.click(); a.remove();
    setTimeout(() => URL.revokeObjectURL(a.href), 60000);
    const s = Math.round(tEnd);
    info(`Saved ${a.download}: ${r.notes} notes and ${files.length - 1} stems, ${Math.floor(s / 60)}:${String(s % 60).padStart(2, "0")}` + (skipped.length ? `. Silent, left out: ${skipped.join(", ")}.` : "."));
  } catch (err) {
    info("The export did not work: " + (err && err.message || err));
  } finally {
    exporting = false; $("exp").disabled = false;
    if (wasPlaying) setPlaying(true);
  }
}
