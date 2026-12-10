# fm1-vang1 for the M-VAVE FM-1

*Generative ambience of Blade Runner, a replicant of AMB-1.*

**[Try it in your browser](https://rontonic.github.io/fm1-vang1/)**

**What does a small synthesizer dream of?** fm1-vang1 is a generative ambient synth for the
M-VAVE FM-1: a replicant of AMB-1, brought to life with memories of a future city in the rain.
Inspired by Vangelis' score for Blade Runner, it makes its own soundscapes in real time, never quite the
same. Shape the dream with the knobs, or play your way into it.

fm1-vang1 is a fork of **[AMB-1](https://github.com/charlesvestal/fm1-amb) by Charles Vestal**, a
generative ambient machine for the M-VAVE FM-1. The instrument, its structure and the platform it
runs on are his work and that of the projects it builds on (see [Credits](#credits)). fm1-vang1 changes
the sound and the scenes into a homage to the film-score mood of Vangelis. It plays eight
scenes, and the keys let you add a lead voice of your own.

## What differs from AMB-1

- Eight new scenes: Los Angeles, Off-World, Replicant, Implants, Tears, Orion, Grain and End Titles.
- Tears follows a fixed chord form (intro, theme, climax, outro); Los Angeles, Grain and End Titles have written chords too; the other scenes are generative.
- The celesta has its own level (Chimes page; in the browser under Chimes). The chimes have their own level too, apart from the lead. Seven pad instruments: Brass, Pad, Strings, Choir, Velvet (two layered FM pairs; the default on Tears), Hollow (square waves under a slow resonant sweep; the default on Replicant) and Iron (a cold FM brass that swells on every chord; the default on Los Angeles).
- Los Angeles follows a written form (Style: Monument) over an unmoving D: Dm, Bb/D, Gm/D, Dm, Dm7, Bb/D and Gm/D, with a low rumble under it.
- Grain (Style: Grain) is for playing other instruments over, such as a looper or a sampler: eight written chords of three bars each (Dm7, Am7, Fmaj7, Am9, Dsus2, Em7, Gsus2, Cmaj7) from the notes D E F G A B C only, with the bass moving between D and A and a soft pad (Bright works as a low-pass filter there) and a drone on the root and fifth of each chord in place of the celesta. It follows a MIDI clock, and the chords change on the bar.
- End Titles (Style: Titles): only Dm(add9) and Bbmaj7 (they share D, F and A), sixteen bars each in wide open voicings, with a glass voice holding F through both. Over a round of about seven minutes the music grows in the drone (root, fifth, octave, ninth and a shimmer in the reverb), a filter that opens and closes slowly, a reverb of about 25 seconds, low wind and a lone melody on F, E and A, then strips down to a deep drone on D.
- Electric-piano, glass and celesta voices, a synth, reed-like or ribbon (FM) lead, and chord changes that cross over slowly.
- Just before a chord change, the keys that are new in the coming chord blink (Setup, Preview).
- Ambience layers: rain, city, a passing train and machine-room sounds.
- The heaviest audio loops run from RAM on the FM-1 (`.app_ram`) to keep the CPU load down.

All sounds are synthesised in the engine; it contains no samples, and no melody is transcribed from
any score.

## Try it

- **[Try the simulator in your browser](https://rontonic.github.io/fm1-vang1/fm1-vang1/fm1-vang1-simulator.html)** (no FM-1 needed)
- **[Download firmware](https://github.com/rontonic/fm1-vang1/releases)** (ready-built, for the FM-1)
- **[User guide](https://rontonic.github.io/fm1-vang1/fm1-vang1/fm1-vang1-guide.html)**

The simulator and guide are also single HTML files in [docs/fm1-vang1](docs/fm1-vang1) that you can download and open without a server.

## Install

Download the `.fwsc` file of the newest version from [Releases](https://github.com/rontonic/fm1-vang1/releases) (the files are named `amb-<version>.fwsc`),
or build it yourself (below), where it ends up as `app/build/amb.fwsc`. Flash it with M-Flasher, or with
`python3 base/tools/fm1_install.py <file.fwsc>`. Take a full backup of your FM-1 first.
Installing is at your own risk.

## Building and testing

fm1-vang1 is an app on [fm1-base](https://github.com/charlesvestal/fm1-base) (`base/`, a git submodule), so clone with
`--recursive`. The toolchain and prerequisites are in [BUILDING.md](BUILDING.md).

```
git clone --recursive https://github.com/rontonic/fm1-vang1
cd fm1-vang1
sh tests/run_tests.sh      # the instrument and the app in a simulator
./build.sh                 # app/build/amb.fwsc
```

[docs/MANUAL.md](docs/MANUAL.md) started as AMB-1's manual and parts of it still describe AMB-1.

## Credits

**AMB-1 is by [Charles Vestal](https://github.com/charlesvestal)**, and fm1-vang1 would not exist without it.
Its idea comes from Brian Eno's generative music. The reverb is Jon Dattorro's plate ("Effect Design,
Part 1", JAES 1997), as in [FoMni-1](https://github.com/charlesvestal/fm1-fomni); the Euclidean
rhythms are Godfried Toussaint's reading of Bjorklund's algorithm. It is built on
[fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp),
from [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments). The idea of running
FM-1 firmware in the browser comes from [Groove OS](https://www.groove-os.com/).

The fm1-vang1 changes were developed by Ronny Selnes with the help of Claude.

## Licence

MPL-2.0, as AMB-1; see [LICENSE](LICENSE) and [LICENSING.md](LICENSING.md).

fm1-vang1 is an unofficial fan project. It is not affiliated with or endorsed by Charles Vestal, M-VAVE,
Vangelis or his estate, the makers or rights holders of *Blade Runner*, Brian Eno or Hügelton
Instruments. All trademarks belong to their owners.
