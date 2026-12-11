#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Deckard: the web simulator with MIDI for a DAW (record to a .mid file, live out through Web MIDI, controllers).
It is the fm1-vang1 simulator (web/app) with a few pieces added here, so the two stay apart: web/app is not touched,
and a change there reaches Deckard when this is run again. Every edit must match exactly once, or the build stops.

    python3 web/deckard/build.py OUTDIR      ->  OUTDIR/index.html, OUTDIR/worklet.js   (the engine: build.sh)
"""
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
APP = HERE.parent / "app"
out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)


def edit(text, pairs, what):
    for old, new in pairs:
        if text.count(old) != 1:
            sys.exit(f"{what}: expected one match, found {text.count(old)}: {old[:70]!r}")
        text = text.replace(old, new)
    return text


page = (APP / "index.html").read_text()
page = edit(page, [
    # the name: Deckard, and its own saved settings (not the fm1-vang1 simulator's)
    ("<title>fm1-vang1 · ", "<title>Deckard · "),
    ('content="fm1-vang1: generative', 'content="Deckard: generative'),
    ("<h1>fm1-vang1</h1>", "<h1>Deckard</h1>"),
    ('artist: "fm1-vang1"', 'artist: "Deckard"'),
    ('"Vang1 has the lead"', '"Deckard has the lead"'),
    ('const STORE = "vang-app-10";', 'const STORE = "deckard-app-1";'),
    # Deckard keeps End Titles (the simulator does not offer it for now)
    ("const HIDDEN_PIECES = 1;", "const HIDDEN_PIECES = 0;"),
    # the MIDI box, its style and its code
    ('    <div id="keybox"></div>', (HERE / "midi.html").read_text() + '    <div id="keybox"></div>'),
    ("</style>", (HERE / "midi.css").read_text() + "</style>"),
    ("// ------------------------------------------------------------------ the controls: plain tables in fieldsets",
     (HERE / "midi.js").read_text() + "// ------------------------------------------------------------------ the controls: plain tables in fieldsets"),
    # the page asks for MIDI only when a port or a recording wants it
    ('  send({ t: "set", p: P.MIDI, v: 0 });', '  send({ t: "set", p: P.MIDI, v: midiWanted() ? 1 : 0 });'),
    ('        else if (m.t === "state") { state = m.st; drumPat = m.pat; moving = true; watch(); paintKeys(); }',
     '        else if (m.t === "state") { state = m.st; drumPat = m.pat; moving = true; watch(); paintKeys(); }\n'
     '        else if (m.t === "midi") midiIn(m);\n        else if (m.t === "mark") midiMark(m);'),
    ('    $("play").hidden = false;\n', '    $("play").hidden = false;\n    $("rec").disabled = false;\n    $("exp").disabled = false;\n'),
    ('  $("go").onclick = begin;',
     '  $("go").onclick = begin;\n  $("rec").onclick = recToggle;\n  $("midiFind").onclick = midiFind;\n'
     '  $("midiPort").onchange = midiPick;\n  $("midiTest").onclick = midiTest;\n  $("exp").onclick = exportAll;'),
], "index.html")
(out / "index.html").write_text(page)

worklet = (APP / "worklet.js").read_text()
worklet = edit(worklet, [
    ('      case "vis": this.visible = !!m.v; break;',
     '      case "vis": this.visible = !!m.v; break;\n'
     '      case "stem": ex.app_stem(m.v >>> 0); break;                         // which voices are in the mix (the stems)\n'
     '      case "mark": this.port.postMessage({ t: "mark", at: currentTime }); break;   // everything after this reply is later than the mark'),
    ("    if (out[1]) out[1].set(this.r);",
     "    if (out[1]) out[1].set(this.r);\n"
     "    const mn = ex.app_midi_n();                        // the engine's MIDI from this quantum (only while the MIDI parameter is on)\n"
     "    if (mn) {\n"
     "      const ev = new Uint8Array(ex.memory.buffer, ex.app_midi_buf(), mn * 3).slice();\n"
     "      ex.app_midi_clear();\n"
     '      this.port.postMessage({ t: "midi", ev, at: currentTime }, [ev.buffer]);\n'
     "    }"),
], "worklet.js")
(out / "worklet.js").write_text(worklet)
print(f"deckard: {out} (index.html {len(page)} B, worklet.js {len(worklet)} B)")
