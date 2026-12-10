/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The instrument: a generative ambient garden. Four layers draw on one pool of notes (a scale:
 * the root plus up to eleven more pitch classes) and one chord that drifts slowly through it:
 *
 *   PAD     four breathing voices: each swells in, hangs and fades on its own cycle (unequal lengths,
 *           as the loops of Music for Airports), taking its note of the chord as it starts, so the
 *           chord forms and dissolves. Detuned saws and a sub through a resonant low-pass with a slow
 *           envelope of its own, drifting, with late vibrato and a ribbon's glide. Two colours, by
 *           piece: Brass and Pad.
 *           The chord moves every DRIFT (20 s .. 5 min): voices on shared
 *           notes hold, the others breathe in anew.
 *   LEAD    the loops of unequal length (13, 17, 23, 29 quarter notes) now play a soft electric piano,
 *           sparsely; over them one singing lead, as a CS-80 on its ribbon: short phrases of long
 *           notes, gliding, with long silences. EVOLVE changes a note now and then; DENSITY sets how
 *           much both play.
 *   BASS    a sine and its sub-octave on the chord's root (now and then its fifth), gliding.
 *   AMBIENCE where the pulse was: rain and single drops, the city (traffic, craft, a horn, glass), a machine that visits, and now and then a distant timpani
 *           stroke on the chord's root (BOOMS how often, WIND, RAIN).
 *
 * Over it all, the ARC: a slow tide, minutes long, between sparse (fewer bells, a darker vowel, a quieter
 * pulse, more reverb) and full; MOTION sets how far it goes. And rests: with EVOLVE, the pulse
 * sits out a few bars, the bass a chord, a bell loop a pass.
 * Then, after Discreet Music's chain, an Echoplex (160 ms, fed back) and a tape loop (to ~5.6 s, two
 * heads, each repeat darker), and Dattorro's plate (from FoMni), fed generously: the space is most of
 * what is heard.
 * FREEZE holds the chord and lets the plate ring on forever.
 *
 * Threads: en_render() runs in the audio interrupt. Everything else posts commands, which the render
 * drains at the start of a block; the state below marked (UI) is written by the render and only read
 * elsewhere. Float only, no libm: fastmath.h. */
#pragma once
#include <stdint.h>

#define EN_SR 44100.0f
#define EN_NLOOP 4                     /* bell tape loops */
#define EN_LOOP_MAX 29
#define EN_NDRUM 3                     /* pulse: thump, closed hat, open hat */
#define EN_NPAD 4                      /* pad voices */

/* modes: pools relative to the root (bit i: root + i semitones) */
enum { MODE_IONIAN, MODE_DORIAN, MODE_PHRYGIAN, MODE_LYDIAN, MODE_MIXOLYDIAN, MODE_AEOLIAN, MODE_PENT_MAJ,
       MODE_PENT_MIN, EN_NMODES };
extern const char *const EN_MODE_NAME[EN_NMODES];
extern const uint16_t EN_MODE_POOL[EN_NMODES];
extern const char *const EN_NOTE_NAME[12];
extern const uint8_t EN_LOOP_LEN[EN_NLOOP];
extern const uint8_t EN_DRUM_N[EN_NDRUM];

/* parameters: value ranges in en_param_info() */
enum {
    P_PAD, P_BELLS, P_BASS, P_PULSE,                  /* layer levels */
    P_DENSITY, P_EVOLVE, P_DRIFT, P_CHIMEVOL,         /* motion; the chimes' own level (once the booms', which never sounded) */
    P_ECHO, P_ETIME, P_REVERB, P_SIZE,                /* space */
    P_BRIGHT, P_SWELL, P_BTONE, P_MOTION,             /* tone */
    P_TUNE, P_MIDI, P_TEMPO, P_ROOT, P_MODE, P_BOCT,  /* setup, panel encoders, bell octave */
    P_PADTONE,                                        /* the pad's colour, set by the piece: Brass .. Iron */
    P_BASSOCT, P_GLIDE, P_FIFTH,                      /* bass: its octave, its glide, how often it leans on the fifth */
    P_SWING, P_HATS,                                  /* ambience: the city, the rain */
    P_MACHINE,                                        /* ambience: the machine that visits now and then */
    P_LEADVOICE,                                      /* the lead's voice, kept with the piece: Synth, Sax, Ribbon */
    P_KEYS,                                           /* the keys: Crisp, Soft (lower and rounder), Glass (no strike) */
    P_STYLE,                                          /* how the piece moves: Free, Hymn (Tears' written form), Monument (Los Angeles'), Grain or Titles (End Titles) */
    P_CELVOL,                                         /* the celesta's own level, apart from the lead's */
    P_NPARAMS
};
typedef struct {
    const char *name;
    int16_t lo, hi, def;
} en_param_t;
const en_param_t *en_param_info(int i);
void en_param_text(int i, int v, char *buf);   /* the value as the screen shows it (10 bytes) */

/* commands (main loop -> render) */
void en_init(void);
void en_set(int param, int value);
void en_pool(uint32_t pool);                   /* the scale, relative to the root (bit 0 always set) */
void en_play(int on);                          /* the garden grows / rests (the tails ring on) */
void en_next(void);                            /* the next chord: on the next bar (now while resting) */
void en_freeze(int on);
void en_seed(uint32_t s);                      /* stir some entropy into the generators */
void en_scene(int i);                          /* which scene is playing (Implants: the machine a rare visitor) */
void en_panic(void);                           /* everything quiet, now */
/* the player's lead: one voice, the last key down sounds; the generated lead keeps out while keys are
 * held and for a while after */
void en_key(int note, int on);                 /* a key, as a MIDI note, down or up */
void en_key_free(int free);                    /* 0: a key outside the scale sounds the nearest note in it */
void en_key_fall(void);                        /* the ribbon: the held note slides an octave down */
extern volatile uint8_t en_key_note;           /* (UI) the player's sounding note, 0 none */
extern volatile uint16_t en_key_mask;          /* (UI) bit pc: that key sounds as pressed */
extern volatile uint8_t en_key_state;          /* (UI) 0 the generated lead, 1 waiting to return, 2 keys held */
void en_regrow(void);                          /* a new piece: fresh loops, the home chord */
/* MIDI clock in (as FoMni): ticks drive the 1/16 grid (6 a step) while they keep coming */
enum { EN_CLK_TICK, EN_CLK_START, EN_CLK_CONTINUE, EN_CLK_STOP };
void en_clock(int msg);

/* the render (audio ISR): n stereo frames, 24-bit in int32; gain Q12 (the MASTER pot) */
void en_render(int32_t *out_lr, uint32_t n, uint32_t gain_q12);

/* MIDI out, from the render: the app sends it (USB); status, data 1, data 2 */
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2);

/* state for the screen (UI) */
extern volatile uint8_t en_playing, en_frozen, en_ext;
extern volatile uint8_t en_chord[EN_NPAD];     /* the chord's notes (MIDI), pad voices' targets */
extern volatile uint8_t en_chord_root;         /* the chord's root, MIDI pitch class 0..11 */
extern volatile uint16_t en_form;              /* the hymn's written chord: (place + 1) * 16 + key root, else 0 */
extern volatile uint8_t en_chord_n;            /* its distinct tones, as the pad voices them: 2 to 4 */
extern volatile float en_drift;                /* 0..1: how far to the next chord */
extern volatile uint16_t en_next_mask;         /* (UI) in the last 2.5 s or so before a chord change: bit pc, the
                                                * tones the coming chord has and this one has not; else 0 */
extern volatile uint8_t en_next_on;            /* .. 1: in a flash, their keys' light turned over; the flashes come
                                                * twice as fast in the last second */
extern volatile uint8_t en_next_ok, en_next_pc[5], en_next_n;   /* (UI) the whole coming chord: pitch classes, else en_next_form */
extern volatile uint16_t en_next_form, en_next_all, en_drone_mask;           /* the hymn's coming chord (as en_form); the drone's tones (bit pc) */
extern volatile float en_left_s, en_drone_lvl, en_keys_gate, en_cel_note, en_cel_count;                  /* seconds to the chord change; the drone's level 0..1 */
extern volatile uint8_t en_lead_note, en_bass_note;             /* the lead's and the bass's note (MIDI), 0: silent */
extern volatile float en_pad_level, en_bass_level;
extern volatile uint8_t en_loop_pos[EN_NLOOP];
extern volatile int8_t en_loop_note[EN_NLOOP][EN_LOOP_MAX];   /* -1 rest, else the slot's offset */
extern volatile float en_loop_glow[EN_NLOOP];  /* 0..1: a bell just rang from this loop */
extern volatile uint8_t en_drum_pos[EN_NDRUM];
extern volatile uint32_t en_drum_pat[EN_NDRUM];/* bit i: a hit on step i */
extern volatile float en_drum_glow[EN_NDRUM];
extern volatile uint32_t en_bars;              /* sixteenths played since start (for tests) */
extern volatile float en_arc;                  /* the arc, -1 sparse .. +1 full (times Motion) */
extern volatile uint8_t en_pulse_rest;         /* the pulse is sitting a few bars out */
extern volatile uint8_t en_pad_note[EN_NPAD];  /* the note each voice sings now (MIDI) */
extern volatile float en_pad_amp[EN_NPAD];     /* and how loud */

/* the pure parts, for the tests and the screen */
uint32_t en_euclid(int k, int n, int rot);     /* Bjorklund's pattern, as a bitmask (bit 0 = step 0) */
int en_scale(uint32_t pool, int *steps);       /* the pool's pitch classes (relative), ascending; count */
/* the chord on scale degree deg: its tones (MIDI pitch classes, absolute), 3 or 4 of them; count */
int en_chord_tones(uint32_t pool, int root, int deg, int *pcs);
/* voice leading: new pad notes for the tones, each voice moving as little as possible, all in lo..hi */
void en_voice_lead(const int *from, const int *pcs, int ntones, int *to, int lo, int hi);
const char *en_chord_label(void);            /* the hymn's written chord ("Bm7/D"), else "" */
const char *en_form_name(int i, int root, char *buf16);        /* chord i of the form, in key root */
const char *en_chord_name(const int *pcs, int n, char *buf);   /* "Em7", "Dsus4", "C" ... */

/* the pieces: recipes for every parameter (Tune and MIDI out included, but they are the player's) */
#define EN_NPIECES 8
const char *en_piece_name(int i);
void en_piece(int i, int16_t *par, uint16_t *pool);
