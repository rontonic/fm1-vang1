/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The instrument (amb.h). One compilation unit, -O2. */
#include "amb.h"
#include "fastmath.h"

#if defined EN_HOST || defined PLAT_HOST
#define EN_POOL
#else
#define EN_POOL __attribute__((section(".pool")))
#endif
/* The per-sample loops run from RAM on the FM-1 (section .app_ram, as base's plat.h PLAT_RAM_CODE): from the
 * flash they wait on its cache. RAM code may call nothing in the flash, so each loop takes everything it calls
 * into itself (flatten); the flash code reaches it through a pointer (EN_CALL: a direct call does not reach).
 * The host and the web: plain functions. */
#define EN_INLINE static inline __attribute__((always_inline))
#if defined EN_HOST || defined PLAT_HOST
#define EN_RAM
#define EN_CALL(fn) (fn)
#else
#define EN_RAM __attribute__((section(".app_ram"), noinline, flatten))
EN_INLINE void *en_far_ptr(void *fn)
{
    void *volatile held = fn;           /* read back from memory: the compiler no longer knows the target */
    return held;
}
#define EN_CALL(fn) ((__typeof__(&(fn)))en_far_ptr((void *)&(fn)))
#endif
#define BARRIER() __asm__ volatile("" ::: "memory")

const char *const EN_NOTE_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
const char *const EN_MODE_NAME[EN_NMODES] = {"Ionian", "Dorian", "Phrygian", "Lydian", "Mixolyd.", "Aeolian",
                                             "Pent maj", "Pent min"};
#define B(a, b, c, d, e, f, g) (1u << (a) | 1u << (b) | 1u << (c) | 1u << (d) | 1u << (e) | 1u << (f) | 1u << (g))
const uint16_t EN_MODE_POOL[EN_NMODES] = {
    B(0, 2, 4, 5, 7, 9, 11), B(0, 2, 3, 5, 7, 9, 10), B(0, 1, 3, 5, 7, 8, 10), B(0, 2, 4, 6, 7, 9, 11),
    B(0, 2, 4, 5, 7, 9, 10), B(0, 2, 3, 5, 7, 8, 10), B(0, 2, 4, 7, 9, 9, 9),  B(0, 3, 5, 7, 10, 10, 10)};
#undef B
const uint8_t EN_LOOP_LEN[EN_NLOOP] = {13, 17, 23, 29};
const uint8_t EN_DRUM_N[EN_NDRUM] = {16, 12, 7};

static const en_param_t PARAMS[P_NPARAMS] = {
    {"Pad", 0, 100, 60},      {"Lead", 0, 100, 65},    {"Bass", 0, 100, 45},     {"Ambience", 0, 100, 40},
    {"Density", 0, 100, 40},  {"Evolve", 0, 100, 35},   {"Drift", 0, 100, 25},    {"Chime level", 0, 100, 65},
    {"Echo", 0, 100, 45},     {"Echo time", 0, 5, 3},   {"Reverb", 0, 100, 65},   {"Size", 0, 100, 80},
    {"Bright", 0, 100, 40},   {"Swell", 0, 100, 60},    {"Lead tone", 0, 100, 50}, {"Motion", 0, 100, 50},
    {"Tune", -50, 50, 0},     {"MIDI out", 0, 1, 1},    {"Tempo", 30, 120, 72},   {"Root", 0, 11, 2},
    {"Mode", 0, EN_NMODES - 1, 1}, {"Lead oct", -2, 2, 0}, {"Pad tone", 0, 6, 0},
    {"Bass oct", -1, 1, 0},   {"Glide", 0, 100, 20},    {"Fifth", 0, 100, 35},
    {"City", 0, 100, 5},      {"Rain", 0, 100, 20},
    {"Machine", 0, 100, 10},  {"Voice", 0, 2, 0},     {"Chimes", 0, 3, 0},
    {"Style", 0, 4, 0},        {"Celesta", 0, 100, 50},
};
const en_param_t *en_param_info(int i) { return (i >= 0 && i < P_NPARAMS) ? &PARAMS[i] : &PARAMS[0]; }

/* the pieces: eight recipes for the whole garden (the FM-1's PRESETS, the web app's cards). Tune and
 * MIDI out are taken from here by neither: they belong to the player, not the piece */
/*                     Pad Bel Bas Pul  Den Evo Dri Hit  Ech ET Rev Siz  Bri Swe Ton Mot  Tun MI Tem Rt Md Oc  PT  BO Gli Fif  Swi Hat Mac Voi Key Sty
 * (PT: the pad's colour, 0 Brass, 1 Pad; BO: the bass's octave) */
static const struct {
    const char *name;
    int8_t v[P_NPARAMS];
} PIECES[EN_NPIECES] = {
    {"Los Angeles", {60, 60, 55, 35, 70, 35, 12, 60, 45, 3, 65, 82, 40, 50, 70, 50, 0, 1, 72, 2, 5, 0, 6, 0, 0, 0, 20, 35, 25, 1, 1, 2, 50}},
    {"Off-World",   {40, 80, 15, 35, 30, 25, 30, 80, 65, 4, 80, 92, 22, 70, 8, 35, 0, 1, 60, 0, 5, -1, 1, 0, 0, 0, 15, 0, 0, 0, 0, 0, 50}},
    {"Replicant",   {52, 55, 55, 35, 35, 40, 30, 55, 30, 0, 60, 75, 68, 30, 30, 55, 0, 1, 96, 9, 1, 0, 5, 0, 0, 45, 20, 40, 0, 0, 2, 0, 50}},
    {"Implants",    {45, 30, 55, 35, 20, 5, 8, 30, 40, 3, 70, 85, 35, 65, 30, 70, 0, 1, 64, 7, 5, 0, 3, 0, 0, 45, 75, 30, 30, 0, 0, 0, 50}},
    {"Tears",       {55, 72, 40, 25, 22, 15, 0, 72, 15, 3, 66, 82, 34, 75, 42, 25, 0, 1, 52, 2, 3, 0, 4, 0, 25, 0, 0, 40, 0, 2, 3, 1, 50}},
    {"Orion",       {55, 55, 60, 45, 35, 60, 15, 55, 45, 3, 70, 88, 38, 60, 30, 95, 0, 1, 52, 1, 2, 0, 0, -1, 0, 55, 10, 35, 25, 0, 0, 0, 50}},
    {"Grain",       {65, 25, 40, 0, 20, 0, 0, 25, 25, 3, 60, 80, 30, 50, 30, 30, 0, 1, 72, 2, 1, 0, 2, -1, 0, 0, 0, 0, 0, 2, 1, 3, 70}},
    {"End Titles",  {55, 40, 45, 25, 25, 0, 0, 40, 20, 4, 74, 95, 30, 90, 30, 40, 0, 1, 64, 2, 5, 0, 4, -1, 0, 0, 0, 0, 0, 2, 1, 4, 70}},
};

const char *en_piece_name(int i) { return PIECES[(unsigned)i < EN_NPIECES ? i : 0].name; }
void en_piece(int i, int16_t *par, uint16_t *pool)
{
    int p;
    i = (unsigned)i < EN_NPIECES ? i : 0;
    for (p = 0; p < P_NPARAMS; p++)
        par[p] = PIECES[i].v[p];
    *pool = EN_MODE_POOL[PIECES[i].v[P_MODE]];
}

static const char *const ETIME_NAME[6] = {"1/4.", "1/2", "1/2.", "1 bar", "2 bars", "4 bars"};
static const float ETIME_BEATS[6] = {1.5f, 2.0f, 3.0f, 4.0f, 8.0f, 16.0f};

static char *itoa_s(int v, char *b)
{
    char t[8];
    int n = 0, neg = v < 0;
    if (neg)
        v = -v;
    do {
        t[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && n < 6);
    if (neg)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}

static float drift_secs(int v) { return 20.0f * fm_exp2f((float)v * 0.039069f); }   /* 20 s .. 5 min */

void en_param_text(int i, int v, char *b)
{
    static const char *const ONOFF[2] = {"Off", "On"};
    const char *s = 0;
    if (i == P_ETIME)
        s = ETIME_NAME[(unsigned)v < 6u ? v : 0];
    else if (i == P_MIDI)
        s = ONOFF[v ? 1 : 0];
    else if (i == P_PADTONE)
        s = v == 6 ? "Iron" : v == 5 ? "Hollow" : v == 4 ? "Velvet" : v == 3 ? "Choir" : v == 2 ? "Strings" : v ? "Pad" : "Brass";
    else if (i == P_LEADVOICE)
        s = v == 2 ? "Ribbon" : v ? "Sax" : "Synth";
    else if (i == P_KEYS)
        s = v == 3 ? "Celesta" : v == 2 ? "Glass" : v ? "Soft" : "Crisp";
    else if (i == P_STYLE)
        s = v == 4 ? "Titles" : v == 3 ? "Grain" : v == 2 ? "Monument" : v ? "Hymn" : "Free";
    else if (i == P_MODE)
        s = EN_MODE_NAME[(unsigned)v < EN_NMODES ? v : 0];
    else if (i == P_ROOT)
        s = EN_NOTE_NAME[(unsigned)v < 12u ? v : 0];
    if (s) {
        int k = 0;
        while (s[k] && k < 9) {
            b[k] = s[k];
            k++;
        }
        b[k] = 0;
        return;
    }
    if (i == P_DRIFT) {
        int sec = (int)(drift_secs(v) + 0.5f);
        if (sec < 60) {
            b = itoa_s(sec, b);
            *b++ = 's';
            *b = 0;
        } else {
            b = itoa_s(sec / 60, b);
            *b++ = ':';
            *b++ = (char)('0' + sec % 60 / 10);
            *b++ = (char)('0' + sec % 10);
            *b = 0;
        }
        return;
    }
    if ((i == P_TUNE || i == P_BOCT || i == P_BASSOCT) && v > 0)
        *b++ = '+';
    itoa_s(v, b);
}

/* ------------------------------------------------------- the pure parts --- */
uint32_t en_euclid(int k, int n, int rot)
{
    /* Bjorklund's algorithm (as Toussaint's "The Euclidean Algorithm Generates Traditional Musical
     * Rhythms"): k groups "x" and n - k groups ".", the remainders folded onto the heads until at most
     * one remains. Groups are bit strings, LSB first: (bits, length). */
    uint32_t gb[32], m = 0;
    uint8_t gl[32];
    int ng, heads, tails, i, pos = 0;
    if (n <= 0 || n > 32 || k <= 0)
        return 0;
    if (k > n)
        k = n;
    for (i = 0; i < n; i++) {
        gb[i] = i < k ? 1u : 0u;
        gl[i] = 1;
    }
    ng = n;
    heads = k;
    tails = n - k;
    while (tails > 1 && heads > 0) {
        int pairs = heads < tails ? heads : tails;
        for (i = 0; i < pairs; i++) {           /* a tail onto each head */
            gb[i] |= gb[ng - pairs + i] << gl[i];
            gl[i] = (uint8_t)(gl[i] + gl[ng - pairs + i]);
        }
        if (heads > tails) {                    /* the unpaired heads become the new tails */
            tails = heads - pairs;
            heads = pairs;
        } else {
            tails -= pairs;
            heads = pairs;
        }
        ng = heads + tails;
    }
    for (i = 0; i < ng; i++) {
        uint32_t j;
        for (j = 0; j < gl[i]; j++)
            if (gb[i] >> j & 1u)
                m |= 1u << (((pos + (int)j + rot) % n + n) % n);
        pos += gl[i];
    }
    return m;
}

int en_scale(uint32_t pool, int *steps)
{
    int i, m = 0;
    pool |= 1u;
    for (i = 0; i < 12; i++)
        if (pool >> i & 1u)
            steps[m++] = i;
    return m;
}

int en_chord_tones(uint32_t pool, int root, int deg, int *pcs)
{
    static const uint8_t OFF[7] = {0, 2, 4, 6, 1, 3, 5};   /* stacked thirds, then what's left */
    int st[12], m = en_scale(pool, st), want, n = 0, i, j;
    want = m >= 6 ? 4 : 3;
    deg = ((deg % m) + m) % m;
    for (i = 0; i < 7 && n < want; i++) {
        int pc = (root + st[(deg + OFF[i]) % m]) % 12, dup = 0;
        for (j = 0; j < n; j++)
            dup |= pcs[j] == pc;
        if (!dup)
            pcs[n++] = pc;
    }
    return n;
}

static int nearest(int from, int pc, int lo, int hi)    /* the note of class pc nearest from, in lo..hi */
{
    int n = from + ((pc - from) % 12 + 12) % 12;          /* at or above */
    if (n - from > 6)
        n -= 12;
    while (n < lo)
        n += 12;
    while (n > hi)
        n -= 12;
    return n;
}

void en_voice_lead(const int *from, const int *pcs, int nt, int *to, int lo, int hi)
{
    static const uint8_t PERM[24][4] = {
        {0, 1, 2, 3}, {0, 1, 3, 2}, {0, 2, 1, 3}, {0, 2, 3, 1}, {0, 3, 1, 2}, {0, 3, 2, 1},
        {1, 0, 2, 3}, {1, 0, 3, 2}, {1, 2, 0, 3}, {1, 2, 3, 0}, {1, 3, 0, 2}, {1, 3, 2, 0},
        {2, 0, 1, 3}, {2, 0, 3, 1}, {2, 1, 0, 3}, {2, 1, 3, 0}, {2, 3, 0, 1}, {2, 3, 1, 0},
        {3, 0, 1, 2}, {3, 0, 2, 1}, {3, 1, 0, 2}, {3, 1, 2, 0}, {3, 2, 0, 1}, {3, 2, 1, 0}};
    int t[4], p, v, best = 1 << 30;
    for (v = 0; v < 4; v++)
        t[v] = pcs[v < nt ? v : 0];                        /* three tones: the root doubled */
    for (p = 0; p < 24; p++) {
        int c = 0, n[4], a, b;
        for (v = 0; v < 4; v++) {
            n[v] = nearest(from[v], t[PERM[p][v]], lo, hi);
            c += n[v] > from[v] ? n[v] - from[v] : from[v] - n[v];
        }
        for (a = 0; a < 4; a++)                            /* no two voices on one note */
            for (b = a + 1; b < 4; b++)
                if (n[a] == n[b])
                    c += 40;
        if (c < best) {
            best = c;
            for (v = 0; v < 4; v++)
                to[v] = n[v];
        }
    }
}

const char *en_chord_name(const int *pcs, int n, char *buf)
{
    uint32_t iv = 0;
    int i, k = 0, third, fifth;
    const char *q = "", *r = EN_NOTE_NAME[pcs[0] % 12];
    for (i = 1; i < n; i++)
        iv |= 1u << ((pcs[i] - pcs[0] + 12) % 12);
    third = iv >> 4 & 1u ? 4 : iv >> 3 & 1u ? 3 : 0;
    fifth = iv >> 7 & 1u ? 7 : iv >> 6 & 1u ? 6 : iv >> 8 & 1u ? 8 : 0;
    if (third == 4) {
        q = fifth == 8 ? "aug" : iv >> 11 & 1u ? "M7" : iv >> 10 & 1u ? "7" : iv >> 9 & 1u ? "6"
            : iv >> 2 & 1u ? "add9" : "";
    } else if (third == 3) {
        if (fifth == 6)
            q = iv >> 10 & 1u ? "m7b5" : iv >> 9 & 1u ? "dim7" : "dim";
        else
            q = iv >> 10 & 1u ? "m7" : iv >> 11 & 1u ? "mM7" : iv >> 9 & 1u ? "m6" : iv >> 2 & 1u ? "madd9" : "m";
    } else {
        q = iv >> 5 & 1u ? (iv >> 10 & 1u ? "7sus4" : "sus4") : iv >> 2 & 1u ? "sus2" : "5";
    }
    while (*r)
        buf[k++] = *r++;
    while (*q)
        buf[k++] = *q++;
    buf[k] = 0;
    return buf;
}

/* ------------------------------------------------------------ commands --- */
enum { C_SET, C_POOL, C_PLAY, C_NEXT, C_FREEZE, C_SEED, C_PANIC, C_CLOCK, C_REGROW, C_KEY, C_KEYFREE, C_KEYFALL };
#define QN 64u
static uint32_t q[QN];
static volatile uint32_t q_w, q_r;
static void post(uint32_t c, int a, int b)
{
    uint32_t w = q_w;
    if (w - q_r >= QN)
        return;                                   /* full: dropped (never, at the UI's rate) */
    q[w % QN] = c << 24 | ((uint32_t)a & 0xFFu) << 16 | ((uint32_t)b & 0xFFFFu);
    BARRIER();
    q_w = w + 1;
}
void en_set(int p, int v) { post(C_SET, p, v); }
void en_pool(uint32_t pool) { post(C_POOL, 0, (int)(pool & 0xFFFu)); }
void en_play(int on) { post(C_PLAY, on, 0); }
void en_next(void) { post(C_NEXT, 0, 0); }
void en_freeze(int on) { post(C_FREEZE, on, 0); }
void en_seed(uint32_t s) { post(C_SEED, 0, (int)(s & 0xFFFFu)); }
void en_panic(void) { post(C_PANIC, 0, 0); }
void en_clock(int msg) { post(C_CLOCK, msg, 0); }
void en_regrow(void) { post(C_REGROW, 0, 0); }
void en_key(int note, int on) { if (note >= 0 && note < 128) post(C_KEY, note, on != 0); }
void en_key_free(int f) { post(C_KEYFREE, f != 0, 0); }
void en_key_fall(void) { post(C_KEYFALL, 0, 0); }
volatile uint8_t en_key_note, en_key_state;
volatile uint16_t en_key_mask;

/* -------------------------------------------------------------- state --- */
volatile uint8_t en_playing, en_frozen, en_ext;
volatile uint16_t en_next_mask;
volatile uint8_t en_next_on;
volatile uint8_t en_chord[EN_NPAD], en_chord_root, en_chord_n;
volatile uint16_t en_form;
volatile uint8_t en_next_ok, en_next_pc[5], en_next_n, en_lead_note, en_bass_note;   /* (UI) the whole coming chord, and who sings what */
volatile uint16_t en_next_form, en_next_all, en_drone_mask;
volatile float en_left_s, en_drone_lvl, en_keys_gate, en_cel_note, en_cel_count;   /* (UI) the last celesta note and how many have sounded */
volatile float en_drift, en_pad_level, en_bass_level;
volatile uint8_t en_loop_pos[EN_NLOOP];
volatile int8_t en_loop_note[EN_NLOOP][EN_LOOP_MAX];
volatile float en_loop_glow[EN_NLOOP];
volatile uint8_t en_drum_pos[EN_NDRUM];
volatile uint32_t en_drum_pat[EN_NDRUM];
volatile float en_drum_glow[EN_NDRUM];
volatile uint32_t en_bars;
volatile float en_arc;
volatile uint8_t en_pulse_rest;
volatile uint8_t en_pad_note[EN_NPAD];
volatile float en_pad_amp[EN_NPAD];

static int16_t par[P_NPARAMS];
static uint32_t pool = 0xAADu;                  /* Ionian until told */
static int nsteps, steps[12];                   /* the scale */
static int deg;                                 /* the chord's scale degree */
static int chord_pcs[5], chord_nt;
static float tunefac = 1.0f;
static uint32_t rng = 0x9E3779B9u;

static uint32_t rnd(void)                       /* Marsaglia's xorshift (Xorshift RNGs, 2003): shifts 13, 17, 5 */
{
    uint32_t x = rng;
    x = x ^ (x << 13);
    x = x ^ (x >> 17);
    rng = x ^ (x << 5);
    return rng;
}
static float frand(void) { return (float)(rnd() >> 8) * (1.0f / 16777216.0f); }
static int irand(int n) { return n > 0 ? (int)((rnd() >> 8) % (uint32_t)n) : 0; }

static void midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    if (par[P_MIDI])
        en_midi_out(st, d1, d2);
}

static float mtof(float n) { return 440.0f * tunefac * fm_exp2f((n - 69.0f) * (1.0f / 12.0f)); }

/* a sine table: 1024 points a turn, plus one */
#define SN 1024
static float sint[SN + 1];
#define CLIP_N 1024                             /* the output clipper's tanh: 0..8 */
static float clip_t[CLIP_N + 1];
static inline float sine(float ph)              /* ph in turns, any value >= 0 */
{
    float x = (ph - (float)(int)ph) * (float)SN;
    int i = (int)x;
    float f = x - (float)i;
    return sint[i] + (sint[i + 1] - sint[i]) * f;
}

/* ------------------------------------------------- slow random motion --- */
#define NMOD 9                                  /* 0..5 the pads', 6..8 the echo's */
#define NMOD_PAD 6
static struct {
    float v, tgt, rate;
    uint32_t left;                              /* samples until a new target */
} mod[NMOD];

static void mods_step(uint32_t n)
{
    int i;
    for (i = 0; i < NMOD; i++) {
        if (mod[i].left <= n) {
            float secs = 7.0f + 33.0f * frand();
            mod[i].tgt = frand() * 2.0f - 1.0f;
            mod[i].left = (uint32_t)(secs * EN_SR);
            mod[i].rate = (float)n / (secs * EN_SR * 0.5f);
        } else {
            mod[i].left -= n;
        }
        mod[i].v += (mod[i].tgt - mod[i].v) * fm_minf(mod[i].rate, 1.0f);
    }
}
static float motion;                            /* 0..1: Motion */

/* ---------------------------------------------------------------- pad --- */
/* Breathing voices in the manner of a CS-80: each swells in, hangs and fades on its own cycle (unequal
 * lengths, set by Swell), taking its note of the chord as it starts. A voice is two detuned saws and a
 * triangle an octave down, through a resonant low-pass (TPT SVF, Zavalishin) with its own slow
 * envelope: the filter blooms behind the loudness, settles, and closes long. Each voice drifts in
 * pitch by itself and takes up a vibrato late in the note; it never slides.
 * Two colours, by piece: Brass (24 dB, resonant, a wide filter sweep) and Pad (12 dB, softer, wider
 * detune). Bright opens the filter; a stronger breath opens it further. */
typedef struct {
    float ph[2], inc[2], sph;                   /* the saws, the sub (an octave below) */
    float note, target;                         /* MIDI: the note of this breath, the next one's */
    float t, rate, peak, amp;                   /* t 0..1 through the breath, per 32 samples */
    float age, att;                             /* seconds into the breath; the filter's attack */
    float fe1, fe;                              /* the filter envelope: two one-poles, for a bloom */
    float drift, drift_t, drift_left;           /* semitones, its target, seconds to the next one */
    float ic[4];                                /* the two filter stages' states */
    float c1[4], c2[4];                         /* their coefficients: a1, a2, a3, k */
    float vib, pan;
    float hf;                                   /* a handoff's fade: 1 normal */
    uint8_t midi_note, hand;                    /* hand: 1 fading out of the old key, 2 into the new */
    float pk;                                   /* the hymn: the breath's strength, eased from one to the next */
    float on, ix, sub, fade;                    /* Velvet: seconds on this note; the FM index's envelope; the
                                                 * share of the sine an octave down; a tail's fade, per second */
    uint8_t voices;                             /* this breath's colour: 0 Brass, 1 Pad, 2 Strings, 3 Choir,
                                                 * 4 Velvet, 5 Hollow, 6 Iron */
} pad_t;
#define VELVET 4
#define HOLLOW 5
#define IRON 6
static float hsweep;                            /* Hollow: its filters' slow sweep, 0..1 */
static uint32_t noise = 22222u;
static inline float white(void)
{
    noise = noise * 1664525u + 1013904223u;
    return (float)(int32_t)noise * (1.0f / 2147483648.0f);
}
static float vel_air, vel_hp[4], vel_nz[4], vel_c[4];     /* Velvet's bus: below */
static pad_t pad[EN_NPAD], tail[EN_NPAD];       /* tail: Velvet's notes on their way out, under the new ones */
static float pad_gate, pad_gain, pad_vol, bright, swell;
static const float PAD_PAN[EN_NPAD] = {-0.55f, -0.18f, 0.18f, 0.55f};
static const float BREATH[EN_NPAD] = {1.0f, 1.21f, 1.43f, 1.67f};    /* unequal cycles, as 2/1's 12..20 s loops */
static const float START_T[EN_NPAD] = {0.0f, 0.9f, 0.82f, 0.95f};    /* the first breaths overlap */
#define PAD_DT (32.0f / EN_SR)                  /* seconds between a voice's control updates */
/* End Titles' arc: its layers' levels, 0..1 (below, at render_space) */
enum { SP_OPEN, SP_PAD, SP_BASS, SP_GLASS, SP_ROOT, SP_FIFTH, SP_UP, SP_LOW, SP_SHIM, SP_BELLS, SP_WIND, SP_N };
static float sp[SP_N] = {0.0f, 1.0f, 1.0f}, sp_p;
static int sp_lead;                             /* the lone melody may come in */
static float pad_sub;                           /* Grain: the lowest pad voice's octave-down sine */
#define PAD_SUB 0.3f
#define PAD_LEVEL 0.95f                         /* the voices' level into the mix */
static float arcm;                              /* the slow arc, -1 sparse .. +1 full, times Motion */

static float breath(float t)                    /* rise, hang, fall, a short rest */
{
    if (t < 0.4f)
        return 0.5f - 0.5f * fm_cosf(FM_PI * t * 2.5f);
    if (t < 0.55f)
        return 1.0f;
    if (t < 0.9f)
        return 0.5f + 0.5f * fm_cosf(FM_PI * (t - 0.55f) * (1.0f / 0.35f));
    return 0.0f;
}

static void svf_coefs(float *c, float f, float k)
{
    float g = fm_tanf(FM_PI * fm_clampf(f, 40.0f, 16000.0f) * (1.0f / EN_SR));
    c[0] = 1.0f / (1.0f + g * (g + k));
    c[1] = g * c[0];
    c[2] = g * c[1];
    c[3] = k;
}

static void midi(uint32_t st, uint32_t d1, uint32_t d2);
static float hopen;                             /* the hymn's brass (below) */
static int hymn_on(void);
static int tears_on(void);
static int grinds(int n);
/* Iron: seconds to the top of its swell; the upper voices a little behind, as a section's players are */
static float iron_att(int i) { return (1.5f + 0.02f * swell) * (0.85f + 0.1f * (float)i); }

static void pad_breathe(pad_t *v, int i)        /* a new breath: its length, its strength, its note */
{
    float secs = (4.0f + 0.12f * swell) * BREATH[i] * (0.85f + 0.3f * frand());
    v->rate = 32.0f / (secs * EN_SR);
    v->peak = 0.6f + 0.4f * frand();
    if (v->amp < 0.002f || v->hand)
        v->pk = v->peak;
    if ((par[P_PADTONE] == VELVET || par[P_PADTONE] == IRON)
        && (v->voices != par[P_PADTONE] || v->midi_note != (uint8_t)v->target)) {
        v->on = 0.0f;                           /* a new note: from dark and soft, in a new place */
        v->ix = 0.1f;
        v->pan = PAD_PAN[i] + 0.5f * (frand() - 0.5f);
    }
    if (en_playing && v->midi_note)
        midi(0x80, v->midi_note, 0);
    v->note = v->target;
    v->voices = (uint8_t)par[P_PADTONE];
    v->age = 0.0f;
    v->att = (0.8f + 0.05f * swell) * (0.85f + 0.3f * frand());
    v->midi_note = (uint8_t)v->target;
    if (en_playing)
        midi(0x90, v->midi_note, (uint32_t)(50.0f + 40.0f * v->peak));
}

/* a new key (piece, root, scale): the voices still singing the old one fade out in about a second and
 * breathe again on the new chord; a voice at rest just takes its new note. Chord drift doesn't do
 * this: there the old notes are meant to hang over */
#define HAND_STEP (32.0f / (1.0f * EN_SR))
static void pad_handoff(void)
{
    int i;
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        if (v->amp > 0.002f && ((float)v->midi_note != v->target || v->voices != par[P_PADTONE]))
            v->hand = 1;
        else if (!v->hand)
            v->note = v->target;
    }
}

static void pad_copy(pad_t *to, const pad_t *from)    /* byte by byte: the web build has no memcpy */
{
    unsigned char *d = (unsigned char *)to;
    const unsigned char *s = (const unsigned char *)from;
    unsigned k;
    for (k = 0; k < sizeof *to; k++)
        d[k] = s[k];
}

/* a chord change, to be heard: every voice still sounding fades in about a second, then all breathe in
 * together on the new chord, those at rest with them. No voice ever slides: the pitch changes only in
 * silence */
static int leans(int n)                         /* a semitone from a coming pad tone, in any octave */
{
    int i;
    for (i = 0; i < EN_NPAD; i++) {
        int d = (n - (int)(pad[i].target + 0.5f) + 120) % 12;
        if (d == 1 || d == 11)
            return 1;
    }
    return 0;
}

static void pad_leave(void)
{
    int i;
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        if (par[P_PADTONE] == IRON && en_playing && !v->hand && (v->voices == IRON || v->amp <= 0.002f)) {
            if (v->amp > 0.002f) {                          /* a new blast on every chord: the old one */
                if (tail[i].amp >= 0.003f) {                /* releases under it, some five seconds */
                    v->hand = 1;
                    continue;
                }
                pad_copy(&tail[i], v);
                tail[i].hand = 3;
                tail[i].rate = 0.0f;
                tail[i].fade = leans(v->midi_note) ? 1.0f : 1.0f / 3.2f;
            }
            v->amp = 0.0f;
            v->hf = 1.0f;
            v->t = 0.24f;
            if (v->midi_note)
                midi(0x80, v->midi_note, 0);
            v->midi_note = 0;                               /* so that it swells anew, even on the same tone */
            pad_breathe(v, i);
            continue;
        }
        if (par[P_PADTONE] == VELVET && v->voices == VELVET && !v->hand && en_playing && v->amp > 0.002f) {
            if ((float)v->midi_note == v->target) {         /* a shared tone stays; if it was sinking, */
                if (v->t > 0.55f)                           /* it turns and swells again from there */
                    v->t = v->t < 0.9f ? 0.4f * (1.0f - (v->t - 0.55f) * (1.0f / 0.35f)) : 0.0f;
                continue;
            }
            if (tail[i].amp < 0.003f) {                     /* the old note leaves slowly, under the new; */
                pad_copy(&tail[i], v);                               /* quickly if it would grind on the new chord */
                tail[i].hand = 3;
                tail[i].rate = 0.0f;
                tail[i].fade = grinds(v->midi_note) ? 1.0f / 1.5f : 1.0f / 4.5f;
                v->amp = 0.0f;
                v->hf = 1.0f;
                v->t = 0.24f;
                v->sub = 0.0f;
                pad_breathe(v, i);
                continue;
            }
        }
        if (v->hand)
            continue;
        if (v->amp > 0.002f) {
            v->hand = 1;
        } else if (en_playing) {
            v->hf = 0.0f;
            v->hand = 2;
            v->t = 0.15f;
            pad_breathe(v, i);
        } else {
            v->note = v->target;
        }
    }
}

#define STRING_GAIN 0.23f
#define CHOIR_K1 0.20f
#define CHOIR_K2 0.17f
#define CHOIR_GAIN 1.9f
#define HOLLOW_GAIN 0.155f
/* Velvet: two FM pairs a voice, 8 cents apart and a little apart in stereo, in the manner of two layered
 * patches on a CS-80. No filter: the index is the brightness, opening over a couple of seconds from a
 * dark velvet to a warm brass and closing far more slowly than the note leaves */
static void velvet_coefs(pad_t *v, float f, float n)
{
    float tgt, tau, idx, lowest = 1000.0f;
    int k;
    v->on += PAD_DT;
    if (v->hand == 1 || v->hand == 3) {
        tgt = 0.1f;
        tau = 5.0f;
    } else {
        tgt = 1.0f;
        tau = 0.85f;
    }
    v->ix += (tgt - v->ix) * (PAD_DT / tau);
    if (v->hand != 3) {                         /* the sine an octave down: under the lowest voice only */
        for (k = 0; k < EN_NPAD; k++)
            lowest = fm_minf(lowest, pad[k].note);
        v->sub += ((v->note <= lowest ? 1.0f : 0.0f) - v->sub) * (PAD_DT / 0.5f);
    }
    idx = 0.25f + v->ix * (0.85f + 0.15f * breath(v->t))
          * (0.55f + 0.7f * bright * 0.01f + 0.4f * fm_maxf(hopen, 0.0f) + 0.12f * arcm);
    idx *= fm_clampf(1.0f - (n - 69.0f) * 0.03f, 0.55f, 1.0f);     /* gentler up high */
    v->c1[0] = idx * (1.0f / FM_TWO_PI);                           /* the 1 : 1 pair */
    v->c1[1] = idx * (0.35f + 0.2f * v->ix) * (1.0f / FM_TWO_PI);  /* the 1 : 2 pair */
    v->inc[0] = f * 0.9977f * (1.0f / EN_SR);
    v->inc[1] = f * 1.0023f * (1.0f / EN_SR);
}

/* Iron: a cold brass section by FM. A 1 : 1 pair whose modulator feeds back on itself, towards a saw, and
 * a hollow 1 : 2 pair whose modulator slowly shifts its phase, as a pulse wave changing its width. The
 * index is the swell: from a dark hollow rumble to a saturated blast, and slowly shut again */
static void iron_coefs(pad_t *v, float f, float n, int i)
{
    float att = iron_att(i), u, tgt, tau = 0.12f, open, idx;
    v->on += PAD_DT;
    if (v->hand == 1 || v->hand == 3) {
        tgt = 0.0f;
        tau = 3.5f;
    } else if (v->on < att) {
        u = v->on / att;
        tgt = u * u * (3.0f - 2.0f * u);
    } else {                                    /* off the top, down to a held tone */
        tgt = 0.5f + 0.5f * fm_expf(-(v->on - att) / 4.0f);
    }
    v->ix += (tgt - v->ix) * (PAD_DT / tau);
    open = fm_clampf(hopen, -0.5f, 1.0f);
    idx = 0.12f + v->ix * v->ix * (0.7f + 0.75f * bright * 0.01f + (open > 0.0f ? 1.25f : 0.6f) * open + 0.12f * arcm)
          * (0.9f + 0.1f * breath(v->t));
    idx *= fm_clampf(1.0f - (n - 62.0f) * 0.025f, 0.5f, 1.15f);
    v->c1[0] = idx * (1.0f / FM_TWO_PI);
    v->c1[1] = idx * 0.8f * (1.0f / FM_TWO_PI);
    v->c1[2] = 0.035f + v->ix * (0.05f + 0.025f * fm_maxf(open, 0.0f));          /* the feedback, in turns */
    u = v->on * 0.13f + 0.27f * (float)i;
    u -= (float)(int)u;
    v->c2[0] = 0.25f + 0.12f * sine(u);
    v->inc[0] = f * 0.9975f * (1.0f / EN_SR);                 /* about +-4 cents */
    v->inc[1] = f * 1.0025f * (1.0f / EN_SR);
}

static float pad_level_of(const pad_t *v, int hy)  /* where the voice's loudness is heading */
{
    float u;
    if (v->voices == IRON) {                    /* the level swells with the index, then holds */
        u = fm_clampf(v->on / (0.8f * (1.5f + 0.02f * swell)), 0.0f, 1.0f);
        return u * u * (3.0f - 2.0f * u) * (0.45f + 0.55f * v->ix) * (0.75f + 0.25f * v->pk);
    }
    if (v->voices == VELVET) {                  /* in over about two seconds, then it stays, gently breathing */
        u = fm_clampf(v->on / (1.0f + 0.016f * swell), 0.0f, 1.0f);
        return u * u * (3.0f - 2.0f * u) * (0.68f + 0.32f * breath(v->t)) * v->pk;
    }
    if (hy)                                     /* the hymn: a breath never quite runs out */
        return (0.4f + 0.6f * breath(v->t)) * v->pk;
    return breath(v->t) * v->peak;
}

static void pad_coefs(pad_t *v, int i)          /* every 32 samples: the breath, pitch, the filter */
{
    float f, n, vd, det, br, oct, cut;
    if (en_playing && par[P_PADTONE] == IRON && v->voices != IRON && !v->hand && v->amp < 0.002f) {
        v->t = 0.24f;                           /* Iron doesn't wait for the voice's own first breath */
        v->note = v->target;
        pad_breathe(v, i);
    }
    if (v->hand == 1) {                         /* out of the old key */
        v->hf -= HAND_STEP * (hymn_on() ? 0.69f : 1.0f);
        if (v->hf <= 0.0f) {
            v->hf = 0.0f;
            v->hand = 2;
            v->t = hymn_on() ? 0.24f : 0.15f;   /* a breath already rising, on the new chord */
            pad_breathe(v, i);
        }
    } else if (v->hand == 2) {                  /* into the new */
        v->hf += HAND_STEP * (hymn_on() ? 0.44f : 0.6f);
        if (v->hf >= 1.0f) {
            v->hf = 1.0f;
            v->hand = 0;
        }
    }
    if (v->hand == 3)                           /* a tail */
        v->hf = fm_maxf(v->hf - v->fade * PAD_DT, 0.0f);
    v->pk += (v->peak - v->pk) * (PAD_DT / 0.8f);
    v->t += v->rate;
    if (v->t >= 1.0f) {
        v->t -= 1.0f;
        pad_breathe(v, i);
    }
    v->age += PAD_DT;
    {   /* the filter envelope: up over the attack, down to a warm sustain, long to close */
        float tgt, tau;
        if (v->t >= 0.55f || v->hand == 1) {
            tgt = 0.0f;
            tau = 2.2f;
        } else if (v->age < v->att) {
            tgt = 1.15f;
            tau = v->att * 0.42f;
        } else {
            tgt = 0.7f;
            tau = 2.5f;
        }
        v->fe1 += (tgt - v->fe1) * (PAD_DT / tau);
        v->fe += (v->fe1 - v->fe) * (PAD_DT / 0.45f);
    }
    /* each voice wanders on its own, a few cents; Motion widens it */
    v->drift_left -= PAD_DT;
    if (v->drift_left <= 0.0f) {
        v->drift_left = 1.5f + 3.5f * frand();
        v->drift_t = (frand() * 2.0f - 1.0f) * (0.04f + 0.08f * motion);
    }
    v->drift += (v->drift_t - v->drift) * (PAD_DT / 1.2f);
    /* vibrato: none at first, then eased in, as pressure on a key */
    v->vib += (4.7f + 0.35f * (float)i) * PAD_DT;
    if (v->vib >= 1.0f)
        v->vib -= 1.0f;
    vd = fm_clampf((v->age - 1.8f) * 0.4f, 0.0f, 1.0f) * (0.06f + 0.08f * motion);
    n = v->note + v->drift + vd * sine(v->vib) + 0.05f * motion * mod[i].v;
    f = mtof(n);
    if (v->voices == VELVET) {
        velvet_coefs(v, f, n);
        return;
    }
    if (v->voices == IRON) {
        iron_coefs(v, f, n, i);
        return;
    }
    det = v->voices == 2 ? 0.0052f : v->voices == HOLLOW ? 0.0034f : v->voices ? 0.0046f : 0.0029f;     /* about +-9, +-8 or +-5 cents */
    if (tears_on())
        det = 0.0017f;                          /* +-3 cents: a slow, calm beating */
    v->inc[0] = f * (1.0f - det) * (1.0f / EN_SR);
    v->inc[1] = f * (1.0f + det) * (1.0f / EN_SR);
    /* the cutoff, in octaves over a base that half follows the keyboard */
    br = bright * 0.01f;
    oct = (n - 60.0f) * (0.5f / 12.0f) + 0.4f * arcm + 0.2f * motion * mod[(i + 2) % NMOD_PAD].v;
    if (v->voices)
        oct += 0.6f + 1.7f * br + 1.0f * v->fe;
    else
        oct += 0.0f + 1.5f * br + 2.6f * v->fe * (0.45f + 0.7f * v->peak);
    oct += hopen;                               /* the hymn's brass, opening on the lift */
    if (v->voices == 2)                         /* strings: open and airy, the filter hardly moves */
        oct += 0.5f + 0.7f * v->fe;
    cut = fm_clampf(160.0f * fm_exp2f(oct), 60.0f, 9000.0f);
    if (v->voices == 3) {                       /* choir: two vowel formants that stay put, "oo" to "ah" */
        float open = 0.55f * br + 0.35f * v->fe + 0.12f * sine(v->vib);
        svf_coefs(v->c1, 420.0f * fm_exp2f(0.8f * open), CHOIR_K1);
        svf_coefs(v->c2, 880.0f * fm_exp2f(0.45f * open), CHOIR_K2);
        return;
    }
    if (v->voices == HOLLOW) {                  /* hollow: one resonant filter, sweeping slowly, each voice
                                                 * a quarter turn behind the one before */
        float ph = hsweep + 0.25f * (float)i;
        if (ph >= 1.0f)
            ph -= 1.0f;
        cut = fm_clampf(cut * fm_exp2f(0.95f * sine(ph) - 0.35f), 120.0f, 5000.0f);
        svf_coefs(v->c1, cut, 0.5f);
        return;
    }
    svf_coefs(v->c1, cut, v->voices ? 1.4f : 0.85f);      /* k: the damping, 1 / Q */
    svf_coefs(v->c2, cut * 1.04f, 1.6f);
}

static inline float blep_saw(float t, float dt)
{
    float y = 2.0f * t - 1.0f;
    if (t < dt) {
        float x = t / dt;
        y -= x + x - x * x - 1.0f;
    } else if (t > 1.0f - dt) {
        float x = (t - 1.0f) / dt;
        y -= x * x + x + x + 1.0f;
    }
    return y;
}

/* ------------------------------------------------------------------ bass --- */
static struct {
    float ph, inc, note, target, amp;
    uint8_t midi_note, rest;                    /* rest: sitting this chord out */
} bass;
static float rum[3], rum_amt;                    /* the monument's rumble: filter states, level */
static float bass_vol, glide_k = 1.0f / (0.25f * EN_SR);      /* glide_k: 1 / the glide's time in samples */

/* ------------------------------------------------------------------ keys --- */
/* The loops play a soft electric piano: FM at the carrier's pitch, with a short tine above. */
#define NBELL 6
#define KEYS_CELESTA 3
typedef struct {
    float cph, mph, cinc, minc, amp, adec, idx, idec, att, gl, gr, tine;
    float dph, dinc, arate;                     /* soft keys: a second tone a few cents off; the attack */
    float hk, rs, es;                           /* the 7th partial's share; the sends to the room and the echo */
    float ma, mrate;                            /* the modulator's own attack: 0..1 and how fast */
    int32_t wait;
    uint8_t on, note, loop;
} bell_t;
static bell_t bell[NBELL];
static float bell_vol, chime_vol, btone;
static float cel_vol = 1.0f;
#define CEL_REF 0.52f                           /* the celesta at 50: as loud as under Tears' lead level */
static int8_t loop_note[EN_NLOOP][EN_LOOP_MAX];
static uint8_t loop_vel[EN_NLOOP][EN_LOOP_MAX], loop_pos[EN_NLOOP];
static const uint8_t LOOP_BASE[EN_NLOOP] = {64, 55, 67, 60};     /* each loop's register */
static const float LOOP_PAN[EN_NLOOP] = {-0.6f, 0.35f, 0.7f, -0.25f};

/* ------------------------------------------------------------------ lead --- */
/* One singing voice, as a CS-80 played with the ribbon: sparse phrases of a few long notes, mostly
 * falling by step with now and then a leap, sliding from note to note, the vibrato opening on each
 * held note, and long silences between. */
static struct {
    float ph0, ph1, inc, pitch, note, vib, age, amp, fe, timer, s0, s1, lp;
    float from, bend_at, bend_len, vd;          /* a bend: from where, when and how long; the vibrato's depth */
    float fall;                                 /* 0..1 through a falling ribbon slide */
    int rest;                                   /* phrases before another slide may come */
    float c[4];
    float f1[4], f2[4], a0, a1, b0, b1, bite;      /* the sax: two body resonances, the attack's edge */
    float rph, bloom, lfo, page;                /* ribbon: the second pair's phase, the swell of the FM index,
                                                 * its slow wave, and the time since the phrase began */
    uint8_t sung;                               /* ribbon: a phrase is under way */
    int idx, left;                              /* the place in the scale; notes left in the phrase */
    uint8_t gate, midi_note, porta;             /* porta: this glide joins two notes of a hymn phrase */
    uint8_t player;                             /* the note is the player's */
} lead;
#define NHELD 8
#define PLAYER_WAIT 10.0f                       /* seconds after the last key before the lead sings again */
static struct {
    uint8_t held[NHELD], free;                  /* the keys down, the newest last; free: no snapping */
    int n;
    float wait;
} player;

/* -------------------------------------------------------------- ambience --- */
/* Where the pulse was: rain (a high hiss and single drops ringing), the city (traffic far below, a
 * craft passing over, a horn a long way off, and now and then a machine at work nearby) and, now and then on a bar, a distant timpani stroke on the chord's root. */
#define NDROP 3
static struct {
    float ph, ph2, inc, inc_end, amp, att, namp, nlp;
    int32_t wait;                               /* samples until a second, softer stroke */
    float pend;
} boom;
static struct {
    float c[4], s0, s1, hit, gl, gr;
} drop[NDROP];
static struct {
    float gate, hl, hr, hl2, hr2;
    int32_t next;                               /* samples to the next drop */
    int which;
} sky;
static struct {
    float al, ar, al2, ar2, bl, br, bl2, br2, swl, swr, swl_t, swr_t, sw_left;    /* traffic */
    float flp;                                                  /* the craft, softened */
    float fc[4], f0, f1, ft, flen, fwait, fdir, fenv;           /* a craft passing */
    float hph, hph2, hinc, hage, hwait, hpan, henv;             /* the horn */
    float gph[4], ginc[4], gt, glen, gwait, genv;               /* glass: a high wash */
} city;
/* a train somewhere below: it comes up, the wheels beat the rail joints in pairs, and it goes */
static struct {
    float t, len, wait, dir, beat, env;                         /* t: seconds into a passing, < 0 none */
    float rum, rum2, thph, thinc, thamp, rph[3], ramp, kc[4], k0, k1, khit, cenv, lp;
    int32_t next;
    int step;
} train;
/* the machine: shaped after a recording the user gave as reference. A fluttering motor in lumps, a
 * throb above it, a haze of held tones, then five high beeps, a run of dry clicks and a last chatter */
#define NHAZE 5
#define NCLK 5
#define NTICK 4
/* between the clicks runs a quicker, brighter ticking, at its own uneven pace (gaps in ms) */
static const float TICK_F[NTICK] = {4150.0f, 4850.0f, 5300.0f, 5850.0f};
static const uint8_t TICK_GAP[24] = {48, 118, 50, 88, 50, 176, 46, 42, 55, 125, 47, 85,
                                     137, 48, 95, 55, 75, 140, 43, 61, 121, 44, 90, 197};
/* one click, measured from the recording: noise in a few narrow bands between 2 and 5 kHz (and a
 * little air above), a 6 ms swell, about 25 ms of body and a small second knock 40 ms in */
static const float CLK_F[NCLK] = {2410.0f, 2940.0f, 3650.0f, 4520.0f, 7800.0f};
static const float CLK_K[NCLK] = {0.085f, 0.10f, 0.11f, 0.12f, 0.35f};
static const float CLK_A[NCLK] = {0.82f, 1.30f, 0.72f, 0.52f, 0.022f};
static struct {
    float t, wait, env;                                         /* t: seconds into a visit, < 0 away */
    float ph[3], inc, fph, lump, lump_t, lump_left;             /* the motor */
    float pc[4], p0, p1, pph, throb;                            /* the throb */
    float hph[NHAZE], hinc[NHAZE], ha[NHAZE], hat[NHAZE], hleft;/* the haze */
    float bph[3], benv, bring;                                  /* beeps */
    float kc[NCLK][4], k0[NCLK], k1[NCLK], cenv, clobe, clt, clp;    /* clicks: the body's resonances */
    int32_t cage;                                              /* samples into a click */
    float tc[NTICK][4], t0[NTICK], t1[NTICK], tenv, tamp, tlp, cvol;/* the small ticks */
    int32_t tleft, tnext;
    int ti;
    float ac[4], a0, a1, aenv, afl;                            /* a breath of high air, fluttering */
    float oph[3], oenv, ogate;                                 /* short tone blips */
    int32_t aleft, oleft, ot;
    float xph[4], xenv, xamp;                                   /* the chatter at the end */
    int32_t bt, ct, cnext, blen;
    int nbeep, nclick;
    float bmul, xmul, len, level;                               /* this visit's own */
    int prog, ev;
    float sph, sinc, senv, sleft, snext, sgate;                 /* the servo */
    float bc[4], q0, q1, brleft, brt, breath;                   /* breathing */
} mach;
/* what a visit does and when: 1 beeps, 2 clicks, 3 chatter, 4 servo (n: tenths of a second),
 * 5 breathing (n: seconds), 6 high air (n: tenths), 7 clicks, softer, 8 tone blips (n: tenths).
 * The first visit follows the recording the user gave */
#define NPROG 5
#define NEV 18
typedef struct {
    uint16_t at;                                /* tenths of a second */
    uint8_t what, n;
} mev_t;
static const struct {
    uint8_t len;                                /* seconds */
    mev_t ev[NEV];
} MPROG[NPROG] = {
    {44, {{5, 8, 4}, {10, 6, 15}, {29, 8, 3}, {30, 1, 5}, {60, 2, 10}, {129, 3, 0},      /* as recorded */
          {136, 2, 9}, {161, 7, 10}, {203, 3, 0}, {226, 2, 7}, {235, 1, 4}, {256, 2, 13},
          {315, 3, 0}, {339, 6, 20}, {368, 8, 15}, {384, 1, 4}, {401, 2, 7}}},
    {15, {{10, 4, 22}, {38, 2, 4}, {52, 1, 2}, {72, 4, 16}, {95, 2, 3}, {115, 1, 1}}},   /* scanning a picture */
    {15, {{8, 5, 11}, {62, 1, 2}, {104, 3, 0}, {126, 1, 1}}},                            /* breathing */
    {14, {{12, 2, 18}, {52, 3, 0}, {68, 2, 12}, {104, 1, 5}}},                           /* printing out */
    {17, {{15, 1, 3}, {40, 4, 30}, {78, 5, 6}, {96, 2, 9}, {128, 1, 6}, {148, 3, 0}}},   /* a long session */
};

static float pulse_vol, city_amt, rain_amt, machine_amt;
static int mach_rare, en_scene_i = -1;          /* Implants: the machine comes very seldom */

void en_scene(int i)
{
    const char *s;
    if (i == en_scene_i)
        return;
    en_scene_i = i;
    s = (unsigned)i < EN_NPIECES ? PIECES[i].name : "";
    mach_rare = s[0] == 'I' && s[1] == 'm' && s[2] == 'p';   /* Implants */
    if (mach.t < 0.0f)                          /* the next visit: Implants, two to five minutes in; else as it was */
        mach.wait = mach_rare ? 120.0f + 180.0f * frand() : fm_minf(mach.wait, 15.0f + 60.0f * frand());
}
static float step_len, pulse_left;               /* a sixteenth, in samples; to the next MIDI clock pulse */
static int boom_gap;                             /* bars before another stroke may come */

/* ------------------------------------------------------------------ space --- */
static float echo_send, rev_send, echo_len, echo_len_t, echo_fb = 0.55f;
static float rev_in_gain = 1.0f;                /* falls to 0 while frozen */

/* -------------------------------------------------------------- harmony --- */
/* the hymn (Style: Hymn): slow open chords in a fixed form, not generated and not on a grid: intro, theme,
 * climax, outro, and round again. All tones in semitones over the key's root, so Root transposes it (written
 * here as it sounds in D). root, qual, bass: the chord's name, bass: what the bass plays (slash chords).
 * at: the pad's four places from the D above middle C, set by hand: open, no two voices a semitone apart.
 * sing: what the lead, the keys' bells and the drops may sound over it: nothing that grinds on the pad.
 * open: how far the brass opens, octaves; len: how long it stays, percent */
#define T(a) (1u << (a))
#define D_ T(0)
#define E_ T(2)
#define C_ T(10)
#define F_ T(3)
#define Bb_ T(8)
#define FS_ T(4)
#define G_ T(5)
#define A_ T(7)
#define B_ T(9)
#define CS_ T(11)
static const struct {
    uint8_t root;
    char qual[8];
    uint8_t bass;
    uint16_t tones;                             /* the chord as written */
    int8_t at[4];
    uint16_t sing;
    int8_t open100;
    uint8_t len;
} HYMN[] = {
    /* intro */
    {0, "sus2", 0, D_ | E_ | A_, {-5, 0, 2, 7}, D_ | E_ | A_ | B_, -35, 100},
    {0, "maj9", 0, D_ | FS_ | A_ | CS_ | E_, {-5, 2, 4, 11}, E_ | FS_ | A_ | B_ | CS_, -20, 100},
    {9, "m7", 0, B_ | D_ | FS_ | A_, {-3, 0, 4, 7}, D_ | E_ | FS_ | A_ | B_, -25, 100},
    /* theme */
    {5, "maj7#11", 0, G_ | B_ | D_ | FS_ | CS_, {-7, -3, 4, 11}, E_ | FS_ | A_ | B_ | CS_, 0, 100},
    {0, "maj7", 4, D_ | FS_ | A_ | CS_, {-5, 0, 7, 11}, E_ | FS_ | A_ | B_ | CS_, 5, 100},
    {5, "maj9", 5, G_ | B_ | D_ | FS_ | A_, {-3, 0, 4, 7}, D_ | E_ | FS_ | A_ | B_, 20, 100},
    {7, "sus4", 7, A_ | D_ | E_, {-5, 2, 7, 12}, D_ | E_ | A_ | B_, 10, 70},
    {7, "add9", 7, A_ | CS_ | E_ | B_, {-5, 2, 9, 11}, E_ | A_ | B_ | CS_, 20, 100},
    /* climax: the brass opens */
    {9, "m9", 9, B_ | D_ | FS_ | A_ | CS_, {0, 4, 7, 11}, E_ | FS_ | A_ | B_ | CS_, 60, 100},
    {2, "m9", 2, E_ | G_ | B_ | D_ | FS_, {-7, 0, 4, 9}, D_ | E_ | FS_ | A_ | B_, 70, 100},
    {4, "m7", 4, FS_ | A_ | CS_ | E_, {-1, 2, 7, 11}, E_ | FS_ | A_ | B_ | CS_, 80, 100},
    {5, "maj7#11", 5, G_ | B_ | D_ | FS_ | CS_, {0, 4, 9, 11}, E_ | FS_ | A_ | B_ | CS_, 90, 110},
    {7, "sus4", 7, A_ | D_ | E_, {-5, 2, 7, 12}, D_ | E_ | A_ | B_, 50, 90},
    /* outro */
    {9, "m7", 0, B_ | D_ | FS_ | A_, {-3, 0, 4, 7}, D_ | E_ | FS_ | A_ | B_, -10, 100},
    {0, "sus2", 0, D_ | E_ | A_, {-5, 0, 2, 7}, D_ | E_ | A_ | B_, -30, 100},
    {0, "5", 0, D_ | A_, {-5, 0, 7, 12}, D_ | A_, -45, 140},     /* root and fifth only */
    /* the monument (Style: Monument), from H_TEARS: slow minor chords over a pedal that never moves, a voice
     * or two moving at a time. All of it from D F A Bb C G, so nothing leans against anything */
    {0, "m", 0, D_ | F_ | A_, {-12, -5, 0, 3}, D_ | F_ | G_ | A_ | C_, -45, 100},
    {8, "", 0, Bb_ | D_ | F_, {-12, -4, 0, 3}, Bb_ | C_ | D_ | F_ | G_, -20, 100},
    {5, "m", 0, G_ | Bb_ | D_, {-12, -4, 0, 5}, G_ | Bb_ | C_ | D_ | F_, 0, 110},
    {0, "m", 0, D_ | F_ | A_, {-5, 0, 3, 7}, D_ | F_ | G_ | A_ | C_, 15, 90},
    {0, "m7", 0, D_ | F_ | A_ | C_, {-5, 3, 7, 10}, D_ | F_ | G_ | A_ | C_, 70, 115},     /* the lift */
    {8, "", 0, Bb_ | D_ | F_, {-4, 3, 8, 12}, Bb_ | C_ | D_ | F_ | G_, 50, 105},
    {5, "m", 0, G_ | Bb_ | D_, {-7, -4, 0, 5}, G_ | Bb_ | C_ | D_ | F_, -10, 100},
    /* grain (Style: Grain), from H_GRAIN: written chords to play a looper or a sampler along with, in D minor
     * and A minor at once. Only D E F G A B C (D Dorian, A minor, C major: no black keys), the bass going D, A, D, A
     * ..., one chord after the other, and nothing for the lead or the keys a semitone from a tone of the chord. len: how many
     * bars the chord stays (not percent), on the bar and on a MIDI clock's too */
    {0, "m7", 0, D_ | F_ | A_ | C_, {-5, 0, 3, 10}, D_ | F_ | G_ | A_ | C_, 0, 3},
    {7, "m7", 7, A_ | C_ | E_ | G_, {-5, 2, 5, 10}, D_ | E_ | G_ | A_ | C_, 0, 3},
    {3, "maj7", 0, F_ | A_ | C_ | E_, {-9, -2, 2, 7}, D_ | E_ | F_ | G_ | A_ | C_, 0, 3},
    {7, "m9", 7, A_ | C_ | E_ | G_ | B_, {-5, 2, 5, 9}, D_ | E_ | G_ | A_ | B_ | C_, 0, 3},
    {0, "sus2", 0, D_ | E_ | A_, {-5, 0, 2, 7}, D_ | E_ | G_ | A_ | B_ | C_, 0, 3},
    {2, "m7", 7, E_ | G_ | B_ | D_, {-3, 2, 5, 12}, D_ | E_ | G_ | A_ | B_, 0, 3},
    {5, "sus2", 0, G_ | A_ | D_, {-7, 0, 7, 12}, D_ | E_ | G_ | A_ | B_ | C_, 0, 3},
    {10, "maj7", 7, C_ | E_ | G_ | B_, {-7, -2, 2, 9}, D_ | E_ | G_ | A_ | B_ | C_, 0, 3},
    /* end titles (Style: Titles), from H_SPACE: two chords only, Dm(add9) and Bbmaj7, sixteen bars each, the tones
     * spread wide: the root low, the third and fifth an octave and more above it, on top Dm's ninth (E over F: cold
     * and clear) and Bbmaj7's third. The two share D, F and A: F4 and A4 stay where they are, and only the root
     * (D3 to Bb2) and the top (E5 to D5) move. F is held through by a glass voice as well. Seven chords make the arc
     * (about seven minutes at 64): the music grows in the drone, the filter and the reverb, not in the chords.
     * sing: the lone melody's notes, F E A over both (E over Bbmaj7: its #11) */
    {0, "m(add9)", 0, D_ | F_ | A_ | E_, {-12, 3, 7, 14}, E_ | F_ | A_, 0, 16},
    {8, "maj7", 8, Bb_ | D_ | F_ | A_, {-16, 3, 7, 12}, E_ | F_ | A_, 0, 16},
    {0, "m(add9)", 0, D_ | F_ | A_ | E_, {-12, 3, 7, 14}, E_ | F_ | A_, 0, 16},
    {8, "maj7", 8, Bb_ | D_ | F_ | A_, {-16, 3, 7, 12}, E_ | F_ | A_, 0, 16},
    {0, "m(add9)", 0, D_ | F_ | A_ | E_, {-12, 3, 7, 14}, E_ | F_ | A_, 0, 16},
    {8, "maj7", 8, Bb_ | D_ | F_ | A_, {-16, 3, 7, 12}, E_ | F_ | A_, 0, 16},
    {0, "m(add9)", 0, D_ | F_ | A_ | E_, {-12, 3, 7, 14}, E_ | F_ | A_, 0, 16},
};
#undef T
#undef D_
#undef E_
#undef C_
#undef F_
#undef Bb_
#undef FS_
#undef G_
#undef A_
#undef B_
#undef CS_
#define H_N ((int)(sizeof HYMN / sizeof HYMN[0]))
#define H_CLIMAX 8
#define H_OUTRO 13
#define H_TEARS 16                              /* the first form's chords; the monument's follow */
#define H_GRAIN 23                              /* and the grain's after those */
#define H_SPACE 31                              /* and End Titles' after the grain's */
static int hstate;
static char fixed_name[2][16];                  /* the chord's written name, for the screen */
static volatile uint8_t fixed_i;
const char *en_chord_label(void) { return fixed_name[fixed_i]; }
static int tears_on(void)                       /* the hymn proper: Tears' form and its manners */
{
    return par[P_STYLE] == 1 && nsteps == 7 && (par[P_MODE] == MODE_LYDIAN || par[P_MODE] == MODE_IONIAN);
}
static int monument_on(void)
{
    return par[P_STYLE] == 2 && nsteps == 7 && (par[P_MODE] == MODE_DORIAN || par[P_MODE] == MODE_AEOLIAN);
}
static int grain_on(void)                       /* Grain: D Dorian, whatever the root; its chords are written for D */
{
    return par[P_STYLE] == 3 && nsteps == 7 && par[P_MODE] == MODE_DORIAN;
}
static int space_on(void)                       /* End Titles (Style: Titles): D minor, whatever the root; its chords are written for D */
{
    return par[P_STYLE] == 4 && nsteps == 7 && (par[P_MODE] == MODE_DORIAN || par[P_MODE] == MODE_AEOLIAN);
}
static int bed_on(void) { return grain_on() || space_on(); }   /* a bed to play over: chords by the bar, the bass kept low and even */
static int hymn_on(void) { return tears_on() || monument_on() || bed_on(); }   /* a written form is being followed */
static int still_on(void) { return monument_on() || bed_on(); }   /* slow chords where the notes are kept to the chord */
static float lead_base(void)                     /* the generated lead's level: the Bells level, but in Grain (bells kept quiet there) never under Bells 50 */
{
    return bed_on() ? fm_maxf(bell_vol, 0.25f) : bell_vol;
}
static int form_first(void) { return space_on() ? H_SPACE : grain_on() ? H_GRAIN : monument_on() ? H_TEARS : 0; }
static int form_end(void) { return space_on() ? H_N : grain_on() ? H_SPACE : monument_on() ? H_GRAIN : H_TEARS; }
static float hymn_open(void) { return (float)HYMN[hstate].open100 * 0.01f; }

/* chord i of the form, named in key root, into b (16 chars) */
const char *en_form_name(int i, int root, char *b)
{
    int k = 0;
    if (i >= 0 && i < H_N) {
        const char *s = EN_NOTE_NAME[(root + HYMN[i].root) % 12];
        while (*s)
            b[k++] = *s++;
        for (s = HYMN[i].qual; *s;)
            b[k++] = *s++;
        if (HYMN[i].bass != HYMN[i].root) {
            b[k++] = '/';
            for (s = EN_NOTE_NAME[(root + HYMN[i].bass) % 12]; *s;)
                b[k++] = *s++;
        }
    }
    b[k] = 0;
    return b;
}

static void chord_label(int on)
{
    en_form_name(on ? hstate : -1, par[P_ROOT], fixed_name[fixed_i ^ 1]);
    fixed_i ^= 1;
    en_form = (uint16_t)(on ? (hstate + 1) * 16 + par[P_ROOT] : 0);
}

static void scale_set(void)
{
    nsteps = en_scale(pool, steps);
}

/* a note a semitone or a minor ninth above a pad voice, or a semitone right under one, sours the chord */
static int grinds(int n)                        /* a semitone or a minor ninth against a pad voice */
{
    int i;
    for (i = 0; i < EN_NPAD; i++) {
        int d = n - (int)(pad[i].target + 0.5f);
        if (d == -1 || (d > 0 && d % 12 == 1))
            return 1;
    }
    return 0;
}

static int rubs(int n)
{
    if (tears_on())                              /* the hymn's notes are chosen by hand */
        return 0;
    return grinds(n);
}

static int sweet(int n)                         /* n, or the nearest tone of the chord that sits well */
{
    int d, k, s;
    if (!rubs(n))
        return n;
    for (d = 1; d <= 7; d++)
        for (s = -1; s <= 1; s += 2) {
            int m = n + s * d;
            for (k = 0; k < chord_nt; k++)
                if (chord_pcs[k] == m % 12 && !rubs(m))
                    return m;
        }
    return n;
}

static int fit(int n)                           /* in the monument: the nearest note that may sound over the chord */
{
    int d, s, loose = 0;
    if (!still_on())
        return n;
    for (d = 0; d <= 6; d++)
        for (s = -1; s <= 1; s += 2) {
            int m = n + s * d;
            if (HYMN[hstate].sing >> ((m - par[P_ROOT] + 120) % 12) & 1) {
                if (!grinds(m))
                    return m;
                if (!loose)
                    loose = m;
            }
        }
    return loose ? loose : n;
}

static int bell_note(int l, int off)            /* a loop slot's note, from the chord's degree */
{
    int d = deg + off, oct = d / nsteps, s = steps[d % nsteps], base, root = par[P_ROOT], n;
    if (tears_on()) {                           /* long glassy tones, only ever the chord's own */
        int up = l == 0 ? 12 : 0;                /* one of the loops an octave higher: a faint shimmer */
        n = nearest(LOOP_BASE[l] + 10 + up, chord_pcs[(unsigned)off % (unsigned)chord_nt], LOOP_BASE[l] + 4 + up, LOOP_BASE[l] + 16 + up);
        if (grinds(n))                          /* just under a pad voice (C# below D): an octave up */
            n += 12;
        return n + 12 * par[P_BOCT];
    }
    if (par[P_KEYS] == 2) {                     /* glass: a pad voice's own tone, an octave or two up */
        n = (int)(pad[(unsigned)off % EN_NPAD].target + 0.5f);
        while (n < 67)
            n += 12;
        while (n > 84)
            n -= 12;
        return sweet(n);
    }
    base = LOOP_BASE[l] - ((LOOP_BASE[l] - root) % 12 + 12) % 12;   /* the root at or below the register */
    n = base + s + 12 * oct + 12 * par[P_BOCT];
    if (par[P_KEYS]) {                          /* soft keys: an octave down, nothing above C above middle C */
        n -= 12;
        while (n > 72 + 12 * par[P_BOCT])
            n -= 12;
    }
    while (n > 91)                              /* nothing above G6: higher the tine turns shrill */
        n -= 12;
    while (n < 43)
        n += 12;
    return fit(sweet(n));
}

static int colour = 1;                          /* the chord's colour: 0 7th, 1 add9, 2 sus2, 3 sus4, 4 #11 */

static void chord_colour(void)                  /* the tones recoloured, always from the scale */
{
    int rootpc, third, i9, i4, iv;
    if (nsteps != 7 || chord_nt != 4)
        return;
    rootpc = chord_pcs[0];
    third = (chord_pcs[1] - rootpc + 12) % 12;
    i9 = (par[P_ROOT] + steps[(deg + 1) % nsteps]) % 12;
    i4 = (par[P_ROOT] + steps[(deg + 3) % nsteps]) % 12;
    iv = (i4 - rootpc + 12) % 12;
    if (colour == 1)
        chord_pcs[3] = i9;
    else if (colour == 2)
        chord_pcs[1] = i9;
    else if (colour == 3 && iv == 5)
        chord_pcs[1] = i4;
    else if (colour == 4 && iv == 6 && third == 4)
        chord_pcs[2] = i4;
}

/* the coming chord, chosen a bar early so the keys can show it: degree and colour (generated chords; -1: not
 * chosen yet; a written form knows its own), its new tones once worked out, and whether this is its last bar */
static int next_deg = -1, next_colour;
static uint16_t next_new;
static uint8_t next_known, next_bar;

static void next_forget(void)                   /* the chord or the scale moved: choose again */
{
    next_deg = -1;
    next_known = next_bar = 0;
    en_next_ok = 0;
    en_next_mask = 0;
    en_next_on = 0;
}

static void pad_retarget(void)                  /* the chord's tones to the four voices */
{
    int from[4], to[4], i;
    next_forget();
    if (hymn_on() && (hstate < form_first() || hstate >= form_end()))
        hstate = form_first();
    if (hymn_on()) {                            /* the written chord: what may sound over it, root first */
        uint32_t m = HYMN[hstate].tones & HYMN[hstate].sing;
        chord_nt = 0;
        for (i = 0; i < 12; i++) {
            int r = (HYMN[hstate].root + i) % 12;
            if (m >> r & 1u)
                chord_pcs[chord_nt++] = (par[P_ROOT] + r) % 12;
        }
        for (i = chord_nt; i < 5; i++)
            chord_pcs[i] = chord_pcs[i % chord_nt];
        deg = 0;
    } else {
        chord_nt = en_chord_tones(pool, par[P_ROOT], deg, chord_pcs);
        chord_colour();
    }
    for (i = 0; i < EN_NPAD; i++)
        from[i] = (int)(pad[i].target + 0.5f);
    if (!hymn_on()) {
        en_voice_lead(from, chord_pcs, chord_nt, to, 48, 77);
    } else {
        int base = 62 - ((62 - par[P_ROOT]) % 12 + 12) % 12;
        for (i = 0; i < EN_NPAD; i++)
            to[i] = base + HYMN[hstate].at[i];
    }
    if (par[P_PADTONE] == VELVET) {             /* a voice already on a tone of the new chord keeps it */
        int out[EN_NPAD], used = 0, k;
        for (i = 0; i < EN_NPAD; i++) {
            out[i] = -1;
            for (k = 0; k < EN_NPAD; k++)
                if (!(used >> k & 1) && to[k] == from[i]) {
                    out[i] = to[k];
                    used |= 1 << k;
                    break;
                }
        }
        for (i = 0; i < EN_NPAD; i++)
            if (out[i] < 0)
                for (k = 0; k < EN_NPAD; k++)
                    if (!(used >> k & 1)) {
                        out[i] = to[k];
                        used |= 1 << k;
                        break;
                    }
        for (i = 0; i < EN_NPAD; i++)
            to[i] = out[i];
    }
    for (i = 0; i < EN_NPAD; i++) {             /* each voice takes its note at its next breath */
        pad[i].target = (float)to[i];
        en_chord[i] = (uint8_t)to[i];
    }
    en_chord_root = (uint8_t)(hymn_on() ? (par[P_ROOT] + HYMN[hstate].root) % 12 : chord_pcs[0]);
    en_chord_n = (uint8_t)(chord_nt > 4 ? 4 : chord_nt);
    chord_label(hymn_on());
}

static void bass_to(int pc)
{
    int n = 36 + pc % 12 + 12 * par[P_BASSOCT];     /* C2..B2, an octave down or up */
    if (bed_on()) {                             /* A at the bottom (A1 with BassOct -1, 55 Hz), D above it: never a D lower
                                                 * than a speaker or a pair of ears can follow, and only a fourth between them */
        int lo = 45 + 12 * par[P_BASSOCT];
        while (n < lo)
            n += 12;
        while (n >= lo + 12)
            n -= 12;
    }
    bass.target = (float)n;
    if (en_playing && bass.midi_note != n) {
        midi(0x82, bass.midi_note, 0);
        midi(0x92, (uint32_t)n, 80);
    }
    bass.midi_note = (uint8_t)n;
}

static int bass_home(void)                      /* where the bass belongs: the chord's root, or the pedal */
{
    if (!hymn_on())
        return chord_pcs[0];
    return (par[P_ROOT] + HYMN[hstate].bass) % 12;
}

static float drift_left, drift_total, evolve;   /* evolve: Evolve, 0..1 */
static float bar_clock;                         /* samples played since this bar began */
static uint8_t change_pending, fifth_done;

static void drift_reset(void)
{
    drift_total = drift_secs(par[P_DRIFT]) * (0.7f + 0.6f * frand()) * EN_SR;
    if (hymn_on())                              /* shorter and nearly even; each chord its own length */
        drift_total = drift_secs(par[P_DRIFT]) * (0.64f + 0.12f * frand()) * (float)HYMN[hstate].len * (0.01f * EN_SR);
    if (bed_on()) {                             /* whole bars, as measured (a MIDI clock's too): the chord moves on the bar
                                                 * after the half bar left over, so it stays exactly len bars */
        int h = hstate >= form_first() && hstate < form_end() ? hstate : form_first();
        drift_total = ((float)HYMN[h].len - 0.5f) * (bar_clock > 0.0f ? bar_clock : 16.0f * step_len);
    }
    drift_left = drift_total;
    fifth_done = 0;
}

/* where the chords go, by mode: short modal rounds in the manner of the slow Blade Runner writing, home
 * often, the mode's own colour next to it (Dorian i-IV, Aeolian i-VI-VII, Lydian I-II, Phrygian i-II).
 * Degrees of the scale; none of them diminished */
#define PROG_N 8
static const struct {
    uint8_t mode, deg[PROG_N];
} PROG[4] = {
    {1, {0, 3, 0, 6, 4, 3, 6, 0}},              /* Dorian */
    {5, {0, 5, 6, 0, 3, 5, 6, 0}},              /* Aeolian */
    {3, {0, 1, 0, 5, 2, 1, 4, 0}},              /* Lydian */
    {2, {0, 1, 0, 5, 6, 1, 3, 0}},              /* Phrygian */
};
static int prog_pos;

static int dim_degree(int d) { return nsteps == 7 && (steps[(d + 4) % 7] - steps[d] + 12) % 12 != 7; }

static int next_degree(void)
{
    float w[12], sum = 0.0f, r;
    int i, m;
    for (m = 0; m < 4; m++)
        if (nsteps == 7 && PROG[m].mode == par[P_MODE]) {
            for (i = 0; i < PROG_N; i++) {      /* the next in the round that is new, and sound in this scale */
                prog_pos = (prog_pos + 1) % PROG_N;
                if (PROG[m].deg[prog_pos] != deg && !dim_degree(PROG[m].deg[prog_pos]))
                    return PROG[m].deg[prog_pos];
            }
        }
    for (i = 0; i < nsteps; i++) {              /* any other scale: any other sound chord */
        w[i] = i == deg || dim_degree(i) ? 0.0f : i == 0 ? 3.0f : 1.5f;
        sum += w[i];
    }
    r = frand() * sum;
    for (i = 0; i < nsteps; i++) {
        r -= w[i];
        if (r <= 0.0f && w[i] > 0.0f)
            return i;
    }
    return 0;
}

static void lead_off(void);
static int hymn_sings(int rel) { return HYMN[hstate].sing >> rel & 1; }

static int in_chord(int n)
{
    int k;
    for (k = 0; k < chord_nt; k++)
        if (chord_pcs[k] == n % 12)
            return 1;
    return 0;
}

static void next_choose(void)                   /* the generated chord to come, if none is chosen */
{
    float r;
    if (next_deg >= 0)
        return;
    next_deg = next_degree();
    r = frand();
    next_colour = r < 0.35f ? 1 : r < 0.5f ? 2 : r < 0.62f ? 3 : r < 0.8f ? 4 : 0;
}

static int form_next(void)                      /* the place after this one in the written form */
{
    return hstate + 1 >= form_end() || hstate < form_first() ? form_first() : hstate + 1;
}

static uint16_t pcs_mask(const int *pcs, int n)
{
    uint32_t m = 0;
    int i;
    for (i = 0; i < n; i++)
        m |= 1u << pcs[i];
    return (uint16_t)m;
}

static uint16_t written_mask(int h)             /* a written chord's tones, in absolute pitch classes */
{
    uint32_t t = HYMN[h].tones, r = (uint32_t)par[P_ROOT];
    return (uint16_t)(((t << r) | (t >> (12u - r))) & 0xFFFu);
}

static uint16_t next_tones(void)                /* the tones of the coming chord that this one has not */
{
    uint16_t now, then;
    if (hymn_on()) {
        now = written_mask(hstate);
        then = written_mask(form_next());
        en_next_form = (uint16_t)((form_next() + 1) * 16 + par[P_ROOT]);
        en_next_n = 0;
    } else {
        int keep[5], k_n = chord_nt, k_deg = deg, k_colour = colour, i;
        for (i = 0; i < 5; i++)
            keep[i] = chord_pcs[i];
        now = pcs_mask(chord_pcs, chord_nt);
        next_choose();
        deg = next_deg;                         /* built as the change will build it, then put back */
        colour = next_colour;
        chord_nt = en_chord_tones(pool, par[P_ROOT], deg, chord_pcs);
        chord_colour();
        then = pcs_mask(chord_pcs, chord_nt);
        for (i = 0; i < 5; i++)
            en_next_pc[i] = (uint8_t)chord_pcs[i];
        en_next_n = (uint8_t)chord_nt;
        en_next_form = 0;
        for (i = 0; i < 5; i++)
            chord_pcs[i] = keep[i];
        chord_nt = k_n;
        deg = k_deg;
        colour = k_colour;
    }
    en_next_all = then;
    en_next_ok = 1;
    return (uint16_t)(then & ~now);
}

static void chord_change(void)
{
    if (hymn_on()) {
        int pc;
#ifdef DECKARD
        if (space_on() && hstate + 1 >= form_end())
            midi(0xF4, 0, 0);               /* End Titles has come to its end, and would begin again: the page may stop */
#endif
        hstate = form_next();
        pad_retarget();
        pad_leave();
        pc = bass_home();
        bass_to(pc);
        bass.rest = 0;
        {
            int i;
            for (i = 0; i < NBELL; i++)          /* the old chord's keys die away; a celesta note that */
                if (!(bell[i].mrate > 0.0f && hymn_sings((bell[i].note - par[P_ROOT] + 120) % 12)))   /* fits rings on */
                    bell[i].adec = fm_minf(bell[i].adec, fm_expf(-6.9f / (1.4f * EN_SR)));
        }
        if (lead.gate && !player.n && !hymn_sings((lead.midi_note - par[P_ROOT] + 120) % 12)) {
            lead_off();
            lead.timer = 1.8f + 1.5f * frand();
            lead.left = 0;
        }
        drift_reset();
        return;
    }
    next_choose();                              /* (already, if its last bar was shown) */
    deg = next_deg;
    colour = next_colour;
    pad_retarget();
    pad_leave();
    {
        int i;
        for (i = 0; i < NBELL; i++)              /* keys left ringing that now rub die away sooner */
            if (bell[i].on && (rubs(bell[i].note) || (par[P_KEYS] == 2 && !in_chord(bell[i].note))))
                bell[i].adec = fm_minf(bell[i].adec, fm_expf(-6.9f / (0.9f * EN_SR)));
        if (lead.gate && !player.n && rubs(lead.midi_note)) {
            lead_off();
            lead.timer = 1.2f + 1.5f * frand();
            lead.left = 0;
        }
    }
    /* the bass mostly walks with the chords; now and then it stays on the key's root: a pedal */
    bass_to(frand() < 0.2f ? par[P_ROOT] : chord_pcs[0]);
    /* (the booms are off: they had no knob and no scene used them) */
    /* Evolve: the bass sometimes sits a chord out, more often when the arc is sparse */
    bass.rest = frand() < evolve * 0.3f + 0.25f * fm_maxf(-arcm, 0.0f);
    drift_reset();
}

/* ------------------------------------------------------------- the loops --- */
static int rand_offset(void)                    /* scale steps above the chord's degree */
{
    if (frand() < 0.72f) {                      /* a chord tone, sometimes an octave up */
        int o = 2 * irand(chord_nt);
        return o + (frand() < 0.3f ? nsteps : 0);
    }
    return 1 + 2 * irand(3);                    /* a passing note: the 2nd, 4th or 6th */
}

static int loop_count(int l)
{
    int i, c = 0;
    for (i = 0; i < EN_LOOP_LEN[l]; i++)
        c += loop_note[l][i] >= 0;
    return c;
}

static int loop_target(void)                    /* 0..5 notes: Density, swelled and thinned by the arc */
{
    float d = (float)par[P_DENSITY] * 0.03f * (1.0f + 0.8f * arcm);
    return (int)(fm_clampf(d, 0.0f, 3.0f) + frand());
}
static uint8_t loop_rest[EN_NLOOP];             /* this pass: silent (Evolve) */

static void loop_add(int l)
{
    int len = EN_LOOP_LEN[l], i, s;
    for (i = 0; i < 8; i++) {
        s = irand(len);
        if (loop_note[l][s] < 0) {
            loop_note[l][s] = (int8_t)rand_offset();
            loop_vel[l][s] = (uint8_t)(35 + irand(45));
            return;
        }
    }
}

static int loop_pick(int l)                     /* a random sounding slot, -1 none */
{
    int len = EN_LOOP_LEN[l], i, s = irand(len);
    for (i = 0; i < len; i++, s = (s + 1) % len)
        if (loop_note[l][s] >= 0)
            return s;
    return -1;
}

static void loop_publish(int l)
{
    int i;
    for (i = 0; i < EN_LOOP_MAX; i++)
        en_loop_note[l][i] = i < EN_LOOP_LEN[l] ? loop_note[l][i] : -1;
}

static void loop_regrow(int l)
{
    int i, n = loop_target();
    for (i = 0; i < EN_LOOP_MAX; i++)
        loop_note[l][i] = -1;
    for (i = 0; i < n; i++)
        loop_add(l);
    loop_publish(l);
}

static void loop_pass(int l)                    /* the end of a pass: grow, prune, evolve */
{
    int c = loop_count(l), t = loop_target(), s;
    for (; c < t; c++)                          /* Density: to its count by the end of a pass */
        loop_add(l);
    for (; c > t && (s = loop_pick(l)) >= 0; c--)
        loop_note[l][s] = -1;
    loop_rest[l] = frand() < evolve * 0.15f + 0.15f * fm_maxf(-arcm, 0.0f);
    if (frand() < evolve * 0.7f && (s = loop_pick(l)) >= 0) {
        if (frand() < 0.5f) {
            loop_note[l][s] = (int8_t)rand_offset();             /* another note */
        } else {
            int d = irand(EN_LOOP_LEN[l]);                       /* the same note, elsewhere */
            if (loop_note[l][d] < 0) {
                loop_note[l][d] = loop_note[l][s];
                loop_vel[l][d] = loop_vel[l][s];
                loop_note[l][s] = -1;
            }
        }
    }
    loop_publish(l);
}

/* each loop its own touch: index and decay a little apart, so the four can be told apart */
static const float LOOP_IDX[EN_NLOOP] = {1.0f, 0.7f, 1.2f, 0.85f}, LOOP_DEC[EN_NLOOP] = {1.0f, 1.35f, 0.85f, 1.5f};

static void bell_voice(int l, int n, float vel, int32_t wait)
{
    int i, best = 0;
    float lo = 9.0f, t60, p;
    bell_t *v;
    for (i = 0; i < NBELL; i++) {               /* a free voice, or the quietest */
        float a = bell[i].on ? bell[i].amp : -1.0f;
        if (a < lo) {
            lo = a;
            best = i;
        }
    }
    v = &bell[best];
    if (v->on)
        midi(0x81, v->note, 0);
    v->on = 1;
    v->note = (uint8_t)n;
    v->loop = (uint8_t)l;
    v->cph = v->mph = 0.0f;
    v->cinc = mtof((float)n) * (1.0f / EN_SR);
    v->minc = v->cinc;
    v->amp = vel;
    t60 = 4.8f - (float)(n - 60) * 0.07f;       /* the low notes ring longer */
    t60 = fm_clampf(t60, 2.0f, 6.0f) * LOOP_DEC[l];
    v->adec = fm_expf(-6.9f / (t60 * EN_SR));
    /* Tone: 0 round, nearly pure; 100 a barking tine (index in radians, as turns) */
    v->idx = (0.25f + 7.0f * btone * btone) * LOOP_IDX[l] * (0.5f + 0.5f * vel) * (1.0f / FM_TWO_PI);
    v->idec = fm_expf(-6.9f / ((0.5f + 1.8f * btone) * EN_SR));
    v->att = 0.0f;
    v->tine = (0.3f + 0.4f * btone)              /* the hammer on the tine: bright and short, */
            * fm_clampf(1.0f - (float)(n - 72) * 0.04f, 0.25f, 1.0f);     /* gentler up high */
    v->arate = 0.02f + 0.02f * btone;           /* the strike: ~4 ms */
    v->hk = 0.6f;
    v->rs = 0.45f;
    v->es = 0.5f;
    v->ma = 1.0f;
    v->mrate = 0.0f;
    v->dph = 0.0f;
    v->dinc = 0.0f;
    if (par[P_KEYS]) {                          /* soft: little bark or hammer, a slower touch, longer, */
        v->idx *= 0.22f;                        /* and a second tone beside it, slowly beating */
        v->tine *= 0.1f;
        v->dinc = v->cinc * 1.0045f;
        v->amp *= 0.82f;
        v->adec = fm_expf(-6.9f / (t60 * 1.35f * EN_SR));
        v->arate = 1.0f / (0.03f * EN_SR);
        if (tears_on()) {
            v->arate = 1.0f / (0.16f * EN_SR);
            v->amp *= 0.5f;                     /* far behind the voice */
            v->idx *= 0.4f;
            v->tine = 0.0f;
            v->adec = fm_expf(-6.9f / (t60 * 1.2f * EN_SR));
        }
    }
    if (par[P_KEYS] == 2) {                     /* glass: no strike at all, it swells in and floats */
        v->idx = 0.08f * (1.0f / FM_TWO_PI);
        v->tine = 0.0f;
        v->dinc = v->cinc * 1.0012f;
        v->amp = vel * 0.6f;
        v->adec = fm_expf(-6.9f / (t60 * 1.3f * EN_SR));
        v->arate = 1.0f / (0.45f * EN_SR);
    }
    p = (LOOP_PAN[l] + 1.0f) * (FM_PI / 4.0f);
    v->gl = fm_cosf(p);
    v->gr = fm_sinf(p);
    v->wait = wait;
    en_loop_glow[l] = 1.0f;
    midi(0x91, (uint32_t)n, (uint32_t)(vel * 110.0f));
}

/* the celesta: a soft felt hammer on something of glass. Two FM operators, the modulator at 4 times the
 * carrier, so the overtones stay harmonic: it comes in over some 20 ms and is gone in a few tenths,
 * leaving a pure sine to ring
 * for seconds. Much of it goes to the echo and the room */
static void celesta_voice(int n, float vel, int32_t wait)
{
    int i, best = 0, l = irand(EN_NLOOP);
    float lo = 9.0f, t60, p;
    bell_t *v;
    for (i = 0; i < NBELL; i++) {
        float a = bell[i].on ? bell[i].amp : -1.0f;
        if (a < lo) {
            lo = a;
            best = i;
        }
    }
    v = &bell[best];
    if (v->on)
        midi(0x81, v->note, 0);
    v->on = 1;
    v->note = (uint8_t)n;
    v->loop = (uint8_t)l;
    v->cph = v->mph = v->dph = 0.0f;
    v->cinc = mtof((float)n) * (1.0f / EN_SR);
    v->minc = 4.0f * v->cinc;
    v->dinc = v->tine = v->hk = 0.0f;
    v->amp = 0.83f * vel * fm_clampf(1.0f - (float)(n - 80) * 0.022f, 0.6f, 1.1f);   /* the top ones softer */
    t60 = fm_clampf(5.6f - (float)(n - 74) * 0.12f, 3.0f, 6.0f);
    v->adec = fm_expf(-6.9f / (t60 * EN_SR));
    v->att = 0.0f;
    v->arate = 1.0f / (0.0038f * EN_SR);        /* in within about 10 ms */
    v->ma = 0.0f;
    v->mrate = 1.0f / (0.008f * EN_SR);         /* the overtones a little behind: about 20 ms */
    v->idx = (0.3f + 0.8f * btone) * (0.6f + 0.4f * vel) * fm_clampf(1.0f - (float)(n - 81) * 0.035f, 0.5f, 1.0f)
             * (1.0f / FM_TWO_PI);
    v->idec = fm_expf(-1.0f / (0.085f * EN_SR));        /* a few tenths of a second */
    v->rs = 0.9f;
    v->es = 5.0f;
    p = (1.6f * frand() - 0.8f + 1.0f) * (FM_PI / 4.0f);
    v->gl = fm_cosf(p);
    v->gr = fm_sinf(p);
    v->wait = wait;
    en_loop_glow[l] = 1.0f;
    midi(0x91, (uint32_t)n, (uint32_t)(vel * 110.0f));
}

static void bell_ring(int l, int slot)
{
    if (par[P_KEYS] == KEYS_CELESTA || bed_on())   /* the celesta keeps its own, irregular time; Grain and End Titles have no chimes */
        return;
    {
    int n = bell_note(l, loop_note[l][slot]);
    float vel = (float)loop_vel[l][slot] * 0.01f;
    int32_t wait = irand(2600);                 /* a human hand: up to 60 ms late */
    bell_voice(l, n, vel, wait);
    }
}

/* ------------------------------------------------------------- the lead --- */
static int lead_midi_of(int idx)                /* a place in the scale (0: the root near middle C) */
{
    int base = 60 - ((60 - par[P_ROOT]) % 12 + 12) % 12, n;
    n = base + steps[idx % nsteps] + 12 * (idx / nsteps) + 12 * par[P_BOCT];
    while (n > 103)
        n -= 12;
    while (n < 36)
        n += 12;
    return n;
}

static int lead_chord_idx(int from)             /* the place nearest from that holds a chord tone */
{
    int d, k, s, top = 2 * nsteps;
    for (d = 0; d <= top; d++)
        for (s = -1; s <= 1; s += 2) {
            int i = from + s * d, pc;
            if (i < 0 || i > top)
                continue;
            pc = (par[P_ROOT] + steps[i % nsteps]) % 12;
            for (k = 0; k < chord_nt; k++)
                if (chord_pcs[k] == pc)
                    return i;
        }
    return from;
}

static void lead_off(void)
{
    if (lead.gate)
        midi(0x83, lead.midi_note, 0);
    lead.gate = 0;
}

static void lead_sweeten(void)                   /* off a place that rubs: to the nearest chord tone that does not */
{
    int d, k, s, top = 2 * nsteps;
    if (par[P_KEYS] == 2 && !hymn_on())          /* with the glass keys the lead keeps to the chord too */
        lead.idx = lead_chord_idx(lead.idx);
    if (!rubs(lead_midi_of(lead.idx)))
        return;
    for (d = 1; d <= top; d++)
        for (s = -1; s <= 1; s += 2) {
            int i = lead.idx + s * d, n;
            if (i < 0 || i > top)
                continue;
            n = lead_midi_of(i);
            for (k = 0; k < chord_nt; k++)
                if (chord_pcs[k] == n % 12 && !rubs(n)) {
                    lead.idx = i;
                    return;
                }
        }
}

static void lead_note(void)
{
    int n;
    lead_sweeten();
    n = fit(lead_midi_of(lead.idx));
    if (lead.gate)
        midi(0x83, lead.midi_note, 0);
    lead.note = lead.from = lead.pitch = (float)n;
    lead.bend_at = 0.0f;
    lead.bend_len = 0.0f;                       /* straight onto the note */
    lead.porta = 0;
    lead.player = 0;
    lead.fall = 0.0f;
    lead.midi_note = (uint8_t)n;
    lead.gate = 1;
    lead.age = 0.0f;
    midi(0x93, (uint32_t)n, 80);
}

/* the ribbon, rarely: the last note of a phrase is held, then slides a long way down to a lower chord
 * tone, from bright to dark. Returns the time the note needs, 0 if there is no slide this time */
static float lead_fall(void)
{
    int low, to;
    if (lead.rest > 0 || frand() >= 0.12f)
        return 0.0f;
    low = lead.idx - nsteps / 2 - irand(nsteps / 2 + 2);        /* about a fifth to an octave */
    if (low < 0)
        low = 0;
    low = lead_chord_idx(low);
    to = fit(lead_midi_of(low));
    if ((float)to > lead.note - 4.0f)
        return 0.0f;
    lead.idx = low;
    lead.note = (float)to;
    lead.bend_at = 1.6f;
    lead.bend_len = 1.6f + 0.12f * (lead.from - lead.note);
    lead.rest = 7;
    return lead.bend_at + lead.bend_len + 2.5f;
}

/* the hymn's lead: few long notes high over the pedal, mostly by step, each joined to the last by a
 * short glide. It keeps to tones that sit well over the chord of the moment, and makes its own phrases */
static const uint8_t HLEAD[10] = {0, 2, 4, 7, 9, 11, 12, 14, 16, 19};

static int hymn_in_chord(int i)
{
    int k, pc = (par[P_ROOT] + HLEAD[i]) % 12;
    for (k = 0; k < chord_nt; k++)
        if (chord_pcs[k] == pc)
            return 1;
    return 0;
}

static int hymn_near(int i)                     /* the nearest place that holds a tone of the chord */
{
    int d;
    for (d = 0; d < 10; d++) {
        if (i - d >= 0 && hymn_in_chord(i - d))
            return i - d;
        if (i + d < 10 && hymn_in_chord(i + d))
            return i + d;
    }
    return i;
}

static void hymn_note(int semis, int joined)
{
    float was = lead.pitch;
    int n = 62 - ((62 - par[P_ROOT]) % 12 + 12) % 12 + semis + 12 * par[P_BOCT];
    if (lead.gate)
        midi(0x83, lead.midi_note, 0);
    lead.note = (float)n;
    lead.from = joined ? was : (float)n;
    lead.pitch = lead.from;
    lead.bend_at = 0.0f;
    if (joined && (n - was > 4.5f || was - n > 4.5f))
        lead.from = lead.pitch = (float)n;       /* a leap is taken cleanly */
    lead.bend_len = lead.from != lead.note ? (par[P_LEADVOICE] == 2 ? 0.17f : 0.14f) : 0.0f;
    lead.porta = 1;
    lead.player = 0;
    lead.fall = 0.0f;
    lead.midi_note = (uint8_t)n;
    lead.gate = 1;
    lead.age = 0.0f;
    midi(0x93, (uint32_t)n, 80);
}

static void hymn_lead(void)
{
    float dens = (float)par[P_DENSITY] * 0.01f, r;
    int semis, joined = lead.gate;
    if (!lead.gate) {                           /* a new phrase */
        if (par[P_BELLS] == 0 || par[P_DENSITY] == 0) {
            lead.timer = 2.0f;
            return;
        }
        lead.left = 3 + irand(4);
        lead.idx = hymn_near((hstate >= H_CLIMAX && hstate < H_OUTRO ? 4 : 2) + irand(6));
    } else if (lead.left > 0) {
        r = frand();
        lead.idx += r < 0.34f ? -1 : r < 0.62f ? 1 : r < 0.76f ? -2 : r < 0.9f ? 2 : r < 0.95f ? -3 : 3;
        if (lead.idx < 0)
            lead.idx = 2;
        if (lead.idx > 9)
            lead.idx = 7;
        if (lead.left == 1)
            lead.idx = hymn_near(lead.idx);
    } else {
        lead_off();
        lead.timer = (5.0f + 9.0f * frand()) * (1.4f - dens);
        return;
    }
    {   /* the nearest place that sits well over this chord */
        int d;
        for (d = 0; d < 10; d++) {
            if (lead.idx - d >= 0 && hymn_sings(HLEAD[lead.idx - d] % 12)) {
                lead.idx -= d;
                break;
            }
            if (lead.idx + d < 10 && hymn_sings(HLEAD[lead.idx + d] % 12)) {
                lead.idx += d;
                break;
            }
        }
    }
    semis = HLEAD[lead.idx];
    lead.left--;
    hymn_note(semis, joined);
    lead.timer = lead.left > 0 ? 1.6f + 2.4f * frand() : 5.0f + 3.0f * frand();
}

/* ------------------------------------------------------------ the player --- */
static uint32_t key_mask(void)                  /* the pitch classes a key sounds as pressed */
{
    uint32_t m = 0, r = (uint32_t)par[P_ROOT];
    int i;
    if (player.free)
        return 0xFFFu;
    if (bed_on()) {                             /* what sits well over this chord, and the chord itself: the keys that fit */
        m = HYMN[hstate].sing;
        m = ((m << r) | (m >> (12u - r))) & 0xFFFu;
        i = HYMN[hstate].tones;
        return m | (((((uint32_t)i << r) | ((uint32_t)i >> (12u - r)))) & 0xFFFu);
    }
    if (still_on()) {                           /* the scale and the chord; where the chord steps outside the
                                                 * scale, the scale's notes a semitone either side give way */
        uint32_t t = HYMN[hstate].tones, out;
        t = ((t << r) | (t >> (12u - r))) & 0xFFFu;
        m = ((pool << r) | (pool >> (12u - r))) & 0xFFFu;
        out = t & ~m;
        m &= ~(((out << 1) | (out >> 11) | (out >> 1) | (out << 11)) & 0xFFFu);
        return m | t;
    }
    if (tears_on()) {                           /* what sits well over this chord, and the chord itself */
        m = HYMN[hstate].sing;
        m = ((m << r) | (m >> (12u - r))) & 0xFFFu;
        i = HYMN[hstate].tones;
        return m | (((((uint32_t)i << r) | ((uint32_t)i >> (12u - r)))) & 0xFFFu);
    }
    return ((pool << r) | (pool >> (12u - r))) & 0xFFFu;
}

static int key_sound(int key)                   /* what a key plays: the lead's octave, then the nearest note */
{
    static const int8_t TRY[7] = {0, -1, 1, -2, 2, -3, 3};
    uint32_t m = key_mask();
    int i, n = key + 12 * par[P_BOCT];
    while (n > 103)
        n -= 12;
    while (n < 28)
        n += 12;
    for (i = 0; i < 7; i++)
        if (m >> ((n + TRY[i]) % 12) & 1u)
            return n + TRY[i];
    return n;
}

static void key_play(int key)
{
    int n = key_sound(key);
    if (lead.gate)
        midi(0x83, lead.midi_note, 0);
    lead.note = lead.from = lead.pitch = (float)n;
    lead.bend_at = lead.bend_len = 0.0f;        /* no glide: each note where it is */
    lead.fall = 0.0f;
    lead.porta = 0;
    lead.player = 1;
    lead.midi_note = (uint8_t)n;
    lead.gate = 1;
    lead.age = 0.0f;
    midi(0x93, (uint32_t)n, 90);
}

static int key_drop(int key)                    /* out of the held keys; 1 if it was the sounding one */
{
    int i, k;
    for (i = 0; i < player.n; i++)
        if (player.held[i] == key) {
            int top = i == player.n - 1;
            for (k = i; k < player.n - 1; k++)
                player.held[k] = player.held[k + 1];
            player.n--;
            return top;
        }
    return -1;
}

static void key_down(int key)
{
    key_drop(key);
    if (player.n == NHELD)
        key_drop(player.held[0]);
    player.held[player.n++] = (uint8_t)key;
    player.wait = PLAYER_WAIT;
    key_play(key);
}

static void key_up(int key)
{
    if (key_drop(key) != 1)
        return;
    player.wait = PLAYER_WAIT;
    if (player.n)                               /* back to the key still held */
        key_play(player.held[player.n - 1]);
    else
        lead_off();
}

static void key_fall(void)                      /* the ribbon: slowly down an octave, bright to dark */
{
    if (!player.n || !lead.gate || lead.bend_len > 0.0f)
        return;
    lead.from = lead.pitch;
    lead.note = lead.pitch - 12.0f;
    lead.bend_at = lead.age;
    lead.bend_len = 2.4f;
}

static void player_clear(void)
{
    player.n = 0;
    player.wait = 0.0f;
}

/* the celesta's glints: sparse and uneven, now one note, now two or three close together, from the D above
 * the C over middle C to the B nearly two octaves up. Only tones that sit well over the chord of the moment */
static float cel_wait = 3.0f;
static int cel_left, cel_last;
static int celesta_fits(int n)
{
    if (grinds(n))
        return 0;
    if (hymn_on())
        return hymn_sings((n - par[P_ROOT] + 120) % 12);
    return in_chord(n);
}

static void celesta_step(uint32_t k)
{
    float dens = (float)par[P_DENSITY] * 0.01f, u;
    int try_, n = 0;
    if (par[P_KEYS] != KEYS_CELESTA || !en_playing || !nsteps || !par[P_CELVOL] || !par[P_DENSITY] || bed_on())   /* (Grain and End Titles have the drone instead) */
        return;
    cel_wait -= (float)k * (1.0f / EN_SR);
    if (cel_wait > 0.0f)
        return;
    for (try_ = 0; try_ < 24; try_++) {
        if (cel_left > 0 && cel_last) {         /* in a cluster: near the last one */
            n = cel_last + irand(15) - 7;
        } else {                                /* mostly the lower part of the range */
            u = frand();
            n = 74 + (int)(u * u * 12.0f + frand() * 10.0f);
        }
        if (n >= 74 && n <= 95 && n != cel_last && celesta_fits(n))
            break;
    }
    if (try_ < 24) {
        celesta_voice(n + (par[P_BOCT] < 0 ? -12 : 0), 0.45f + 0.4f * frand() - (cel_left > 0 ? 0.1f : 0.0f), 0);
        cel_last = n;
        en_cel_note = (float)n;
        en_cel_count += 1.0f;
    }
    if (cel_left > 0) {
        cel_left--;
    } else {
        u = frand();
        cel_left = u < 0.68f ? 0 : u < 0.9f ? 1 : 2;
    }
    cel_wait = cel_left > 0 ? 0.18f + 0.45f * frand() : (4.0f + 6.0f * frand()) * (1.25f - dens);
}

static void lead_step(uint32_t n)               /* once a chunk: the phrases */
{
    float dens = (float)par[P_DENSITY] * 0.01f, r;
    int top;
    if (nsteps)
        en_key_mask = (uint16_t)key_mask();
    en_key_note = lead.player && lead.gate ? lead.midi_note : 0;
    en_key_state = player.n ? 2 : player.wait > 0.0f ? 1 : 0;
    if (player.n)                               /* the player has the voice */
        return;
    if (player.wait > 0.0f) {                   /* and keeps it a while: room to breathe and go on */
        player.wait -= (float)n * (1.0f / EN_SR);
        if (player.wait <= 0.0f) {
            lead.timer = 1.5f + 2.0f * frand();
            lead.left = 0;
        }
        return;
    }
    if (!en_playing || !nsteps) {
        lead_off();
        return;
    }
    lead.timer -= (float)n * (1.0f / EN_SR);
    if (lead.timer > 0.0f)
        return;
    if (space_on() && !lead.gate && !sp_lead) { /* End Titles: the lone melody only in the middle of the arc */
        lead.timer = 2.0f;
        return;
    }
    if (tears_on()) {
        hymn_lead();
        return;
    }
    top = 2 * nsteps;
    if (!lead.gate) {                           /* a new phrase */
        if (par[P_BELLS] == 0 || par[P_DENSITY] == 0) {
            lead.timer = 2.0f;
            return;
        }
        if (lead.rest > 0)
            lead.rest--;
        lead.left = 2 + irand(4);
        lead.idx = lead_chord_idx(nsteps / 2 + irand(nsteps));
        lead_note();
    } else if (lead.left > 0) {
        r = frand();
        lead.idx += r < 0.38f ? -1 : r < 0.55f ? -2 : r < 0.75f ? 1 : r < 0.85f ? 2 : 3 + irand(2);
        if (lead.idx < 1)
            lead.idx += 3;
        if (lead.idx > top)
            lead.idx -= 4;
        if (lead.left == 1)
            lead.idx = lead_chord_idx(lead.idx);
        lead_note();
    } else {                                    /* silence: shorter with more Density */
        lead_off();
        lead.timer = (7.0f + 14.0f * frand()) * (1.6f - (bed_on() ? fm_maxf(dens, 0.5f) : dens));   /* (Grain: a phrase every 8..23 s) */
        return;
    }
    lead.left--;
    lead.timer = lead.left > 0 ? 1.2f + 2.2f * frand() : 3.5f + 3.0f * frand();
    if (lead.left == 0) {
        float t = lead_fall();
        if (t > lead.timer)
            lead.timer = t;
    }
}

/* ---------------------------------------------------------------- pulse --- */
static void boom_fire(float vel)
{
    float f = mtof((float)(36 + chord_pcs[0]));
    boom.inc = f * 1.08f * (1.0f / EN_SR);
    boom.inc_end = f * (1.0f / EN_SR);
    boom.amp = vel;
    boom.namp = vel;
    boom.att = 0.0f;
    en_drum_glow[0] = 1.0f;
    midi(0x99, 47, (uint32_t)(vel * 100.0f));
    midi(0x89, 47, 0);
}

static void weather_bar(void)                   /* a bar: perhaps a stroke, perhaps answered */
{
    if (boom_gap > 0) {
        boom_gap--;
        return;
    }
    if (boom.wait > 0 || frand() < 0.0f) {
        boom.wait = 0;
        return;
        boom_fire(0.65f + 0.35f * frand());
        boom_gap = 3;
        if (frand() < 0.3f) {
            boom.wait = -(int32_t)(step_len * 6.0f);     /* negative: samples to the answer */
            boom.pend = 0.35f;
        }
    }
}

/* the grid: one call a sixteenth (MIDI clock: 6 ticks) */
static uint32_t sixteenth;
static uint8_t next_from = 4, next_fast = 12;   /* the steps of the bar where the preview begins, and hurries */

static int eighths(float secs, float bar, int hi)   /* about secs, as sixteenths in whole eighths, 4..hi */
{
    int n = 2 * (int)(8.0f * secs * EN_SR / bar + 0.5f);
    return n < 4 ? 4 : n > hi ? hi : n;
}
static void tick(void)
{
    int l;
    if ((sixteenth & 15u) == 0u)
        weather_bar();
    if ((sixteenth & 3u) == 0u) {               /* the loops step in quarter notes */
        for (l = 0; l < EN_NLOOP; l++) {
            int s = loop_pos[l];
            if (loop_note[l][s] >= 0 && !loop_rest[l])
                bell_ring(l, s);
            en_loop_pos[l] = (uint8_t)s;
            if (++loop_pos[l] >= EN_LOOP_LEN[l]) {
                loop_pos[l] = 0;
                loop_pass(l);
            }
        }
    }
    if ((sixteenth & 15u) == 0u && change_pending && !en_frozen) {   /* chords move on the bar */
        change_pending = 0;
        chord_change();
    }
    if ((sixteenth & 15u) == 0u) {              /* will the chord move on the next bar? */
        float bar = bar_clock > 0.0f ? bar_clock : 16.0f * step_len;   /* as measured: a MIDI clock's too */
        next_bar = drift_left <= bar;
        next_from = (uint8_t)(16 - eighths(2.5f, bar, 16));     /* not sooner: the new chord swells in slowly */
        next_fast = (uint8_t)(16 - eighths(1.0f, bar, 14));
        bar_clock = 0.0f;
    }
    sixteenth++;
    en_bars = sixteenth;
}

/* ------------------------------------------------- reverb: Dattorro's plate --- */
/* J. Dattorro, "Effect Design, Part 1", JAES 1997 (as in FoMni): a predelay, four input diffusers,
 * then a figure-eight tank of two halves, each a modulated allpass, a delay, a damping lowpass, an
 * allpass and a delay, feeding the other half. Stereo out from seven taps a side. The paper's lengths
 * are for 29761 Hz; DS() scales them to 44.1 kHz. */
#define DS(n) (((n) * 14818 + 5000) / 10000)          /* 44100 / 29761 */
#define PRE_N 1323                                   /* 30 ms */
#define EXC DS(16)
enum { L_PRE, L_IN1, L_IN2, L_IN3, L_IN4, L_APL, L_D1L, L_AP2L, L_D2L, L_APR, L_D1R, L_AP2R, L_D2R, L_N };
static const int DL_LEN[L_N] = {PRE_N, DS(142), DS(107), DS(379), DS(277), DS(672) + EXC + 2, DS(4453), DS(1800),
                                DS(3720), DS(908) + EXC + 2, DS(4217), DS(2656), DS(3163)};
#define DL_TOTAL (PRE_N + DS(142) + DS(107) + DS(379) + DS(277) + DS(672) + DS(4453) + DS(1800) + DS(3720) + DS(908) + \
                  DS(4217) + DS(2656) + DS(3163) + 2 * (EXC + 2))
static float pl_buf[DL_TOTAL] EN_POOL;
typedef struct {
    float *b;
    int n, i;
} dl_t;
static dl_t dl[L_N];
static float pl_bw, pl_damp_l, pl_damp_r, pl_decay = 0.5f, pl_decay_t = 0.5f, pl_dd2 = 0.5f, lfo_s, lfo_c = 1.0f;

static inline float tap(const dl_t *d, int k)
{
    int j = d->i - k;
    return d->b[j < 0 ? j + d->n : j];
}
static inline void push(dl_t *d, float x)
{
    d->b[d->i] = x;
    if (++d->i >= d->n)
        d->i = 0;
}
static inline float allpass(dl_t *d, int len, float x, float g)
{
    float z = tap(d, len), v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}
static inline float allpass_mod(dl_t *d, float len, float x, float g)
{
    int k = (int)len;
    float f = len - (float)k, z = tap(d, k) + (tap(d, k + 1) - tap(d, k)) * f, v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}

static inline void reverb(float in, float *ol, float *or_)
{
    float x, a, b, fb_l = tap(&dl[L_D2R], DS(3163)), fb_r = tap(&dl[L_D2L], DS(3720));
    push(&dl[L_PRE], in);
    x = tap(&dl[L_PRE], PRE_N);
    pl_bw += 0.6f * (x - pl_bw);
    x = allpass(&dl[L_IN1], DS(142), pl_bw, 0.75f);
    x = allpass(&dl[L_IN2], DS(107), x, 0.75f);
    x = allpass(&dl[L_IN3], DS(379), x, 0.625f);
    x = allpass(&dl[L_IN4], DS(277), x, 0.625f);
    {
        float s = lfo_s + 0.0001f * lfo_c, c = lfo_c - 0.0001f * s;
        lfo_s = s;
        lfo_c = c;
    }
    a = allpass_mod(&dl[L_APL], (float)DS(672) + (float)EXC * lfo_s, x + pl_decay * fb_l, -0.7f);
    push(&dl[L_D1L], a);
    b = tap(&dl[L_D1L], DS(4453));
    pl_damp_l += 0.34f * (b - pl_damp_l);
    b = allpass(&dl[L_AP2L], DS(1800), pl_damp_l * pl_decay, pl_dd2);
    push(&dl[L_D2L], b);
    a = allpass_mod(&dl[L_APR], (float)DS(908) + (float)EXC * lfo_c, x + pl_decay * fb_r, -0.7f);
    push(&dl[L_D1R], a);
    b = tap(&dl[L_D1R], DS(4217));
    pl_damp_r += 0.34f * (b - pl_damp_r);
    b = allpass(&dl[L_AP2R], DS(2656), pl_damp_r * pl_decay, pl_dd2);
    push(&dl[L_D2R], b);
    *ol = 0.6f * (tap(&dl[L_D1R], DS(266)) + tap(&dl[L_D1R], DS(2974)) - tap(&dl[L_AP2R], DS(1913)) +
                  tap(&dl[L_D2R], DS(1996)) - tap(&dl[L_D1L], DS(1990)) - tap(&dl[L_AP2L], DS(187)) -
                  tap(&dl[L_D2L], DS(1066)));
    *or_ = 0.6f * (tap(&dl[L_D1L], DS(353)) + tap(&dl[L_D1L], DS(3627)) - tap(&dl[L_AP2L], DS(1228)) +
                   tap(&dl[L_D2L], DS(2673)) - tap(&dl[L_D1R], DS(2111)) - tap(&dl[L_AP2R], DS(335)) -
                   tap(&dl[L_D2R], DS(121)));
}

static void plate_init(void)
{
    float *p = pl_buf;
    int k, i;
    for (k = 0; k < L_N; k++) {
        dl[k].b = p;
        dl[k].n = DL_LEN[k];
        dl[k].i = 0;
        p += DL_LEN[k];
    }
    for (i = 0; i < DL_TOTAL; i++)
        pl_buf[i] = 0.0f;
    pl_bw = pl_damp_l = pl_damp_r = 0.0f;
    lfo_s = 0.0f;
    lfo_c = 1.0f;
}

/* ------------------------------------------------- echo: tape and Echoplex --- */
/* After Discreet Music's chain: an Echoplex (a short, smearing echo, ~160 ms, fed back) and a tape loop
 * (long: up to ~5.6 s, synced to the tempo), each repeat a little darker and thinner, with a little
 * wow. The tape runs at a quarter rate (11 kHz, 16-bit, mono): it loses its highs anyway. Two heads:
 * the first plays the loop's length, the second a part of it (3/4 at first). With Motion the echo
 * evolves: each head wanders across the field, the feedback leans now on one head, now on the other
 * (the repeats fall in changing patterns, left and right), and now and then the second head slides to
 * another part of the loop, as a head moved by hand (the repeats bend a little in pitch on the way).
 * The Echoplex has a second tap, for the right. */
#define TAPE_N 62000                             /* 5.6 s at 11.025 kHz */
#define TAPE_SR 11025.0f
static int16_t tape[TAPE_N] EN_POOL;
static int tape_w, tape_ph;
static float tape_acc, tape_lp, tape_hp, tape_p1, tape_p2, tape_c1, tape_c2;
static float head2 = 0.75f, head2_t = 0.75f, head2_v;   /* its place (of the loop), target, speed */
static float fb_lean;                            /* 0..1: how much of the feedback is the second head's */
static float hg[4] = {1.0f, 0.0f, 0.0f, 1.0f};   /* the heads' pan gains: 1 left, 1 right, 2 left, 2 right */
static uint32_t head_left;                       /* samples until the second head may move */
#define PLEX_N 7100                              /* 160 ms at 44.1 kHz */
#define PLEX_TAP 2700                            /* the right's tap: ~100 ms */
static int16_t plex[PLEX_N];
static int plex_w;
static float plex_lp, plex_lp2;

static inline float tape_read(float d)           /* d quarter-rate samples ago */
{
    int k = (int)d, i0, i1;
    float f = d - (float)k, a, c;
    i0 = tape_w - k;
    i1 = i0 - 1;
    if (i0 < 0)
        i0 += TAPE_N;
    if (i1 < 0)
        i1 += TAPE_N;
    a = (float)tape[i0];
    c = (float)tape[i1];
    return (a + (c - a) * f) * (1.0f / 12000.0f);
}
static inline int16_t s16(float x)
{
    x *= 12000.0f;
    return (int16_t)(x > 32767.0f ? 32767.0f : x < -32767.0f ? -32767.0f : x);
}

static void echo_time(void)
{
    int i = par[P_ETIME];
    float beat, t;
    if (par[P_TEMPO] <= 0)
        return;                                  /* not yet (en_init applies in order) */
    beat = 60.0f / (float)par[P_TEMPO];
    t = ETIME_BEATS[i] * beat;
    while (t * TAPE_SR > (float)(TAPE_N - 8) && i > 0)
        t = ETIME_BEATS[--i] * beat;             /* too long for the tape: the next shorter */
    if (t * TAPE_SR > (float)(TAPE_N - 8))
        t = (float)(TAPE_N - 8) / TAPE_SR;
    echo_len_t = t * TAPE_SR;
    if (echo_len <= 0.0f)
        echo_len = echo_len_t;
}

/* once a chunk: where the heads sit in the field, how the feedback leans, the second head's slide */
static void heads_step(uint32_t n)
{
    float p, want, vmax;
    int i;
    for (i = 0; i < 2; i++) {
        p = fm_clampf((i ? 0.7f : -0.7f) + 0.9f * motion * mod[6 + i].v, -1.0f, 1.0f);
        p = (p + 1.0f) * (FM_PI / 4.0f);
        hg[2 * i] = fm_cosf(p);
        hg[2 * i + 1] = fm_sinf(p);
    }
    fb_lean = 0.25f * motion * (1.0f + mod[8].v);
    if (head_left <= n) {
        head_left = (uint32_t)((20.0f + 40.0f * frand()) * EN_SR);
    } else {
        head_left -= n;
    }
    /* its speed (a part of the loop per tape sample): at most a bend of ~4 cents, easing in and out */
    vmax = 0.0025f / fm_maxf(echo_len, 100.0f);
    want = fm_clampf((head2_t - head2) * (1.0f / (2.0f * TAPE_SR)), -vmax, vmax);
    head2_v += (want - head2_v) * fm_minf((float)n * (1.0f / EN_SR), 1.0f);
}

/* one sample of both: the input (a mono send) to the tape's heads (el, er) and the Echoplex (xl, xr) */
static inline void echoes(float in, float *el, float *er, float *xl, float *xr)
{
    float y = (float)plex[plex_w] * (1.0f / 12000.0f);         /* the Echoplex: 160 ms, fed back, darker */
    int t = plex_w - PLEX_TAP;
    plex_lp += 0.35f * (y - plex_lp);
    plex_lp2 += 0.35f * ((float)plex[t < 0 ? t + PLEX_N : t] * (1.0f / 12000.0f) - plex_lp2);
    plex[plex_w] = s16(in + 0.55f * plex_lp);
    if (++plex_w >= PLEX_N)
        plex_w = 0;
    *xl = plex_lp;
    *xr = plex_lp2;
    tape_acc += in + 0.3f * plex_lp;
    if (++tape_ph >= 4) {                        /* the tape, a quarter of the time */
        float d, h1, h2, fb;
        tape_ph = 0;
        echo_len += (echo_len_t - echo_len) * 0.001f;
        head2 += head2_v;
        d = echo_len * (1.0f + 0.0005f * motion * mod[5].v);   /* wow */
        if (d > (float)(TAPE_N - 4))
            d = (float)(TAPE_N - 4);
        h1 = tape_read(d);
        h2 = tape_read(d * head2);
        tape_lp += 0.55f * (h1 + fb_lean * (h2 - h1) - tape_lp);   /* each time round: darker, thinner */
        tape_hp += 0.03f * (tape_lp - tape_hp);
        fb = tape_lp - tape_hp;
        if (++tape_w >= TAPE_N)
            tape_w = 0;
        tape[tape_w] = s16(tape_acc * 0.25f + echo_fb * fb);
        tape_acc = 0.0f;
        tape_p1 = tape_c1;
        tape_p2 = tape_c2;
        tape_c1 = h1;
        tape_c2 = h2;
    }
    {   /* between the tape's samples: a line from the last to the next; then to the field */
        float f = (float)tape_ph * 0.25f;
        float h1 = tape_p1 + (tape_c1 - tape_p1) * f, h2 = tape_p2 + (tape_c2 - tape_p2) * f;
        *el = hg[0] * h1 + hg[2] * h2;
        *er = hg[1] * h1 + hg[3] * h2;
    }
}

/* ------------------------------------------------------------ parameters --- */
static int pulse;
static uint32_t ext_age;

static void tempo_set(void) { step_len = EN_SR * 60.0f / ((float)par[P_TEMPO] * 4.0f); }

#ifdef DECKARD            /* the Deckard web build only: the FM-1 firmware is the same as before */
/* MIDI switched on while the garden sounds (a recording starts, a port is joined): say which notes are held now,
 * so that what began before is not missing. Only MIDI; the sound is the same. */
static uint8_t dr_held[128];                    /* the drone notes sent on channel 6 and not yet ended */
static void midi_sync(void)
{
    int i;
    for (i = 0; i < 128; i++)
        dr_held[i] = 0;                         /* the drone notes are sent again, next chunk */
    if (!en_playing)
        return;
    for (i = 0; i < EN_NPAD; i++)
        if (pad[i].midi_note && pad[i].amp > 1e-3f)
            midi(0x90, pad[i].midi_note, (uint32_t)(50.0f + 40.0f * pad[i].peak));
    if (!bass.rest && bass.amp > 1e-3f)
        midi(0x92, bass.midi_note, 80);
    if (lead.gate)
        midi(0x93, lead.midi_note, 80);
}
#endif

static void apply(int p, int v)
{
    const en_param_t *pi = &PARAMS[p];
    if (v < pi->lo)
        v = pi->lo;
    if (v > pi->hi)
        v = pi->hi;
    par[p] = (int16_t)v;
    switch (p) {
    case P_PAD: pad_vol = (float)(v * v) * 0.0001f; break;
    case P_BELLS: bell_vol = (float)(v * v) * 0.0001f; break;
    case P_CHIMEVOL: chime_vol = (float)(v * v) * 0.0001f; break;
    case P_CELVOL: cel_vol = (float)(v * v) * 0.0004f; break;     /* 50: 1, 100: 4 (+12 dB) */
    case P_BASS: bass_vol = (float)(v * v) * 0.0001f; break;
    case P_PULSE: pulse_vol = (float)(v * v) * 0.0001f; break;
    case P_BASSOCT:
        if (nsteps)
            bass_to(bass.midi_note % 12);
        break;
    case P_GLIDE: glide_k = 1.0f / ((0.02f + 0.012f * (float)v) * EN_SR); break;   /* 20 ms .. 1.2 s */
    case P_SWING: city_amt = fm_sqrtf((float)v * 0.01f); break;   /* low settings stay audible */
    case P_HATS: rain_amt = (float)v * 0.01f; break;
    case P_MACHINE: machine_amt = fm_sqrtf((float)v * 0.01f); break;
    case P_DRIFT:
        if (drift_total > 0.0f && !bed_on()) {                /* keep the progress, at the new pace */
            float frac = drift_left / drift_total;
            drift_total = drift_secs(v) * EN_SR;
            drift_left = frac * drift_total;
        }
        break;
    case P_ECHO: echo_send = (float)(v * v) * 0.0001f; break;
    case P_ETIME: echo_time(); break;
    case P_REVERB: rev_send = (float)(v * v) * 0.0001f; break;
    case P_SIZE:
        pl_decay_t = 0.6f + 0.375f * (float)v * 0.01f;     /* to 0.975: a long hall */
        echo_fb = 0.5f + 0.32f * (float)v * 0.01f;
        break;
    case P_BRIGHT: bright = (float)v; break;
    case P_SWELL: swell = (float)v; break;
    case P_EVOLVE: evolve = (float)v * 0.01f; break;
    case P_BTONE: btone = (float)v * 0.01f; break;
    case P_PADTONE: pad_handoff(); break;        /* the voices cross over as they did for a new key */
    case P_MOTION: motion = (float)v * 0.01f; break;
    case P_BOCT:                                 /* let it be heard now: a bell from the first loop */
        if (en_playing && nsteps) {
            int l, k;
            for (l = 0; l < EN_NLOOP; l++)
                for (k = 0; k < EN_LOOP_LEN[l]; k++)
                    if (loop_note[l][k] >= 0) {
                        bell_ring(l, k);
                        return;
                    }
        }
        break;
    case P_TUNE: tunefac = fm_exp2f((float)v * (1.0f / 1200.0f)); break;
    case P_TEMPO:
        tempo_set();
        echo_time();
        break;
    case P_ROOT:
        if (nsteps) {
            pad_retarget();
            pad_handoff();
            bass_to(bass_home());
        }
        break;
    case P_MIDI:
        if (!v)
            en_midi_out(0xB0, 123, 0);
#ifdef DECKARD
        else
            midi_sync();
#endif
        break;
    default: break;
    }
}

static void pool_set(uint32_t p)
{
    pool = (p | 1u) & 0xFFFu;
    scale_set();
    if (deg >= nsteps)
        deg = 0;
    pad_retarget();
    pad_handoff();
    bass_to(bass_home());
}

static void regrow(void)                        /* a new piece: fresh loops, home chord, patterns home */
{
    int l;
    prog_pos = 0;
    hstate = form_first();
    hopen = hymn_on() ? hymn_open() : 0.0f;
    for (l = 0; l < EN_NLOOP; l++) {
        loop_regrow(l);
        loop_rest[l] = 0;
    }
    deg = 0;
    colour = 1;
    pad_retarget();
    pad_handoff();
    bass_to(bass_home());
    player_clear();
    lead_off();
    lead.timer = 6.0f;
    cel_wait = 3.0f;
    cel_left = cel_last = 0;
    bass.rest = 0;
    en_pulse_rest = 0;
    colour = 1;
#ifdef DECKARD
    bar_clock = 0.0f;                           /* the first chord counts a whole bar, not what is left of the bar the piece was in: a recording begins at the beginning */
#endif
    drift_reset();
    change_pending = 0;
}

static void notes_off(void)
{
    int i;
    for (i = 0; i < 4; i++)
        en_midi_out(0xB0 | (uint32_t)i, 123, 0);
    en_midi_out(0xB9, 123, 0);
#ifdef DECKARD
    en_midi_out(0xB5, 123, 0);
    for (i = 0; i < 128; i++)
        dr_held[i] = 0;
#endif
}

/* the city: slow things once a chunk, then the samples. Fixed state, no new buffers */
static void city_init(void)
{
    uint8_t *p = (uint8_t *)&city;
    uint32_t i;
    for (i = 0; i < sizeof city; i++)
        p[i] = 0;
    city.swl = city.swr = city.swl_t = city.swr_t = 0.7f;
    city.fwait = 6.0f;
    city.hwait = 25.0f;
    city.gwait = 9.0f;
    p = (uint8_t *)&train;
    for (i = 0; i < sizeof train; i++)
        p[i] = 0;
    train.t = -1.0f;
    train.wait = 20.0f;
    train.dir = 1.0f;
    svf_coefs(train.kc, 1500.0f, 0.5f);
    city.fdir = 1.0f;
    svf_coefs(city.fc, 400.0f, 0.55f);
    p = (uint8_t *)&mach;
    for (i = 0; i < sizeof mach; i++)
        p[i] = 0;
    mach.t = -1.0f;
    mach.wait = 15.0f;                          /* the first visit; then minutes apart */
    mach.prog = -1;
    mach.bmul = mach.xmul = mach.level = 1.0f;
    svf_coefs(mach.bc, 600.0f, 0.5f);
    svf_coefs(mach.pc, 265.0f, 0.14f);
    for (i = 0; i < NCLK; i++)
        svf_coefs(mach.kc[i], CLK_F[i], CLK_K[i]);
    for (i = 0; i < NTICK; i++)
        svf_coefs(mach.tc[i], TICK_F[i], 0.09f);
    svf_coefs(mach.ac, 6700.0f, 0.3f);
}

static void quiet(void)
{
    int i;
    for (i = 0; i < NBELL; i++)
        bell[i].on = 0;
    boom.amp = boom.namp = 0.0f;
    boom.wait = 0;
    player_clear();
    lead_off();
    lead.amp = 0.0f;
    sky.gate = 0.0f;
    for (i = 0; i < NDROP; i++)
        drop[i].s0 = drop[i].s1 = drop[i].hit = 0.0f;
    for (i = 0; i < EN_NPAD; i++)
        pad[i].amp = 0.0f;
    bass.amp = 0.0f;
    notes_off();
}

void en_init(void)
{
    int i;
    for (i = 0; i <= SN; i++)
        sint[i] = fm_sinf((float)i * (FM_TWO_PI / (float)SN));
    for (i = 0; i <= CLIP_N; i++)
        clip_t[i] = fm_tanhf((float)i * (8.0f / CLIP_N));
    plate_init();
    for (i = 0; i < TAPE_N; i++)
        tape[i] = 0;
    for (i = 0; i < PLEX_N; i++)
        plex[i] = 0;
    tape_w = plex_w = tape_ph = 0;
    head2 = head2_t = 0.75f;
    head2_v = 0.0f;
    echo_len = 0.0f;
    q_r = q_w = 0;
    for (i = 0; i < NMOD; i++) {
        mod[i].v = mod[i].tgt = 0.0f;
        mod[i].left = 0;
    }
    for (i = 0; i < EN_NPAD; i++) {
        pad[i].note = pad[i].target = (float)(50 + 7 * i);
        pad[i].pan = PAD_PAN[i];
        pad[i].amp = 0.0f;
        pad[i].ph[0] = 0.0f;
        pad[i].ph[1] = 0.37f;
        pad[i].sph = 0.0f;
        pad[i].vib = 0.3f * (float)i;
        pad[i].age = pad[i].fe = pad[i].fe1 = 0.0f;
        pad[i].att = 4.0f;
        pad[i].drift = pad[i].drift_t = pad[i].drift_left = 0.0f;
        pad[i].ic[0] = pad[i].ic[1] = pad[i].ic[2] = pad[i].ic[3] = 0.0f;
        pad[i].midi_note = 0;
        pad[i].hf = 1.0f;
        pad[i].hand = 0;
        pad[i].pk = pad[i].peak = 0.8f;
        pad[i].on = pad[i].ix = pad[i].sub = pad[i].fade = 0.0f;
        pad_copy(&tail[i], &pad[i]);
        tail[i].hf = 0.0f;
        vel_hp[i] = vel_nz[i] = 0.0f;
    }
    vel_air = 0.0f;
    svf_coefs(vel_c, 85.0f, 0.75f);
    arcm = 0.0f;
    pad_gain = 0.0f;
    colour = 1;
    boom.ph = boom.ph2 = boom.amp = boom.namp = boom.att = boom.nlp = 0.0f;
    boom.wait = 0;
    boom_gap = 2;
    sky.gate = sky.hl = sky.hr = sky.hl2 = sky.hr2 = 0.0f;
    sky.next = 4000;
    sky.which = 0;
    city_init();
    for (i = 0; i < NDROP; i++) {
        drop[i].s0 = drop[i].s1 = drop[i].hit = 0.0f;
        svf_coefs(drop[i].c, 2500.0f, 0.03f);
        drop[i].gl = drop[i].gr = 0.5f;
    }
    for (i = 0; i < EN_NDRUM; i++)
        en_drum_pat[i] = 0;
    lead.ph0 = 0.0f;
    lead.ph1 = 0.5f;
    lead.amp = lead.fe = lead.s0 = lead.s1 = lead.lp = lead.vib = lead.age = 0.0f;
    lead.rph = 0.31f;
    lead.bloom = lead.lfo = lead.page = 0.0f;
    lead.sung = 0;
    lead.gate = 0;
    lead.left = 0;
    lead.idx = 4;
    lead.note = lead.pitch = lead.from = 62.0f;
    lead.bend_at = lead.bend_len = lead.vd = lead.fall = 0.0f;
    lead.rest = 2;
    lead.timer = 6.0f;
    cel_wait = 3.0f;
    cel_left = cel_last = 0;
    for (i = 0; i < P_NPARAMS; i++)
        apply(i, PARAMS[i].def);
    pool_set(EN_MODE_POOL[par[P_MODE]]);
    for (i = 0; i < EN_NPAD; i++)
        pad[i].note = pad[i].target;
    bass.note = bass.target;
    for (i = 0; i < EN_NLOOP; i++) {
        loop_pos[i] = 0;
        loop_regrow(i);
    }
    drift_reset();
    pl_decay = pl_decay_t;
}

/* ------------------------------------------------------------ transport --- */
static void clock_pulse(void)
{
    if (pulse == 0)
        tick();
    if (!en_ext)
        midi(0xF8, 0, 0);
    if (++pulse >= 6)
        pulse = 0;
}

static void play_start(int from_top)
{
    int i;
    if (from_top) {
        pulse = 0;
        sixteenth = 0;
        next_bar = 0;
        lead.timer = 6.0f;
        for (i = 0; i < EN_NLOOP; i++)
            loop_pos[i] = 0;
    }
    pulse_left = 0.0f;
    bar_clock = 0.0f;
    en_playing = 1;
    pad_gate = 1.0f;
    for (i = 0; i < EN_NPAD; i++)               /* from silence: the breaths start over, overlapping */
        if (pad[i].amp < 1e-4f) {
            pad[i].t = START_T[i];
            pad[i].midi_note = 0;
            pad_breathe(&pad[i], i);
        }
    if (bass.amp < 1e-4f)
        bass.note = bass.target;
    midi(0x92, bass.midi_note, 80);
    if (!en_ext)
        midi(from_top ? 0xFA : 0xFB, 0, 0);
}

static void play_stop(void)
{
    boom.wait = 0;
    if (!player.n)
        lead_off();
    en_playing = 0;
    en_next_mask = 0;
    en_next_on = 0;
    pad_gate = 0.0f;
    if (!en_ext)
        midi(0xFC, 0, 0);
    notes_off();
}

static void drain(void)
{
    while (q_r != q_w) {
        uint32_t c = q[q_r % QN];
        int a = (int)(c >> 16 & 0xFFu), b = (int)(int16_t)(c & 0xFFFFu);
        BARRIER();
        q_r++;
        switch (c >> 24) {
        case C_SET:
            if (a < P_NPARAMS)
                apply(a, b);
            break;
        case C_POOL: pool_set((uint32_t)b & 0xFFFu); break;
        case C_PLAY:
            if (a && !en_playing)
                play_start(1);
            else if (!a && en_playing)
                play_stop();
            break;
        case C_NEXT:
            if (en_playing)
                change_pending = 1;
            else
                chord_change();
            break;
        case C_FREEZE: en_frozen = (uint8_t)(a != 0); break;
        case C_SEED:
            rng ^= (uint32_t)(b & 0xFFFF) * 2654435761u;
            if (!rng)
                rng = 1u;
            break;
        case C_CLOCK:
            en_ext = 1;
            ext_age = 0;
            if (a == EN_CLK_TICK) {
                if (en_playing)
                    clock_pulse();
            } else if (a == EN_CLK_START) {
                play_start(1);
            } else if (a == EN_CLK_CONTINUE) {
                if (!en_playing)
                    play_start(0);
            } else if (en_playing) {
                play_stop();
            }
            break;
        case C_PANIC: quiet(); break;
        case C_REGROW: regrow(); break;
        case C_KEY:
            if (b)
                key_down(a);
            else
                key_up(a);
            break;
        case C_KEYFREE: player.free = (uint8_t)a; break;
        case C_KEYFALL: key_fall(); break;
        }
    }
}

/* --------------------------------------------------------------- render --- */
#define BLK 256
static float mixl[BLK], mixr[BLK], rsend[BLK], esend[BLK];

/* the pad's bus: only the edge taken off (each voice has its own filter). The width comes from the
 * voices' places, the echo's two heads and the plate. */
static float padl[BLK], padr[BLK];
static float plp[2];
static float pad_lp = 0.42f;                    /* the bus's one pole (below); in Grain it follows Bright, down to a soft 300 Hz */
/* the pad into the echo: hardly at all in the monument, where it would bring the last chord back into the next */
static float pad_echo = 0.2f;

/* Velvet's bus: a resonant highpass low down (weight without mud) and a breath of air, very faint, that
 * rises and falls with the chord */
#define AIR_GAIN 0.007f
EN_RAM static void pad_bus(uint32_t n)
{
    const float c = pad_lp;                     /* one pole, about 3.8 kHz (in Grain: from Bright, some 0.3 to 3.8 kHz) */
    const float air = vel_air * AIR_GAIN;
    const int vel = air > 1e-7f;
    const float esk = pad_echo;
    uint32_t j;
    for (j = 0; j < n; j++) {
        float l, r;
        plp[0] += c * (padl[j] - plp[0]);
        plp[1] += c * (padr[j] - plp[1]);
        l = plp[0];
        r = plp[1];
        if (vel) {
            float x[2], v1, v2, v3;
            int h;
            x[0] = l;
            x[1] = r;
            for (h = 0; h < 2; h++) {
                float w = white();
                v3 = x[h] - vel_hp[2 * h + 1];
                v1 = vel_c[0] * vel_hp[2 * h] + vel_c[1] * v3;
                v2 = vel_hp[2 * h + 1] + vel_c[1] * vel_hp[2 * h] + vel_c[2] * v3;
                vel_hp[2 * h] = 2.0f * v1 - vel_hp[2 * h];
                vel_hp[2 * h + 1] = 2.0f * v2 - vel_hp[2 * h + 1];
                vel_nz[2 * h] += 0.17f * (w - vel_nz[2 * h]);               /* a band around 1 kHz */
                vel_nz[2 * h + 1] += 0.07f * (vel_nz[2 * h] - vel_nz[2 * h + 1]);
                x[h] += -vel_c[3] * v1 - v2 + air * (vel_nz[2 * h] - vel_nz[2 * h + 1]);
            }
            l = x[0];
            r = x[1];
        }
        mixl[j] += l * 0.8f;
        mixr[j] += r * 0.8f;
        rsend[j] += (l + r) * 0.6f;
        esend[j] += (l + r) * esk;
    }
    plp[0] = fm_flush(plp[0]);
    plp[1] = fm_flush(plp[1]);
    {
        int h;
        for (h = 0; h < 4; h++) {
            vel_hp[h] = fm_flush(vel_hp[h]);
            vel_nz[h] = fm_flush(vel_nz[h]);
        }
    }
}

/* one pad voice, up to 32 samples between two looks at its coefficients */
typedef struct {
    float p0, p1, ps, amp, s0, s1, s2, s3, tgt;
    float gl, gr, sawk, sink, ssub, pw0, pw1, idt0, idt1;     /* idt: 1 / inc, so the edges need no divide */
    float gl2, gr2;                                     /* Velvet: the second layer's place */
} padrun_t;

EN_INLINE float edge_saw(float t, float dt, float idt)  /* blep_saw, its step's inverse given */
{
    float y = 2.0f * t - 1.0f;
    if (t < dt) {
        float x = t * idt;
        y -= x + x - x * x - 1.0f;
    } else if (t > 1.0f - dt) {
        float x = (t - 1.0f) * idt;
        y -= x * x + x + x + 1.0f;
    }
    return y;
}

/* kind: the colour, 0 Brass, 1 Pad, 2 Strings, 3 Choir, 4 Hollow (Velvet has its own loop); constant at each use, so each gets its own loop */
EN_INLINE void pad_loop(const pad_t *v, padrun_t *r, uint32_t j, uint32_t end, const int kind)
{
    float p0 = r->p0, p1 = r->p1, ps = r->ps, amp = r->amp, s0 = r->s0, s1 = r->s1, s2 = r->s2, s3 = r->s3;
    const float tgt = r->tgt, gl = r->gl, gr = r->gr, sawk = r->sawk, sink = r->sink, ssub = r->ssub, pw0 = r->pw0,
                pw1 = r->pw1, oct = kind == 3 ? 2.0f : 1.0f,                    /* the choir sings an octave up */
                inc0 = v->inc[0] * oct, inc1 = v->inc[1] * oct, idt0 = r->idt0 / oct, idt1 = r->idt1 / oct,
                a0 = v->c1[0], a1 = v->c1[1], a2 = v->c1[2], b0 = v->c2[0], b1 = v->c2[1], b2 = v->c2[2];
    for (; j < end; j++) {
        float x, v1, v2, v3, sub = 0.0f;
        if (kind != 2)
            sub = ps < 0.5f ? 4.0f * ps - 1.0f : 3.0f - 4.0f * ps;
        if (kind == 4) {                        /* hollow: two square waves, only the odd harmonics, over a
                                                 * triangle an octave down */
            float q0 = p0 + 0.5f, q1 = p1 + 0.5f;
            if (q0 >= 1.0f)
                q0 -= 1.0f;
            if (q1 >= 1.0f)
                q1 -= 1.0f;
            x = HOLLOW_GAIN * (edge_saw(p0, inc0, idt0) - edge_saw(q0, inc0, idt0)
                               + edge_saw(p1, inc1, idt1) - edge_saw(q1, inc1, idt1)) + 0.22f * sub;
        } else if (kind == 2) {                 /* strings: two pulses whose widths drift apart, no sub */
            float q0 = p0 + pw0, q1 = p1 + pw1;
            if (q0 >= 1.0f)
                q0 -= 1.0f;
            if (q1 >= 1.0f)
                q1 -= 1.0f;
            x = STRING_GAIN * (edge_saw(p0, inc0, idt0) - edge_saw(q0, inc0, idt0)
                               + edge_saw(p1, inc1, idt1) - edge_saw(q1, inc1, idt1));
            if (ssub > 0.0f)                    /* Grain: the lowest voice with a soft sine an octave below it */
                x += ssub * sine(ps);
        } else
            x = sawk * (edge_saw(p0, inc0, idt0) + edge_saw(p1, inc1, idt1)) + 0.3f * sub;
        if (sink > 0.0f)                        /* the hymn: mostly the pure tone, the saws behind it */
            x += sink * sine(p0);
        p0 += inc0;
        if (p0 >= 1.0f)
            p0 -= 1.0f;
        p1 += inc1;
        if (p1 >= 1.0f)
            p1 -= 1.0f;
        ps += 0.5f * inc0;
        if (ps >= 1.0f)
            ps -= 1.0f;
        if (kind == 3) {                        /* choir: the saws through both formants side by side */
            float a, b;
            v3 = x - s1;
            v1 = a0 * s0 + a1 * v3;
            v2 = s1 + a1 * s0 + a2 * v3;
            s0 = 2.0f * v1 - s0;
            s1 = 2.0f * v2 - s1;
            a = v1 * CHOIR_K1;
            v3 = x - s3;
            v1 = b0 * s2 + b1 * v3;
            v2 = s3 + b1 * s2 + b2 * v3;
            s2 = 2.0f * v1 - s2;
            s3 = 2.0f * v2 - s3;
            b = v1 * CHOIR_K2;
            x = CHOIR_GAIN * (a + 0.75f * b) + 0.12f * sub;
        } else {
            v3 = x - s1;                        /* the first stage, resonant */
            v1 = a0 * s0 + a1 * v3;
            v2 = s1 + a1 * s0 + a2 * v3;
            s0 = 2.0f * v1 - s0;
            s1 = 2.0f * v2 - s1;
            x = v2;
            if (kind == 0) {                    /* Brass: a second, for 24 dB */
                v3 = x - s3;
                v1 = b0 * s2 + b1 * v3;
                v2 = s3 + b1 * s2 + b2 * v3;
                s2 = 2.0f * v1 - s2;
                s3 = 2.0f * v2 - s3;
                x = v2;
            }
        }
        amp += (tgt - amp) * 0.01f;
        x *= amp;
        padl[j] += x * gl;
        padr[j] += x * gr;
    }
    r->p0 = p0;
    r->p1 = p1;
    r->ps = ps;
    r->amp = amp;
    r->s0 = s0;
    r->s1 = s1;
    r->s2 = s2;
    r->s3 = s3;
}

#define VELVET_GAIN 0.58f
EN_INLINE void velvet_loop(const pad_t *v, padrun_t *r, uint32_t j, uint32_t end)
{
    float p0 = r->p0, p1 = r->p1, ps = r->ps, amp = r->amp;
    const float tgt = r->tgt, gl = r->gl * VELVET_GAIN, gr = r->gr * VELVET_GAIN, gl2 = r->gl2 * VELVET_GAIN,
                gr2 = r->gr2 * VELVET_GAIN, inc0 = v->inc[0], inc1 = v->inc[1], incs = 0.25f * (inc0 + inc1),
                ia = v->c1[0], ib = v->c1[1], sk = 0.34f * v->sub;
    for (; j < end; j++) {
        float a, b, s;
        /* 4 turns added: the table wants a phase that is not negative */
        a = 0.7f * sine(p0 + 4.0f + ia * sine(p0));
        b = 0.48f * sine(p1 + 4.0f + ib * sine(2.0f * p1));
        s = sk * sine(ps);
        p0 += inc0;
        if (p0 >= 1.0f)
            p0 -= 1.0f;
        p1 += inc1;
        if (p1 >= 1.0f)
            p1 -= 1.0f;
        ps += incs;
        if (ps >= 1.0f)
            ps -= 1.0f;
        amp += (tgt - amp) * 0.01f;
        padl[j] += (a * gl + b * gl2 + s * (gl + gl2) * 0.5f) * amp;
        padr[j] += (a * gr + b * gr2 + s * (gr + gr2) * 0.5f) * amp;
    }
    r->p0 = p0;
    r->p1 = p1;
    r->ps = ps;
    r->amp = amp;
}

#define IRON_GAIN 0.5f
EN_INLINE void iron_loop(const pad_t *v, padrun_t *r, uint32_t j, uint32_t end)
{
    float p0 = r->p0, p1 = r->p1, amp = r->amp, z = r->s0;
    const float tgt = r->tgt, gl = r->gl * IRON_GAIN, gr = r->gr * IRON_GAIN, gl2 = r->gl2 * IRON_GAIN,
                gr2 = r->gr2 * IRON_GAIN, inc0 = v->inc[0], inc1 = v->inc[1], ia = v->c1[0], ib = v->c1[1],
                fb = v->c1[2], pw = v->c2[0];
    for (; j < end; j++) {
        float m, a, b;
        /* 4 turns added: the table wants a phase that is not negative */
        m = sine(p0 + 4.0f + fb * z);
        z += 0.5f * (m - z);                    /* the mean of the last two: feedback without fizz */
        a = 0.62f * sine(p0 + 4.0f + ia * m);
        b = 0.5f * sine(p1 + 4.0f + ib * sine(2.0f * p1 + pw));
        p0 += inc0;
        if (p0 >= 1.0f)
            p0 -= 1.0f;
        p1 += inc1;
        if (p1 >= 1.0f)
            p1 -= 1.0f;
        amp += (tgt - amp) * 0.01f;
        padl[j] += (a * gl + b * gl2) * amp;
        padr[j] += (a * gr + b * gr2) * amp;
    }
    r->p0 = p0;
    r->p1 = p1;
    r->amp = amp;
    r->s0 = z;
}

EN_RAM static void pad_run(const pad_t *v, padrun_t *r, uint32_t j, uint32_t end)
{
    if (v->voices == VELVET)
        velvet_loop(v, r, j, end);
    else if (v->voices == IRON)
        iron_loop(v, r, j, end);
    else if (v->voices == 0)
        pad_loop(v, r, j, end, 0);
    else if (v->voices == 1)
        pad_loop(v, r, j, end, 1);
    else if (v->voices == 2)
        pad_loop(v, r, j, end, 2);
    else if (v->voices == HOLLOW)
        pad_loop(v, r, j, end, 4);
    else
        pad_loop(v, r, j, end, 3);
}

static void render_pad(uint32_t n)
{
    int i;
    float lvl = 0.0f;
    uint32_t j0;
    for (j0 = 0; j0 < n; j0++)
        padl[j0] = padr[j0] = 0.0f;
    const float g = pad_vol * PAD_LEVEL * sp[SP_PAD];
    const int hy = tears_on();
    const float sawk = hy ? 0.11f + 0.17f * fm_clampf(hopen, 0.0f, 1.0f) : 0.34f, sink = hy ? 0.5f : 0.0f;
    pad_gain += (pad_gate - pad_gain) * fm_minf((float)n / ((pad_gate > 0.0f ? 2.0f : 5.0f) * EN_SR), 1.0f);
    float air = 0.0f;
    int k;
    pad_sub += ((bed_on() ? PAD_SUB : 0.0f) - pad_sub) * fm_minf((float)n * (1.0f / (1.0f * EN_SR)), 1.0f);
    hsweep += (float)n * (1.0f / (11.0f * EN_SR));          /* one sweep in about eleven seconds */
    if (hsweep >= 1.0f)
        hsweep -= 1.0f;
    for (k = 0; k < 2 * EN_NPAD; k++) {
        pad_t *v = k < EN_NPAD ? &pad[k] : &tail[k - EN_NPAD];
        padrun_t r;
        float pn;
        uint32_t j;
        i = k & (EN_NPAD - 1);
        if (v->amp < 1e-5f && (pad_gain < 1e-4f || (k >= EN_NPAD && v->hf <= 0.0f))) {
            v->amp = 0.0f;
            continue;
        }
        r.p0 = v->ph[0];
        r.p1 = v->ph[1];
        r.ps = v->sph;
        r.amp = v->amp;
        r.s0 = v->ic[0];
        r.s1 = v->ic[1];
        r.s2 = v->ic[2];
        r.s3 = v->ic[3];
        pn = fm_clampf(v->pan + 0.35f * motion * mod[(i + 3) % NMOD_PAD].v, -1.0f, 1.0f);
        r.gl = fm_cosf((pn + 1.0f) * (FM_PI / 4.0f)) * g;
        r.gr = fm_sinf((pn + 1.0f) * (FM_PI / 4.0f)) * g;
        r.gl2 = r.gl;
        r.gr2 = r.gr;
        if (v->voices == VELVET || v->voices == IRON) {     /* two layers either side of the voice's place */
            float a = fm_clampf(pn - 0.3f, -1.0f, 1.0f), b = fm_clampf(pn + 0.3f, -1.0f, 1.0f);
            r.gl = fm_cosf((a + 1.0f) * (FM_PI / 4.0f)) * g;
            r.gr = fm_sinf((a + 1.0f) * (FM_PI / 4.0f)) * g;
            r.gl2 = fm_cosf((b + 1.0f) * (FM_PI / 4.0f)) * g;
            r.gr2 = fm_sinf((b + 1.0f) * (FM_PI / 4.0f)) * g;
        }
        r.sawk = sawk;
        r.sink = sink;
        r.ssub = i == 0 ? pad_sub : 0.0f;
        r.pw0 = 0.34f + 0.15f * mod[i].v;
        r.pw1 = 0.52f - 0.13f * mod[(i + 1) % NMOD_PAD].v;
        for (j = 0; j < n; j += 32u) {
            pad_coefs(v, i);
            r.tgt = pad_level_of(v, hy) * pad_gain * v->hf;
            r.idt0 = 1.0f / v->inc[0];
            r.idt1 = 1.0f / v->inc[1];
            EN_CALL(pad_run)(v, &r, j, j + 32u < n ? j + 32u : n);
        }
        v->ic[0] = fm_flush(r.s0);
        v->ic[1] = fm_flush(r.s1);
        v->ic[2] = fm_flush(r.s2);
        v->ic[3] = fm_flush(r.s3);
        v->amp = r.amp;
        v->ph[0] = r.p0;
        v->ph[1] = r.p1;
        v->sph = r.ps;
        if (v->voices == VELVET)
            air += r.amp;
        if (k < EN_NPAD) {
            en_pad_note[i] = (uint8_t)v->note;
            en_pad_amp[i] = r.amp;
        }
        lvl = fm_maxf(lvl, r.amp);
    }
    en_pad_level = lvl;
    vel_air += (air * g - vel_air) * 0.05f;
    pad_echo = still_on() ? 0.04f : 0.2f;
    {   /* Grain: the pad's upper harmonics eased off, from Bright (35: 0.7 kHz, 50: 1.1 kHz); slowly, so it never clicks */
        float t = 0.42f;
        if (grain_on()) {
            float x = (300.0f * (2.0f * FM_PI / EN_SR)) * fm_exp2f(0.037f * bright);
            t = fm_minf(x / (1.0f + x), 0.42f);
        } else if (space_on()) {                /* End Titles: shut under the ice (240 Hz), opening over minutes to about 3 kHz */
            float x = (240.0f * (2.0f * FM_PI / EN_SR)) * fm_exp2f(3.6f * sp[SP_OPEN] + 0.025f * (bright - 30.0f));
            t = fm_minf(x / (1.0f + x), 0.42f);
        }
        pad_lp += (t - pad_lp) * fm_minf((float)n * (1.0f / (0.5f * EN_SR)), 1.0f);
    }
    EN_CALL(pad_bus)(n);
}

#define RUMBLE 6.0f
EN_RAM static void bass_run(uint32_t n, float g, float tgt, float rate, float inc, float rg, float sub, float h2)
{
    uint32_t j;
    float ph = bass.ph, amp = bass.amp, a = rum[0], b = rum[1], c = rum[2];
    const int low = rg > 1e-6f;
    for (j = 0; j < n; j++) {
        float x = sine(ph) * 0.75f + sine(ph * 0.5f + 0.25f) * sub + sine(ph * 2.0f) * h2;
        ph += inc;
        if (ph >= 2.0f)                          /* two turns: the sub-octave's period */
            ph -= 2.0f;
        amp += (tgt - amp) * rate;
        x *= amp * g;
        mixl[j] += x;
        mixr[j] += x;
        rsend[j] += x * 0.08f;
        if (low) {                              /* noise between some 30 and 110 Hz: a city's engine room */
            a += 0.016f * (white() - a);
            b += 0.016f * (a - b);
            c += 0.0042f * (b - c);
            x = (b - c) * amp * rg;
            mixl[j] += x;
            mixr[j] += x;
            rsend[j] += x * 0.2f;
        }
    }
    rum[0] = fm_flush(a);
    rum[1] = fm_flush(b);
    rum[2] = fm_flush(c);
    bass.ph = ph;
    bass.amp = amp;
}

static float bass_gr;                           /* 0..1, Grain's bass: no sub-octave (nobody hears it) and more of the octave above */
static float bass_m = 1.0f, bass_tg;            /* Grain's bass envelope: level 0.5..1, and the note it last settled on */
static int bass_ph;                             /* 0 sustain, 1 release (0.6 s), 2 attack (1.4 s): the note changes at the bottom, like a pad swelling */
static void render_bass(uint32_t n)
{
    const float tgt = en_playing && !bass.rest ? 1.0f : 0.0f,
                rate = tgt > 0.0f ? 1.0f / ((2.5f - 2.1f * bass_gr) * EN_SR) : 1.0f / (4.0f * EN_SR);   /* (Grain: in over 0.4 s) */
    float inc, g;
    if (bass.amp < 1e-5f && !en_playing) {
        bass.amp = 0.0f;
        en_bass_level = 0.0f;
        return;
    }
    bass_gr += ((bed_on() ? 1.0f : 0.0f) - bass_gr) * fm_minf((float)n * (1.0f / (1.0f * EN_SR)), 1.0f);
    if (bass_gr > 0.5f) {                       /* Grain: ease out, change the note, swell back in, in step with the pads' attack */
        const float dt = (float)n * (1.0f / EN_SR), rel = space_on() ? 2.5f : 0.6f, att = space_on() ? 4.0f : 1.4f;   /* (End Titles: slowly) */
        if (bass_ph == 0 && fm_fabsf(bass.target - bass_tg) > 0.5f)
            bass_ph = 1;
        if (bass_ph == 1) {
            bass_m -= dt * (0.5f / rel);
            if (bass_m <= 0.5f) {
                bass_m = 0.5f;
                bass.note = bass_tg = bass.target;
                bass_ph = 2;
            }
        } else if (bass_ph == 2) {
            bass_m += dt * (0.5f / att);
            if (bass_m >= 1.0f) {
                bass_m = 1.0f;
                bass_ph = 0;
            }
        }
    } else {
        bass_ph = 0;
        bass_tg = bass.target;
        bass_m += (1.0f - bass_m) * fm_minf((float)n * (1.0f / EN_SR), 1.0f);
    }
    if (bass_gr <= 0.5f || bass_ph == 0)
        bass.note += (bass.target - bass.note) * fm_minf((float)n * glide_k * (1.0f + 5.0f * bass_gr), 1.0f);   /* Glide (in Grain: the envelope does the work) */
    inc = mtof(bass.note) * (1.0f / EN_SR);
    g = bass_vol * 0.42f * bass_m * sp[SP_BASS];
    if (bass_gr > 0.0f) {                       /* Grain: the low A as loud as the D above it (the ear hears a deep note less): half as much again */
        float d = ((float)(45 + 12 * par[P_BASSOCT] + 5) - bass.note) * 0.2f;
        g *= 1.0f + bass_gr * 0.5f * fm_clampf(d, 0.0f, 1.0f);
    }
    rum_amt += ((monument_on() ? 1.0f : 0.0f) - rum_amt) * fm_minf((float)n * (1.0f / (2.0f * EN_SR)), 1.0f);
    EN_CALL(bass_run)(n, g, tgt, rate, inc, g * rum_amt * RUMBLE * (0.75f + 0.25f * mod[0].v), 0.45f - 0.3f * bass_gr, 0.12f + 0.33f * bass_gr);
    en_bass_level = bass.amp;
}

/* Drone 5ths (Grain): the root of the chord and the fifth above it, two long soft notes. When the chord changes they
 * fade out, move, and swell back in, slowly. Two sines each (the second harmonic gives a little body), the fifth a
 * little lower, the two apart in the stereo field, much of both into the reverb. */
#define DRONE_LEVEL 0.04f
static struct {
    float ph[2], note, lvl, t;
    int pc, st;                                 /* the root's pitch class sounding; 0 sustain, 1 fade out, 2 swell in */
} drone;

EN_RAM static void drone_run(uint32_t n, float a0, float a1, float inc0, float inc1, float breath)
{
    uint32_t j;
    float p0 = drone.ph[0], p1 = drone.ph[1], a = a0;
    const float da = (a1 - a0) / (float)n, l0 = 0.64f, r0 = 0.36f, l1 = 0.38f, r1 = 0.62f;
    for (j = 0; j < n; j++) {
        float x0 = (sine(p0) + 0.3f * sine(p0 * 2.0f)) * a, x1 = (sine(p1) + 0.3f * sine(p1 * 2.0f)) * a * 0.75f * breath;
        p0 += inc0;
        if (p0 >= 1.0f)
            p0 -= 1.0f;
        p1 += inc1;
        if (p1 >= 1.0f)
            p1 -= 1.0f;
        a += da;
        mixl[j] += x0 * l0 + x1 * l1;
        mixr[j] += x0 * r0 + x1 * r1;
        rsend[j] += (x0 + x1) * 0.45f;
    }
    drone.ph[0] = p0;
    drone.ph[1] = p1;
}

static void render_drone(uint32_t n)
{
    const int on = grain_on() && en_playing && nsteps;
    const float dt = (float)n * (1.0f / EN_SR);
    float a0 = drone.lvl, inc0, inc1;
    if (!on && drone.lvl <= 1e-5f) {
        drone.lvl = 0.0f;
        drone.st = 0;
        return;
    }
    if (!on) {
        drone.lvl -= dt * 0.25f;
        drone.st = 0;
    } else {
        const int pc = en_chord_root % 12;
        if (drone.st != 1 && drone.pc != pc && drone.lvl > 0.0f)
            drone.st = 1;
        if (drone.lvl <= 0.0f && drone.st == 0)
            drone.pc = -1;                      /* silent: go straight to the chord */
        if (drone.st == 1) {
            drone.lvl -= dt * (1.0f / 1.5f);    /* out in 1.5 s */
            if (drone.lvl <= 0.0f)
                drone.st = 0;
        } else if (drone.pc != pc) {
            drone.pc = pc;
            drone.note = (float)(48 + ((pc - 48) % 12 + 12) % 12);
            drone.st = 2;
        } else if (drone.lvl < 1.0f) {
            drone.lvl += dt * (1.0f / 1.5f);    /* in over 1.5 s */
        } else {
            drone.st = 0;
        }
    }
    drone.lvl = fm_clampf(drone.lvl, 0.0f, 1.0f);
    inc0 = mtof(drone.note) * (1.0f / EN_SR);
    inc1 = mtof(drone.note + 7.0f) * (1.0f / EN_SR);
    if (drone.lvl > 0.0f || a0 > 0.0f) {
        const float low = 1.0f + 0.6f * fm_clampf((57.0f - drone.note) * (1.0f / 7.0f), 0.0f, 1.0f);   /* the deep notes (D3) are heard less: up to +4 dB */
        const float g = DRONE_LEVEL * cel_vol * low * (0.8f + 0.2f * mod[1].v);   /* the Celesta knob is the Drone knob in Grain: the Grain default is 70 */
        EN_CALL(drone_run)(n, a0 * g, drone.lvl * g, inc0, inc1, 0.85f + 0.15f * mod[2].v);
    }
}

/* End Titles: the music is in the drone, the filter and the room, not in the chords. Where the arc stands (the seven
 * chords of its form, about seven minutes at 64) sets how far the pad's filter opens and which layers sound: at first
 * only the deep bass, one dark pad and the drone's root; then the fifth, the glass F, the drone an octave up with the
 * ninth, a shimmer of high partials heard only in the reverb, the bells and a lone melody; then back down, until the
 * pad and the bass are gone and a deep drone on D is left. The drone's level is the Celesta knob (labelled Drone).
 * Every layer a sine or two, pitched a few cents apart by the slow motion, so it never stands quite still */
#define SPACE_LEVEL 0.1f
static struct {
    float note, lvl, ph[7];
} sdr[2];                                       /* the drone twice: the new chord's fades in while the old one fades out */
static int sdr_cur, sdr_pc = -1;
static float glass_ph[2], glass_gate, wind_s[4], wind_g, wind_gt, wind_wait, wind_c;

static float sstep(float x, float a, float b)
{
    x = fm_clampf((x - a) / (b - a), 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

static void space_step(uint32_t n)              /* once a chunk: the arc, its layers eased over a few seconds */
{
    const float k = fm_minf((float)n * (1.0f / (3.0f * EN_SR)), 1.0f);
    float tg[SP_N], p;
    int i;
    for (i = 0; i < SP_N; i++)
        tg[i] = 0.0f;
    tg[SP_PAD] = tg[SP_BASS] = 1.0f;
    sp_lead = 0;
    if (space_on()) {
        p = fm_clampf(((float)(hstate - H_SPACE) + en_drift) * (1.0f / (float)(H_N - H_SPACE)), 0.0f, 1.0f);
        sp_p = p;
        tg[SP_OPEN] = sstep(p, 0.08f, 0.55f) * (1.0f - sstep(p, 0.62f, 0.88f));
        tg[SP_PAD] = tg[SP_BASS] = 1.0f - sstep(p, 0.87f, 0.95f);
        tg[SP_LOW] = sstep(p, 0.87f, 0.95f);
        tg[SP_GLASS] = sstep(p, 0.12f, 0.24f) * (1.0f - sstep(p, 0.80f, 0.90f));
        tg[SP_ROOT] = 0.55f + 0.45f * sstep(p, 0.0f, 0.3f);
        tg[SP_FIFTH] = sstep(p, 0.10f, 0.28f) * (1.0f - sstep(p, 0.84f, 0.92f));
        tg[SP_UP] = sstep(p, 0.26f, 0.44f) * (1.0f - sstep(p, 0.70f, 0.85f));
        tg[SP_SHIM] = sstep(p, 0.32f, 0.50f) * (1.0f - sstep(p, 0.68f, 0.82f));
        tg[SP_BELLS] = sstep(p, 0.30f, 0.45f) * (1.0f - sstep(p, 0.70f, 0.82f));
        tg[SP_WIND] = 0.4f + 0.6f * tg[SP_OPEN];
        {   /* the very end: the drone and the wind settle too, to a third, so the round closes and the next begins */
            const float end = 1.0f - 0.7f * sstep(p, 0.93f, 1.0f);
            tg[SP_ROOT] *= end;
            tg[SP_LOW] *= end;
            tg[SP_WIND] *= end;
        }
        sp_lead = p > 0.34f && p < 0.74f;
    }
    for (i = 0; i < SP_N; i++)                  /* (the pad and the bass come back slowly: in over about ten seconds) */
        sp[i] += (tg[i] - sp[i]) * ((i == SP_PAD || i == SP_BASS) && tg[i] > sp[i] ? k * 0.3f : k);
}

EN_RAM static void tone_run(uint32_t n, float *phase, float inc, float a0, float a1, float h2, float gl, float gr, float rs)
{
    uint32_t j;
    float p = *phase, a = a0;
    const float da = (a1 - a0) / (float)n;
    for (j = 0; j < n; j++) {
        float x = (sine(p) + h2 * sine(p * 2.0f)) * a;
        p += inc;
        if (p >= 1.0f)
            p -= 1.0f;
        a += da;
        mixl[j] += x * gl;
        mixr[j] += x * gr;
        rsend[j] += x * rs;
    }
    *phase = p;
}

EN_RAM static void wind_run(uint32_t n, float a0, float a1, float c)   /* low noise, the highs gone: wind, not hiss */
{
    uint32_t j;
    float a = a0, l1 = wind_s[0], l2 = wind_s[1], r1 = wind_s[2], r2 = wind_s[3];
    const float da = (a1 - a0) / (float)n;
    for (j = 0; j < n; j++) {
        l1 += c * (white() - l1);
        l2 += c * (l1 - l2);
        r1 += c * (white() - r1);
        r2 += c * (r1 - r2);
        a += da;
        mixl[j] += l2 * a;
        mixr[j] += r2 * a;
        rsend[j] += (l2 + r2) * a * 0.3f;
    }
    wind_s[0] = fm_flush(l1);
    wind_s[1] = fm_flush(l2);
    wind_s[2] = fm_flush(r1);
    wind_s[3] = fm_flush(r2);
}

static float drift_inc(float note, int m, float cents)   /* a note's step, pitched a few cents about by slow motion m */
{
    return mtof(note) * (1.0f / EN_SR) * (1.0f + cents * 0.000578f * mod[m % NMOD].v);
}

static void render_space(uint32_t n)
{
    static const float OFF[7] = {0.0f, 7.0f, 12.0f, 14.0f, -12.0f, 31.0f, 38.0f};   /* root, fifth, octave, ninth, below, shimmer */
    static const float H2[7] = {0.3f, 0.25f, 0.15f, 0.1f, 0.5f, 0.0f, 0.0f};
    static const float GL[7] = {0.6f, 0.7f, 0.35f, 0.6f, 0.65f, 0.05f, 0.05f}, GR[7] = {0.6f, 0.35f, 0.7f, 0.4f, 0.65f, 0.05f, 0.05f};
    static const float RS[7] = {0.45f, 0.5f, 0.6f, 0.6f, 0.15f, 0.9f, 0.9f};
    const float dt = (float)n * (1.0f / EN_SR), g = SPACE_LEVEL * cel_vol;
    const int on = space_on() && en_playing && nsteps != 0;
    float w[7];
    int s, l;
    if (on) {
        const int pc = en_chord_root % 12;
        if (pc != sdr_pc) {                     /* a new chord: the other drone takes it, and swells in */
            if (sdr[sdr_cur].lvl > 0.0f)
                sdr_cur ^= 1;
            sdr[sdr_cur].note = (float)(45 + ((pc - 45) % 12 + 12) % 12);   /* A2..G#3: D3, and Bb2 */
            sdr_pc = pc;
        }
    } else {
        sdr_pc = -1;
    }
    w[0] = sp[SP_ROOT];
    w[1] = sp[SP_FIFTH] * 0.7f;
    w[2] = sp[SP_UP] * 0.5f;
    w[3] = sp[SP_UP] * 0.35f;
    w[4] = sp[SP_LOW] * 1.4f;                   /* the deep one is heard less */
    w[5] = sp[SP_SHIM] * 0.3f * (0.6f + 0.4f * mod[6].v);
    w[6] = sp[SP_SHIM] * 0.22f * (0.6f + 0.4f * mod[7].v);
    for (s = 0; s < 2; s++) {                   /* each drone in and out over five seconds */
        const float a0 = sdr[s].lvl;
        float a1 = a0 + (on && s == sdr_cur ? dt : -dt) * (1.0f / 5.0f), e0, e1;
        a1 = fm_clampf(a1, 0.0f, 1.0f);
        sdr[s].lvl = a1;
        if (a0 <= 0.0f && a1 <= 0.0f)
            continue;
        e0 = a0 * (2.0f - a0) * g;              /* nearly even in power as the two cross */
        e1 = a1 * (2.0f - a1) * g;
        for (l = 0; l < 7; l++)
            if (w[l] > 1e-4f)
                EN_CALL(tone_run)(n, &sdr[s].ph[l], drift_inc(sdr[s].note + OFF[l], l + 2 * s, 4.0f), e0 * w[l], e1 * w[l], H2[l], GL[l], GR[l], RS[l]);
    }
    {   /* the glass F: held through both chords, mostly in the room; it goes when the music stops */
        const float g0 = glass_gate;
        glass_gate = fm_clampf(glass_gate + (on ? dt : -dt) * (1.0f / 4.0f), 0.0f, 1.0f);
        if (sp[SP_GLASS] > 1e-4f && (g0 > 0.0f || glass_gate > 0.0f)) {
            const float f = (float)(62 - ((62 - par[P_ROOT]) % 12 + 12) % 12 + 15), a = sp[SP_GLASS] * g * 0.32f * (0.75f + 0.25f * mod[8].v);
            EN_CALL(tone_run)(n, &glass_ph[0], drift_inc(f, 5, 2.0f), a * g0, a * glass_gate, 0.12f, 0.3f, 0.36f, 0.9f);
            EN_CALL(tone_run)(n, &glass_ph[1], drift_inc(f + 19.02f, 3, 2.0f), a * g0 * 0.08f, a * glass_gate * 0.08f, 0.0f, 0.25f, 0.2f, 0.9f);
        }
    }
    {   /* wind: gusts come and go, the filter opening a little with each */
        const float a0 = wind_g;
        wind_wait -= dt;
        if (wind_wait <= 0.0f) {
            wind_gt = 0.25f + 0.75f * frand();
            wind_wait = 3.0f + 6.0f * frand();
        }
        wind_g += ((on ? wind_gt * sp[SP_WIND] : 0.0f) - wind_g) * fm_minf(dt * 0.4f, 1.0f);
        wind_c = (180.0f + 420.0f * wind_g) * (2.0f * FM_PI / EN_SR);
        if (wind_g > 1e-4f || a0 > 1e-4f)
            EN_CALL(wind_run)(n, a0 * pulse_vol * 7.0f, wind_g * pulse_vol * 7.0f, wind_c);
    }
}

#ifdef DECKARD
/* Deckard only: the drone layers (Grain's root and fifth; End Titles' root, fifth, octave, ninth, deep note and glass F) as
 * long notes on channel 6, so a DAW can sound them. The audio is not changed. Once a chunk: which notes should sound now
 * (a layer is heard above a small level), against which are held. */
static void drone_midi(void)
{
    static const signed char OFFN[5][2] = {{0, 99}, {7, 99}, {12, 14}, {-12, 99}, {0, 99}};
    uint8_t want[128];
    int k, s, l;
    for (k = 0; k < 128; k++)
        want[k] = 0;
    if (par[P_MIDI] && en_playing && nsteps) {
        if (grain_on() && drone.lvl > 0.02f) {
            want[(int)(drone.note + 0.5f) & 127] = 1;
            want[(int)(drone.note + 7.5f) & 127] = 1;
        }
        if (space_on()) {
            const float lv[5] = {sp[SP_ROOT], sp[SP_FIFTH], sp[SP_UP], sp[SP_LOW], 0.0f};
            for (s = 0; s < 2; s++) {
                if (sdr[s].lvl <= 0.02f)
                    continue;
                for (l = 0; l < 4; l++) {
                    int o;
                    if (lv[l] < 0.08f)
                        continue;
                    for (o = 0; o < 2; o++) {
                        const int n = (int)(sdr[s].note + 0.5f) + OFFN[l][o];
                        if (OFFN[l][o] != 99 && n > 0 && n < 128)
                            want[n] = 1;
                    }
                }
            }
            if (sp[SP_GLASS] > 0.08f && glass_gate > 0.05f) {
                const int n = 62 - ((62 - par[P_ROOT]) % 12 + 12) % 12 + 15;
                if (n > 0 && n < 128)
                    want[n] = 1;
            }
        }
    }
    for (k = 0; k < 128; k++) {
        if (want[k] && !dr_held[k]) {
            dr_held[k] = 1;
            midi(0x95, (uint32_t)k, 64);
        } else if (!want[k] && dr_held[k]) {
            dr_held[k] = 0;
            midi(0x85, (uint32_t)k, 0);
        }
    }
}
#endif

EN_RAM static void bell_run(bell_t *v, uint32_t j, uint32_t n, float g)
{
    float cph = v->cph, mph = v->mph, amp = v->amp, idx = v->idx, att = v->att, tine = v->tine, dph = v->dph;
    const float arate = v->arate, dinc = v->dinc, dmix = dinc > 0.0f ? 0.6f : 0.0f;
    const float hk = v->hk, rs = v->rs, es = v->es, mrate = v->mrate;
    float ma = v->ma;
        for (; j < n; j++) {
            float m = sine(mph) * idx * ma, x;
            float p = cph + m + 4.0f;            /* + 4 turns: positive for the table */
            x = (sine(p) + dmix * sine(dph) + (hk * idx + 0.35f * tine) * sine(7.0f * cph) + 0.5f * tine * sine(3.0f * cph)) *
                amp * att * g;
            dph += dinc;
            if (dph >= 1.0f)
                dph -= 1.0f;
            tine *= 0.99972f;                    /* gone in a few tenths of a second */
            mixl[j] += x * v->gl;
            mixr[j] += x * v->gr;
            rsend[j] += x * rs;
            esend[j] += x * es;
            ma += (1.0f - ma) * mrate;
            cph += v->cinc;
            mph += v->minc;
            if (cph >= 1.0f)
                cph -= 1.0f;
            if (mph >= 1.0f)
                mph -= 1.0f;
            amp *= v->adec;
            idx *= v->idec;
            att += (1.0f - att) * arate;         /* the strike: ~4 ms, or soft as a slowed piano (~50 ms) */
        }
    v->cph = cph;
    v->mph = mph;
    v->dph = dph;
    v->amp = amp;
    v->idx = idx;
    v->att = att;
    v->ma = ma;
    v->tine = fm_flush(tine);
}

static void render_bells(uint32_t n)
{
    int i;
    const float g = chime_vol * 0.44f * (space_on() ? sp[SP_BELLS] : 1.0f);
    for (i = 0; i < NBELL; i++) {
        bell_t *v = &bell[i];
        uint32_t j = 0;
        if (!v->on)
            continue;
        if (v->wait > 0) {
            if ((uint32_t)v->wait >= n) {
                v->wait -= (int32_t)n;
                continue;
            }
            j = (uint32_t)v->wait;
            v->wait = 0;
        }
        EN_CALL(bell_run)(v, j, n, v->mrate > 0.0f ? CEL_REF * cel_vol * 0.44f : g);     /* (a celesta) */
        if (v->amp < 0.0008f) {
            v->on = 0;
            midi(0x81, v->note, 0);
        }
    }
}

/* the lead as a reed: a tenor's register, a hollow buzzing source (saw against a shifted saw), two
 * resonances for the body, breath in the tone, an edge on the attack that settles, and a wide vibrato
 * that comes in early. A likeness made from these, not a sampled saxophone */
static void render_sax(uint32_t n)
{
    const float g = (lead.player ? fm_maxf(bell_vol, 0.4f) * 1.5f : lead_base()) * 0.30f;   /* a player is heard */
    const float rise = lead.player ? 0.035f : 0.07f;
    float ph = lead.ph0, amp = lead.amp, s0 = lead.s0, s1 = lead.s1, a0 = lead.a0, a1 = lead.a1, b0 = lead.b0,
          b1 = lead.b1, bite = lead.bite;
    uint32_t j;
    svf_coefs(lead.f1, 560.0f, 0.42f);
    svf_coefs(lead.f2, 1320.0f, 0.36f);
    for (j = 0; j < n; j++) {
        float x, v1, v2, v3, y, nz;
        if (!(j & 31u)) {
            float m, f, cut, u;
            lead.age += PAD_DT;
            u = lead.bend_len > 0.0f ? fm_clampf((lead.age - lead.bend_at) / lead.bend_len, 0.0f, 1.0f) : 1.0f;
            lead.fall = lead.bend_len > 0.0f ? u : 0.0f;
            lead.pitch = lead.from + (lead.note - lead.from) * u * u * (3.0f - 2.0f * u);
            bite += ((lead.gate && lead.age < 0.16f ? 1.0f : 0.0f) - bite) * (PAD_DT / (lead.age < 0.16f ? 0.04f : 0.35f));
            lead.fe += ((lead.gate ? 0.8f : 0.0f) - lead.fe) * (PAD_DT / (lead.gate ? 0.35f : 0.6f));
            lead.vib += 5.1f * PAD_DT;
            if (lead.vib >= 1.0f)
                lead.vib -= 1.0f;
            lead.vd += (fm_clampf((lead.age - 0.45f) * 1.1f, 0.0f, 1.0f) * (0.24f + 0.1f * motion) - lead.vd) *
                       (PAD_DT / 0.12f);
            m = lead.pitch + lead.vd * sine(lead.vib);
            if (lead.note > 74.5f && !lead.player)   /* the generated lines: down into the tenor's range */
                m -= 12.0f;
            f = mtof(m);
            lead.inc = f * (1.0f / EN_SR);
            cut = 900.0f * fm_exp2f((m - 64.0f) * (0.35f / 12.0f) + 1.6f * btone + 0.7f * lead.fe + 0.9f * bite - 0.8f * lead.fall);
            svf_coefs(lead.c, fm_clampf(cut, 300.0f, 6000.0f), 1.1f);
        }
        nz = white();
        y = ph + 0.43f;
        if (y >= 1.0f)
            y -= 1.0f;
        x = 0.62f * blep_saw(ph, lead.inc) - 0.34f * blep_saw(y, lead.inc);
        x *= 1.0f + (0.015f + 0.14f * bite) * nz;      /* the reed's rasp rides on the tone, mostly at the attack */
        x += nz * (0.008f + 0.09f * bite);             /* and a little breath */
        ph += lead.inc;
        if (ph >= 1.0f)
            ph -= 1.0f;
        v3 = x - a1;
        v1 = lead.f1[0] * a0 + lead.f1[1] * v3;
        v2 = a1 + lead.f1[1] * a0 + lead.f1[2] * v3;
        a0 = 2.0f * v1 - a0;
        a1 = 2.0f * v2 - a1;
        y = v1 * 0.62f;
        v3 = x - b1;
        v1 = lead.f2[0] * b0 + lead.f2[1] * v3;
        v2 = b1 + lead.f2[1] * b0 + lead.f2[2] * v3;
        b0 = 2.0f * v1 - b0;
        b1 = 2.0f * v2 - b1;
        y += v1 * (0.30f + 0.25f * btone) + x * 0.28f;
        v3 = y - s1;
        v1 = lead.c[0] * s0 + lead.c[1] * v3;
        v2 = s1 + lead.c[1] * s0 + lead.c[2] * v3;
        s0 = 2.0f * v1 - s0;
        s1 = 2.0f * v2 - s1;
        amp += ((lead.gate ? 1.0f : 0.0f) - amp) * (lead.gate ? 1.0f / (rise * EN_SR) : 1.0f / (0.45f * EN_SR));
        x = v2 * amp * (0.8f + 0.2f * lead.fe + 0.25f * bite) * g;
        mixl[j] += x * 0.75f;
        mixr[j] += x * 0.65f;
        rsend[j] += x * 0.85f;
        esend[j] += x * 0.45f;
    }
    lead.ph0 = ph;
    lead.amp = amp;
    lead.bite = fm_flush(bite);
    lead.s0 = fm_flush(s0);
    lead.s1 = fm_flush(s1);
    lead.a0 = fm_flush(a0);
    lead.a1 = fm_flush(a1);
    lead.b0 = fm_flush(b0);
    lead.b1 = fm_flush(b1);
}

/* the ribbon lead: a singing, horn-like voice after the big polysynths of the late 1970s, here by two FM
 * pairs a few cents apart. One at 1:1, round and full; one at 1:2, hollow, nearer a horn or a voice. The
 * index starts low, swells to its brightest a second and a half or so into the phrase, and sinks again, so the
 * tone darkens as it goes off into the room. A soft attack (about 120 ms), a small reach up into the first note
 * of a phrase as from a ribbon, and a vibrato that comes in after the note has stood a while */
static void render_ribbon(uint32_t n)
{
    const float g = (lead.player ? fm_maxf(bell_vol, 0.4f) * 1.5f : lead_base()) * 0.34f;
    const int hy = tears_on();
    const float rise = (lead.player ? 0.05f : 0.067f) * EN_SR, fall = (lead.player ? 0.45f : hy ? 1.1f : 0.8f) * EN_SR;
    const float up = 1.0f / rise, down = 1.0f / fall;
    float ph0 = lead.ph0, ph1 = lead.rph, amp = lead.amp, s0 = lead.s0, s1 = lead.s1, a0 = lead.a0, a1 = lead.a1;
    float ia = 0.0f, ib = 0.0f, inc = lead.inc;
    uint32_t j;
    svf_coefs(lead.f1, 820.0f, 0.75f);          /* one broad body resonance: the "ah" of it */
    for (j = 0; j < n; j++) {
        float x, v1, v2, v3, y;
        if (!(j & 31u)) {
            float m, f, cut, u, want, tau, reach, hi, depth;
            if (lead.gate && !lead.sung) {      /* a new phrase */
                lead.page = 0.0f;
                lead.bloom = 0.0f;
            }
            lead.sung = lead.gate;
            lead.age += PAD_DT;
            lead.page += PAD_DT;
            u = lead.bend_len > 0.0f ? fm_clampf((lead.age - lead.bend_at) / lead.bend_len, 0.0f, 1.0f) : 1.0f;
            lead.fall = lead.bend_len > 0.0f && !lead.porta ? u : 0.0f;
            lead.pitch = lead.from + (lead.note - lead.from) * u * u * (3.0f - 2.0f * u);
            u = fm_clampf(lead.page * (1.0f / 0.16f), 0.0f, 1.0f);
            reach = -0.45f * (1.0f - u) * (1.0f - u);       /* under half a semitone, once a phrase */
            /* the swell: up to the middle of the phrase, then slowly home; quickly dark once let go */
            if (!lead.gate) {
                want = 0.05f;
                tau = 0.9f;
            } else if (lead.page < 1.7f) {
                want = 1.15f;
                tau = 0.85f;
            } else {
                want = 0.45f;
                tau = 2.8f;
            }
            lead.bloom += (want - lead.bloom) * (PAD_DT / tau);
            lead.lfo += 0.19f * PAD_DT;
            if (lead.lfo >= 1.0f)
                lead.lfo -= 1.0f;
            lead.vib += 5.2f * PAD_DT;
            if (lead.vib >= 1.0f)
                lead.vib -= 1.0f;
            depth = fm_clampf((lead.age - 0.6f) * (1.0f / 0.7f), 0.0f, 1.0f) * (0.2f + 0.07f * motion);
            lead.vd += (depth - lead.vd) * (PAD_DT / 0.12f);
            m = lead.pitch + reach + lead.vd * sine(lead.vib);
            f = mtof(m);
            lead.inc = inc = f * (1.0f / EN_SR);
            hi = fm_clampf(1.0f - (m - 74.0f) * 0.028f, 0.5f, 1.0f);   /* gentler up high */
            ia = (0.55f + 1.5f * btone) * hi * (0.25f + 0.75f * lead.bloom)
                 * (1.0f + 0.12f * sine(lead.lfo) + 0.3f * lead.vd * sine(lead.vib + 0.25f));
            ib = ia * (0.35f + 0.25f * lead.bloom) * (1.0f / FM_TWO_PI);
            ia *= 1.0f / FM_TWO_PI;
            cut = 700.0f * fm_exp2f((m - 69.0f) * (0.5f / 12.0f) + 1.4f * btone + 1.1f * lead.bloom + 0.25f * arcm
                                    - 0.7f * lead.fall + 0.4f * fm_maxf(hopen, 0.0f));
            svf_coefs(lead.c, fm_clampf(cut, 300.0f, 5200.0f), 1.2f);
        }
        /* 4 turns added: the table wants a phase that is not negative */
        x = 0.66f * sine(ph0 + 4.0f + ia * sine(ph0))                       /* 1 : 1 */
            + 0.23f * sine(ph1 + 4.0f + ib * sine(2.0f * ph1));             /* 1 : 2 */
        ph0 += inc * 0.9991f;
        if (ph0 >= 1.0f)
            ph0 -= 1.0f;
        ph1 += inc * 1.0011f;
        if (ph1 >= 1.0f)
            ph1 -= 1.0f;
        v3 = x - a1;
        v1 = lead.f1[0] * a0 + lead.f1[1] * v3;
        v2 = a1 + lead.f1[1] * a0 + lead.f1[2] * v3;
        a0 = 2.0f * v1 - a0;
        a1 = 2.0f * v2 - a1;
        y = 0.85f * x + 0.35f * v1;
        v3 = y - s1;
        v1 = lead.c[0] * s0 + lead.c[1] * v3;
        v2 = s1 + lead.c[1] * s0 + lead.c[2] * v3;
        s0 = 2.0f * v1 - s0;
        s1 = 2.0f * v2 - s1;
        if (lead.gate)                          /* aimed a little over full, so it arrives: ~120 ms */
            amp = fm_minf(amp + (1.2f - amp) * up, 1.0f);
        else
            amp -= amp * down;
        y = v2 * amp * (0.78f + 0.22f * fm_minf(lead.bloom, 1.0f)) * g;
        mixl[j] += y * 0.68f;
        mixr[j] += y * 0.74f;
        rsend[j] += y * 0.9f;
        esend[j] += y * 0.35f;
    }
    lead.ph0 = ph0;
    lead.rph = ph1;
    lead.amp = amp;
    lead.s0 = fm_flush(s0);
    lead.s1 = fm_flush(s1);
    lead.a0 = fm_flush(a0);
    lead.a1 = fm_flush(a1);
}

static void render_lead(uint32_t n)
{
    const float g = (lead.player ? fm_maxf(bell_vol, 0.4f) * 1.5f : lead_base()) * 0.34f;
    float ph0 = lead.ph0, ph1 = lead.ph1, amp = lead.amp, s0 = lead.s0, s1 = lead.s1, lp = lead.lp;
    uint32_t j;
    const int hy = tears_on();
    const float up = 1.0f / ((lead.player ? 0.035f : hy ? 0.34f : 0.22f) * EN_SR),
                down = 1.0f / ((lead.player ? 0.7f : hy ? 1.5f : 1.3f) * EN_SR);
    const float fwd = hy ? 1.35f : 1.0f, echo = hy ? 0.3f : 0.65f, wet = hy ? 0.75f : 0.9f;
    if (!lead.gate && amp < 1e-5f) {
        lead.amp = 0.0f;
        lead.sung = 0;
        return;
    }
    if (par[P_LEADVOICE] == 2) {
        render_ribbon(n);
        return;
    }
    if (par[P_LEADVOICE]) {
        render_sax(n);
        return;
    }
    for (j = 0; j < n; j++) {
        float x, v1, v2, v3;
        if (!(j & 31u)) {
            float vd, m, f, cut;
            lead.age += PAD_DT;
            {   /* the bend: eased out of the old note and into the new */
                float u = lead.bend_len > 0.0f ? fm_clampf((lead.age - lead.bend_at) / lead.bend_len, 0.0f, 1.0f) : 1.0f;
                lead.fall = lead.bend_len > 0.0f && !lead.porta ? u : 0.0f;
                lead.pitch = lead.from + (lead.note - lead.from) * u * u * (3.0f - 2.0f * u);
            }
            lead.fe += ((lead.gate ? 0.8f : 0.0f) - lead.fe) * (PAD_DT / (lead.gate ? (lead.player ? 0.14f : 0.5f) : 1.5f));
            lead.vib += 5.3f * PAD_DT;
            if (lead.vib >= 1.0f)
                lead.vib -= 1.0f;
            lead.vd += (fm_clampf((lead.age - (hy ? 0.8f : 1.2f)) * 0.7f, 0.0f, 1.0f) * ((hy ? 0.17f : 0.13f) + 0.06f * motion) - lead.vd) *
                       (PAD_DT / 0.15f);
            vd = lead.vd;
            m = lead.pitch + vd * sine(lead.vib);
            f = mtof(m);
            lead.inc = f * (1.0f / EN_SR);
            cut = 220.0f * fm_exp2f((m - 60.0f) * (0.5f / 12.0f) + -0.4f + 3.4f * btone + 1.5f * lead.fe + 0.3f * arcm - 0.7f * lead.fall + 0.8f * fm_maxf(hopen, 0.0f));
            svf_coefs(lead.c, fm_clampf(cut, 120.0f, 7000.0f), 0.8f);
        }
        x = 0.42f * (blep_saw(ph0, lead.inc * 0.998f) + blep_saw(ph1, lead.inc * 1.002f));
        ph0 += lead.inc * 0.998f;
        if (ph0 >= 1.0f)
            ph0 -= 1.0f;
        ph1 += lead.inc * 1.002f;
        if (ph1 >= 1.0f)
            ph1 -= 1.0f;
        v3 = x - s1;
        v1 = lead.c[0] * s0 + lead.c[1] * v3;
        v2 = s1 + lead.c[1] * s0 + lead.c[2] * v3;
        s0 = 2.0f * v1 - s0;
        s1 = 2.0f * v2 - s1;
        lp += 0.4f * (v2 - lp);
        amp += ((lead.gate ? 1.0f : 0.0f) - amp) * (lead.gate ? up : down);
        x = lp * amp * g * fwd;
        mixl[j] += x * 0.65f;
        mixr[j] += x * 0.75f;
        rsend[j] += x * wet;
        esend[j] += x * echo;
    }
    lead.ph0 = ph0;
    lead.ph1 = ph1;
    lead.amp = amp;
    lead.s0 = fm_flush(s0);
    lead.s1 = fm_flush(s1);
    lead.lp = fm_flush(lp);
}


static void render_boom(uint32_t n)
{
    const float g = pulse_vol * 1.4f, adec = 0.999955f, ndec = 0.99945f;   /* ~3.5 s; the skin ~0.3 s */
    uint32_t j;
    if (boom.wait < 0) {                        /* the answer */
        boom.wait += (int32_t)n;
        if (boom.wait >= 0) {
            boom.wait = 0;
            boom_fire(boom.pend);
        }
    }
    if (boom.amp < 0.0005f) {
        boom.amp = 0.0f;
        return;
    }
    for (j = 0; j < n; j++) {
        float x;
        boom.nlp += 0.025f * (white() - boom.nlp);
        x = (sine(boom.ph) + 0.35f * boom.amp * sine(boom.ph2)) * boom.amp + 2.2f * boom.nlp * boom.namp;
        x *= boom.att * g;
        mixl[j] += x * 0.7f;
        mixr[j] += x * 0.7f;
        rsend[j] += x * 0.9f;
        esend[j] += x * 0.1f;
        boom.ph += boom.inc;
        if (boom.ph >= 1.0f)
            boom.ph -= 1.0f;
        boom.ph2 += boom.inc * 1.504f;
        if (boom.ph2 >= 1.0f)
            boom.ph2 -= 1.0f;
        boom.inc += (boom.inc_end - boom.inc) * 0.0004f;
        boom.amp *= adec;
        boom.namp *= ndec;
        boom.att += (1.0f - boom.att) * 0.006f;
    }
    boom.nlp = fm_flush(boom.nlp);
}

EN_RAM static void city_run(uint32_t n, float g, float fa, float fpan, float hk, float gl)
{
    uint32_t j;
    for (j = 0; j < n; j++) {
        float nl = white(), nr = white(), v1, v2, v3, l, r, w;
        /* traffic: a low rumble and, above it, a little wet road */
        city.al += 0.019f * (nl - city.al);
        city.ar += 0.019f * (nr - city.ar);
        city.bl += 0.12f * (nl - city.bl);
        city.br += 0.12f * (nr - city.br);
        city.bl2 += 0.12f * (city.bl - city.bl2);       /* twice over: dark, no hiss */
        city.br2 += 0.12f * (city.br - city.br2);
        city.al2 += 0.035f * (city.al - city.al2);      /* and the rumble twice too: no static on top */
        city.ar2 += 0.035f * (city.ar - city.ar2);
        l = (city.al2 * 2.5f + (city.bl2 - city.al) * 0.012f) * city.swl;
        r = (city.ar2 * 2.5f + (city.br2 - city.ar) * 0.012f) * city.swr;
        /* the craft */
        v3 = nl - city.f1;
        v1 = city.fc[0] * city.f0 + city.fc[1] * v3;
        v2 = city.f1 + city.fc[1] * city.f0 + city.fc[2] * v3;
        city.f0 = 2.0f * v1 - city.f0;
        city.f1 = 2.0f * v2 - city.f1;
        city.fenv += (fa - city.fenv) * 0.002f;
        city.flp += 0.09f * (v1 - city.flp);
        w = city.flp * 0.7f * city.fenv;
        l += w * (1.0f - fpan);
        r += w * fpan;
        /* the horn: a root, its fifth a little out */
        if (city.henv > 0.0f) {
            city.henv += (hk - city.henv) * (hk > 0.0f ? 0.00006f : 0.00003f);
            if (city.henv < 0.00005f)
                city.henv = 0.00005f;
            city.hph += city.hinc;
            if (city.hph >= 1.0f)
                city.hph -= 1.0f;
            city.hph2 += city.hinc * 1.503f;
            if (city.hph2 >= 1.0f)
                city.hph2 -= 1.0f;
            w = (sine(city.hph) + 0.5f * sine(2.0f * city.hph) + 0.25f * sine(3.0f * city.hph)
                 + 0.4f * sine(city.hph2)) * 0.075f * city.henv;
            l += w * (1.0f - city.hpan);
            r += w * city.hpan;
            rsend[j] += w * g * 0.9f;
        }
        city.genv += (gl - city.genv) * 0.0015f;
        if (city.genv > 1e-4f) {
            float a, b;
            int i;
            for (i = 0; i < 4; i++) {
                city.gph[i] += city.ginc[i];
                if (city.gph[i] >= 1.0f)
                    city.gph[i] -= 1.0f;
            }
            a = (sine(city.gph[0]) * 0.012f + sine(city.gph[2]) * 0.004f) * city.genv;
            b = (sine(city.gph[1]) * 0.012f + sine(city.gph[3]) * 0.004f) * city.genv;
            l += a;
            r += b;
            rsend[j] += (a + b) * g * 1.4f;
        }
        l *= g;
        r *= g;
        mixl[j] += l;
        mixr[j] += r;
        rsend[j] += (l + r) * 0.2f;
    }
}

static void render_city(uint32_t n, float g)
{
    const float dt = (float)n * (1.0f / EN_SR);
    float fa = 0.0f, fpan = 0.5f, bell = 0.0f, hk, gl;

    city.sw_left -= dt;
    if (city.sw_left <= 0.0f) {                 /* the traffic swells, each side its own way */
        city.sw_left = 4.0f + 6.0f * frand();
        city.swl_t = 0.4f + 0.8f * frand();
        city.swr_t = 0.4f + 0.8f * frand();
    }
    city.swl += (city.swl_t - city.swl) * fm_minf(dt / 2.5f, 1.0f);
    city.swr += (city.swr_t - city.swr) * fm_minf(dt / 2.5f, 1.0f);

    if (city.flen > 0.0f) {                     /* a craft: nearer, over, away */
        float x;
        city.ft += dt;
        x = city.ft / city.flen;
        if (x >= 1.0f) {
            city.flen = 0.0f;
            city.fwait = 14.0f + 26.0f * frand();
        } else {
            bell = 4.0f * x * (1.0f - x);
            bell *= bell;
            fa = bell;
            fpan = 0.5f + city.fdir * (x - 0.5f) * 0.9f;
            svf_coefs(city.fc, 260.0f + 620.0f * bell, 0.55f);
        }
    } else if ((city.fwait -= dt) <= 0.0f) {
        city.flen = 7.0f + 6.0f * frand();
        city.ft = 0.0f;
        city.fdir = -city.fdir;
    }

    city.hwait -= dt;
    if (city.hwait <= 0.0f) {                   /* a horn, far off, on a note of the chord */
        city.hwait = 35.0f + 60.0f * frand();
        city.hinc = mtof((float)(48 + chord_pcs[irand(2) ? 0 : 2])) * (1.0f / EN_SR);
        city.hage = 0.0f;
        city.hpan = 0.2f + 0.6f * frand();
        city.henv = 0.0001f;
    }
    hk = 0.0f;
    if (city.henv > 0.0f) {
        city.hage += dt;
        hk = city.hage < 2.6f ? 1.0f : 0.0f;
        if (city.hage > 8.0f)
            city.henv = 0.0f;
    }

    if (city.glen > 0.0f) {                     /* glass: the chord's tones high up, swelling and gone */
        city.gt += dt;
        if (city.gt >= city.glen) {
            city.glen = 0.0f;
            city.gwait = 11.0f + 22.0f * frand();
        }
    } else if ((city.gwait -= dt) <= 0.0f) {
        int i;
        city.glen = 3.0f + 2.5f * frand();
        city.gt = 0.0f;
        for (i = 0; i < 4; i++)
            city.ginc[i] = mtof((float)((i < 2 ? 72 : 84) + chord_pcs[(i + irand(2)) % chord_nt]))
                           * (1.0f + 0.0022f * (float)(i - 1)) * (1.0f / EN_SR);
    }
    gl = 0.0f;
    if (city.glen > 0.0f) {
        float x = city.gt / city.glen;
        gl = 4.0f * x * (1.0f - x);
        gl *= gl;
    }

    EN_CALL(city_run)(n, g, fa, fpan, hk, gl);
    en_drum_glow[1] = fm_clampf((0.25f * city.swl + 0.6f * bell) * city_amt, 0.0f, 1.0f);
    city.al = fm_flush(city.al);
    city.ar = fm_flush(city.ar);
    city.bl = fm_flush(city.bl);
    city.br = fm_flush(city.br);
    city.bl2 = fm_flush(city.bl2);
    city.br2 = fm_flush(city.br2);
    city.al2 = fm_flush(city.al2);
    city.ar2 = fm_flush(city.ar2);
    city.flp = fm_flush(city.flp);
    city.f0 = fm_flush(city.f0);
    city.f1 = fm_flush(city.f1);
    city.fenv = fm_flush(city.fenv);
    city.genv = fm_flush(city.genv);
}

/* the click run: dead even, as in the recording, 240 ms apart */
#define CLICK_GAIN 0.55f
#define TICK_GAIN 0.029f
#define CLICK_EVERY ((int32_t)(0.2405f * EN_SR))

static const float HAZE_N[NHAZE] = {72.0f, 74.0f, 79.0f, 86.0f, 98.0f};     /* C5 D5 G5 D6 D7, moved to the key */
static const float HAZE_A[NHAZE] = {0.022f, 0.020f, 0.028f, 0.020f, 0.006f};
static const float BEEP_F[3] = {5280.0f, 3310.0f, 7370.0f};
static const float CHAT_F[4] = {372.0f, 698.0f, 784.0f, 2637.0f};

EN_RAM static void mach_run(uint32_t n, float g, float fade, float thr, float motor)
{
    uint32_t j;
    int i;
    for (j = 0; j < n; j++) {
        float nz = white(), v1, v2, v3, w, dry, am, b, cl;
        /* motor: the key's low root and what sits on it, shaken some 35 times a second */
        mach.fph += 35.5f * (1.0f / EN_SR);
        if (mach.fph >= 1.0f)
            mach.fph -= 1.0f;
        am = 0.62f + 0.38f * sine(mach.fph);
        for (i = 0; i < 3; i++) {
            mach.ph[i] += mach.inc * (i == 0 ? 1.0f : i == 1 ? 1.5f : 2.004f);
            if (mach.ph[i] >= 1.0f)
                mach.ph[i] -= 1.0f;
        }
        dry = (sine(mach.ph[0]) * 0.36f + sine(mach.ph[1]) * 0.075f + sine(mach.ph[2]) * 0.055f) * am * motor;
        /* the throb */
        v3 = nz - mach.p1;
        v1 = mach.pc[0] * mach.p0 + mach.pc[1] * v3;
        v2 = mach.p1 + mach.pc[1] * mach.p0 + mach.pc[2] * v3;
        mach.p0 = 2.0f * v1 - mach.p0;
        mach.p1 = 2.0f * v2 - mach.p1;
        dry += v1 * 0.19f * thr * fade;
        /* the haze */
        w = 0.0f;
        for (i = 0; i < NHAZE; i++) {
            mach.hph[i] += mach.hinc[i];
            if (mach.hph[i] >= 1.0f)
                mach.hph[i] -= 1.0f;
            w += sine(mach.hph[i]) * mach.ha[i] * HAZE_A[i];
        }
        w *= fade * (0.7f + 0.6f * thr);
        /* beeps: 90 ms on, a fifth of a second apart, and the top one left ringing */
        b = 0.0f;
        if (mach.nbeep > 0) {
            b = (mach.bt + 1) * 100 <= mach.blen * 43 ? 1.0f : 0.0f;
            if (++mach.bt >= mach.blen) {
                mach.bt = 0;
                mach.nbeep--;
            }
        }
        mach.benv += (b - mach.benv) * 0.012f;
        mach.bring = fm_maxf(mach.bring * 0.99996f, 0.16f * mach.benv);
        for (i = 0; i < 3; i++) {
            mach.bph[i] += BEEP_F[i] * mach.bmul * (1.0f / EN_SR);
            if (mach.bph[i] >= 1.0f)
                mach.bph[i] -= 1.0f;
        }
        b = sine(mach.bph[0]) * (mach.benv + mach.bring) * 0.11f
            + (sine(mach.bph[1]) * 0.035f + sine(mach.bph[2]) * 0.022f) * mach.benv;
        w += b;
        /* clicks */
        if (mach.nclick > 0 && --mach.cnext <= 0) {
            mach.nclick--;
            mach.cnext = CLICK_EVERY;
            mach.cage = 0;
            mach.clt = (0.9f + 0.1f * frand()) * mach.cvol;     /* how hard this one is */
        }
        if (mach.cage < 265)
            mach.cenv += (mach.clt - mach.cenv) * 0.012f;
        else
            mach.cenv *= mach.cage < 1200 ? 0.99850f : 0.9968f;
        if (mach.cage == 1750)
            mach.clobe = 0.24f * mach.clt;
        mach.clobe *= 0.9975f;
        if (mach.cage < 100000)
            mach.cage++;
        {
            float k = 0.0f, e = mach.cenv + mach.clobe;
            for (i = 0; mach.cage < 6000 && i < NCLK; i++) {       /* rung out after 6000 samples */
                v3 = nz * e - mach.k1[i];
                v1 = mach.kc[i][0] * mach.k0[i] + mach.kc[i][1] * v3;
                v2 = mach.k1[i] + mach.kc[i][1] * mach.k0[i] + mach.kc[i][2] * v3;
                mach.k0[i] = 2.0f * v1 - mach.k0[i];
                mach.k1[i] = 2.0f * v2 - mach.k1[i];
                k += v1 * CLK_K[i] * CLK_A[i];
            }
            mach.clp += 0.6f * (k - mach.clp);   /* little above the bands */
            cl = mach.clp * CLICK_GAIN;
        }
        if (mach.tleft > 0) {                   /* the ticks */
            mach.tleft--;
            if (--mach.tnext <= 0) {
                mach.tnext = (int32_t)TICK_GAP[mach.ti] * 44;
                mach.ti = mach.ti < 23 ? mach.ti + 1 : 0;
                mach.tamp = (0.55f + 0.45f * frand()) * mach.cvol;
                mach.tenv = 0.0f;
            }
        }
        mach.tenv += (mach.tamp - mach.tenv) * 0.03f;
        mach.tamp *= 0.9962f;
        {
            float k = 0.0f;
            for (i = 0; (mach.tenv > 1e-5f || mach.tamp > 1e-5f) && i < NTICK; i++) {
                v3 = nz * mach.tenv - mach.t1[i];
                v1 = mach.tc[i][0] * mach.t0[i] + mach.tc[i][1] * v3;
                v2 = mach.t1[i] + mach.tc[i][1] * mach.t0[i] + mach.tc[i][2] * v3;
                mach.t0[i] = 2.0f * v1 - mach.t0[i];
                mach.t1[i] = 2.0f * v2 - mach.t1[i];
                k += v1;
            }
            mach.tlp += 0.6f * (k - mach.tlp);
            cl += mach.tlp * TICK_GAIN;
        }
        mach.afl += 26.4f * (1.0f / EN_SR);
        if (mach.afl >= 1.0f)
            mach.afl -= 1.0f;
        if (mach.aleft > 0 || mach.aenv > 1e-4f) {      /* high air, fluttering 26 times a second */
            float on = mach.aleft > 0 ? 1.0f : 0.0f;
            if (mach.aleft > 0)
                mach.aleft--;
            mach.aenv += (on - mach.aenv) * 0.0004f;
            v3 = nz - mach.a1;
            v1 = mach.ac[0] * mach.a0 + mach.ac[1] * v3;
            v2 = mach.a1 + mach.ac[1] * mach.a0 + mach.ac[2] * v3;
            mach.a0 = 2.0f * v1 - mach.a0;
            mach.a1 = 2.0f * v2 - mach.a1;
            w += v1 * mach.aenv * (0.65f + 0.35f * sine(mach.afl)) * 0.009f;
        }
        if (mach.oleft > 0) {                   /* blips: three tones, in short uneven bits */
            mach.oleft--;
            if (--mach.ot <= 0) {
                mach.ogate = mach.ogate > 0.0f ? 0.0f : 1.0f;
                mach.ot = 1800 + (int)(frand() * 4200.0f);
            }
        } else {
            mach.ogate = 0.0f;
        }
        mach.oenv += (mach.ogate - mach.oenv) * 0.01f;
        {
            static const float BLIP_F[3] = {2040.0f, 2930.0f, 3830.0f};
            static const float BLIP_A[3] = {0.009f, 0.017f, 0.012f};
            for (i = 0; i < 3; i++) {
                mach.oph[i] += BLIP_F[i] * (1.0f / EN_SR);
                if (mach.oph[i] >= 1.0f)
                    mach.oph[i] -= 1.0f;
                if (mach.oenv > 1e-4f)
                    w += sine(mach.oph[i]) * BLIP_A[i] * mach.oenv;
            }
        }
        /* the chatter */
        b = 0.0f;
        if (mach.ct > 0) {
            mach.ct--;
            if ((mach.ct & 8191) == 0)
                mach.xamp = 0.35f + 0.65f * frand();
            b = mach.xamp;
        }
        mach.xenv += (b - mach.xenv) * 0.006f;
        b = 0.0f;
        for (i = 0; i < 4; i++) {
            mach.xph[i] += CHAT_F[i] * mach.xmul * (1.0f / EN_SR);
            if (mach.xph[i] >= 1.0f)
                mach.xph[i] -= 1.0f;
            if (mach.xenv > 1e-4f)
                b += sine(mach.xph[i]);
        }
        w += b * 0.028f * mach.xenv * (0.5f + 0.5f * am);
        /* the servo */
        mach.sph += mach.sinc;
        if (mach.sph >= 1.0f)
            mach.sph -= 1.0f;
        mach.senv += (mach.sgate - mach.senv) * 0.004f;
        if (mach.senv > 1e-4f)
            w += (sine(mach.sph) + 0.4f * sine(3.0f * mach.sph) + 0.25f * sine(5.0f * mach.sph)) * 0.075f * mach.senv
                 * (0.55f + 0.45f * sine(mach.fph));
        /* breathing */
        v3 = nz - mach.q1;
        v1 = mach.bc[0] * mach.q0 + mach.bc[1] * v3;
        v2 = mach.q1 + mach.bc[1] * mach.q0 + mach.bc[2] * v3;
        mach.q0 = 2.0f * v1 - mach.q0;
        mach.q1 = 2.0f * v2 - mach.q1;
        w += v1 * 0.34f * mach.breath * fade;
        dry *= g;
        w *= g;
        cl *= g;                                /* the clicks stay close and dry */
        mixl[j] += dry + w * 0.9f + cl * 0.95f;
        mixr[j] += dry + w * 0.75f + cl * 0.8f;
        rsend[j] += dry * 0.08f + w * 0.55f + cl * 0.18f;
    }
}

static void render_machine(uint32_t n, float g)
{
    const float dt = (float)n * (1.0f / EN_SR);
    float key = (float)((par[P_ROOT] + 4) % 12 - 6), want, fade, thr, motor;
    int i;

    if (mach.t < 0.0f) {
        if ((mach.wait -= dt) <= 0.0f) {        /* it arrives */
            static const float BM[4] = {1.0f, 0.75f, 0.5f, 1.189f};
            int first = mach.prog < 0, p = first ? 0 : irand(NPROG - 1);
            if (!first && p >= mach.prog)
                p++;                            /* not the same again */
            mach.prog = p;
            mach.t = 0.0f;
            mach.ev = 0;
            mach.nbeep = 0;
            mach.nclick = 0;
            mach.tleft = mach.aleft = mach.oleft = 0;
            mach.ti = 0;
            mach.bmul = first ? 1.0f : BM[irand(4)];
            mach.xmul = first ? 1.0f : 0.7f + 0.8f * frand();
            mach.level = first ? 1.0f : 0.55f + 0.6f * frand();     /* the motor: near or far */
            mach.len = (float)MPROG[p].len + (first ? 0.0f : 3.0f * frand());
        }
    }
    if (mach.t >= 0.0f) {
        mach.t += dt;
        while (mach.ev < NEV && MPROG[mach.prog].ev[mach.ev].what
               && mach.t >= (float)MPROG[mach.prog].ev[mach.ev].at * 0.1f) {
            const mev_t *e = &MPROG[mach.prog].ev[mach.ev++];
            int vary = mach.prog ? irand(3) - 1 : 0;
            if (e->what == 1) {                 /* beeps */
                mach.nbeep = e->n + vary > 0 ? e->n + vary : 1;
                mach.bt = 0;
                mach.blen = mach.prog ? 7000 + irand(6000) : 9300;
            } else if (e->what == 2 || e->what == 7) {      /* clicks */
                mach.nclick = e->n + 2 * vary;
                mach.cnext = 1;
                mach.cvol = e->what == 7 ? 0.42f : 1.0f;
                mach.tleft = mach.nclick * CLICK_EVERY + CLICK_EVERY / 2;
                mach.tnext = (int32_t)(0.048f * EN_SR);
            } else if (e->what == 6) {          /* air */
                mach.aleft = e->n * (int32_t)(EN_SR / 10);
            } else if (e->what == 8) {          /* blips */
                mach.oleft = e->n * (int32_t)(EN_SR / 10);
                mach.ot = 0;
            } else if (e->what == 3) {          /* chatter */
                mach.xamp = 1.0f;
                mach.ct = (int32_t)((0.4f + 0.5f * frand()) * EN_SR);
            } else if (e->what == 4) {          /* the servo steps */
                mach.sleft = (float)e->n * 0.1f;
                mach.snext = 0.0f;
            } else {                            /* breathing */
                mach.brleft = (float)e->n;
                mach.brt = 0.0f;
            }
        }
        if (mach.t > mach.len + 3.5f) {
            mach.t = -1.0f;
            mach.wait = mach_rare ? 480.0f + 240.0f * frand() : 90.0f + 110.0f * frand();   /* a rare visitor (Implants: once in about ten minutes) */
        }
    }
    want = mach.t >= 0.0f && mach.t < mach.len ? 1.0f : 0.0f;
    mach.env += (want - mach.env) * fm_minf(dt / (want > 0.0f ? 0.9f : 1.4f), 1.0f);
    if (mach.sleft > 0.0f) {                    /* the servo: held steps, a gap before each, no sliding */
        static const uint8_t STEP[6] = {0, 7, 12, 3, 10, 5};
        mach.sleft -= dt;
        if ((mach.snext -= dt) <= 0.0f) {
            mach.snext = 0.11f + 0.14f * frand();
            mach.sinc = mtof(57.0f + key + (float)STEP[irand(6)]) * (1.0f / EN_SR);
            mach.senv = 0.0f;
        }
        mach.sgate = mach.snext > 0.025f ? 1.0f : 0.0f;
    } else {
        mach.sgate = 0.0f;
    }
    if (mach.brleft > 0.0f) {
        float y;
        mach.brleft -= dt;
        mach.brt += dt;
        if (mach.brt >= 2.4f)
            mach.brt -= 2.4f;
        y = mach.brt / 2.4f;
        if (y < 0.4f) {                         /* in: short and bright; out: longer, darker */
            mach.breath = 4.0f * (y / 0.4f) * (1.0f - y / 0.4f);
            svf_coefs(mach.bc, 520.0f + 640.0f * mach.breath, 0.45f);
        } else {
            y = (y - 0.4f) / 0.6f;
            mach.breath = 2.6f * y * (1.0f - y);
            svf_coefs(mach.bc, 300.0f + 270.0f * mach.breath, 0.45f);
        }
    } else {
        mach.breath *= 0.97f;
    }
    fade = mach.env;

    mach.lump_left -= dt;
    if (mach.lump_left <= 0.0f) {               /* the motor labours in lumps */
        int up = mach.lump_t < 0.6f;
        mach.lump_t = up ? 0.8f + 0.5f * frand() : 0.18f + 0.22f * frand();
        mach.lump_left = up ? 0.5f + 0.8f * frand() : 0.35f + 0.9f * frand();
    }
    mach.lump += (mach.lump_t - mach.lump) * fm_minf(dt / 0.14f, 1.0f);
    mach.pph += 4.6f * dt;
    if (mach.pph >= 1.0f)
        mach.pph -= 1.0f;
    thr = 0.35f + 0.65f * (0.5f + 0.5f * sine(mach.pph));
    mach.hleft -= dt;
    if (mach.hleft <= 0.0f) {
        mach.hleft = 0.12f + 0.25f * frand();
        for (i = 0; i < NHAZE; i++)
            mach.hat[i] = 0.25f + 0.75f * frand();
    }
    for (i = 0; i < NHAZE; i++) {
        mach.ha[i] += (mach.hat[i] - mach.ha[i]) * fm_minf(dt / 0.1f, 1.0f);
        mach.hinc[i] = mtof(HAZE_N[i] + key) * (1.0f / EN_SR);
    }
    mach.inc = mtof(38.0f + key) * (1.0f / EN_SR);       /* D2 in D */
    motor = fade * mach.lump * mach.level;

    EN_CALL(mach_run)(n, g, fade, thr, motor);
    mach.p0 = fm_flush(mach.p0);
    mach.p1 = fm_flush(mach.p1);
    for (i = 0; i < NCLK; i++) {
        mach.k0[i] = fm_flush(mach.k0[i]);
        mach.k1[i] = fm_flush(mach.k1[i]);
    }
    mach.clobe = fm_flush(mach.clobe);
    mach.clp = fm_flush(mach.clp);
    for (i = 0; i < NTICK; i++) {
        mach.t0[i] = fm_flush(mach.t0[i]);
        mach.t1[i] = fm_flush(mach.t1[i]);
    }
    mach.tenv = fm_flush(mach.tenv);
    mach.tamp = fm_flush(mach.tamp);
    mach.tlp = fm_flush(mach.tlp);
    mach.a0 = fm_flush(mach.a0);
    mach.a1 = fm_flush(mach.a1);
    mach.aenv = fm_flush(mach.aenv);
    mach.oenv = fm_flush(mach.oenv);
    mach.env = fm_flush(mach.env);
    mach.benv = fm_flush(mach.benv);
    mach.bring = fm_flush(mach.bring);
    mach.cenv = fm_flush(mach.cenv);
    mach.xenv = fm_flush(mach.xenv);
    mach.senv = fm_flush(mach.senv);
    mach.breath = fm_flush(mach.breath);
    mach.q0 = fm_flush(mach.q0);
    mach.q1 = fm_flush(mach.q1);
}

/* ka-dang ka-dang: each bogie's two axles over a joint, two bogies close, then the length of a car */
static const float RAIL_F[3] = {623.0f, 1187.0f, 2210.0f};

EN_RAM static void train_run(uint32_t n, float g, float pan)
{
    uint32_t j;
    int i;
    for (j = 0; j < n; j++) {
        float nz = white(), v1, v2, v3, w;
        train.khit = 0.0f;
        if (--train.next <= 0) {                /* ka (0), dang (1), ka (2), dang (3), the gap */
            static const float AT[5] = {0.0f, 0.145f, 0.40f, 0.545f, 1.0f};
            int s = train.step, dang = s & 1;
            float loud = (0.75f + 0.25f * frand());
            train.khit = (dang ? 1.0f : 0.6f) * loud;
            train.thinc = (dang ? 82.0f : 118.0f) * (1.0f / EN_SR);
            train.thamp = (dang ? 1.0f : 0.5f) * loud;
            train.ramp = (dang ? 1.0f : 0.28f) * loud;
            train.next = (int32_t)((AT[s + 1] - AT[s]) * train.beat * EN_SR * (0.985f + 0.03f * frand()));
            train.step = (s + 1) % 4;
        }
        train.cenv = fm_maxf(train.cenv * 0.9955f, train.khit);          /* a few ms of grit */
        v3 = nz * train.cenv * 2.4f - train.k1;
        v1 = train.kc[0] * train.k0 + train.kc[1] * v3;
        v2 = train.k1 + train.kc[1] * train.k0 + train.kc[2] * v3;
        train.k0 = 2.0f * v1 - train.k0;
        train.k1 = 2.0f * v2 - train.k1;
        w = v1 * 0.9f;                                                     /* the clack */
        train.thph += train.thinc;
        if (train.thph >= 1.0f)
            train.thph -= 1.0f;
        w += sine(train.thph) * train.thamp * 0.55f;                     /* the thud */
        train.thamp *= 0.99935f;
        for (i = 0; i < 3; i++) {                                          /* the rail rings */
            train.rph[i] += RAIL_F[i] * (1.0f / EN_SR);
            if (train.rph[i] >= 1.0f)
                train.rph[i] -= 1.0f;
        }
        w += (sine(train.rph[0]) * 0.07f + sine(train.rph[1]) * 0.03f + sine(train.rph[2]) * 0.004f) * train.ramp;
        train.ramp *= 0.9996f;
        train.rum += 0.03f * (nz - train.rum);
        train.rum2 += 0.06f * (train.rum - train.rum2);
        w += train.rum2 * 0.85f;                                           /* the weight of it */
        train.lp += 0.28f * (w - train.lp);                                /* heard through the city air */
        w = train.lp * train.env * g;
        mixl[j] += w * (1.0f - pan);
        mixr[j] += w * pan;
        rsend[j] += w * 0.28f;
    }
}

static void render_train(uint32_t n, float g)
{
    const float dt = (float)n * (1.0f / EN_SR);
    float x, near, pan;
    if (train.t < 0.0f) {
        if ((train.wait -= dt) > 0.0f)
            return;
        train.t = 0.0f;
        train.len = 15.0f + 9.0f * frand();
        train.beat = 0.82f + 0.22f * frand();   /* seconds a car: its speed */
        train.dir = -train.dir;
        train.step = 0;
        train.next = 0;
    }
    train.t += dt;
    x = train.t / train.len;
    if (x >= 1.0f) {
        train.t = -1.0f;
        train.env = 0.0f;
        train.wait = 55.0f + 75.0f * frand();
        return;
    }
    near = 4.0f * x * (1.0f - x);
    train.env += (near * (0.35f + 0.65f * near) - train.env) * fm_minf(dt / 0.1f, 1.0f);
    pan = 0.5f + train.dir * (x - 0.5f) * 0.8f;
    svf_coefs(train.kc, 450.0f + 650.0f * near, 0.5f);          /* nearer: brighter */
    EN_CALL(train_run)(n, g, pan);
    train.cenv = fm_flush(train.cenv);
    train.rum = fm_flush(train.rum);
    train.rum2 = fm_flush(train.rum2);
    train.lp = fm_flush(train.lp);
    train.thamp = fm_flush(train.thamp);
    train.ramp = fm_flush(train.ramp);
    train.k0 = fm_flush(train.k0);
    train.k1 = fm_flush(train.k1);
    en_drum_glow[1] = fm_maxf(en_drum_glow[1], fm_clampf(train.env * city_amt, 0.0f, 1.0f));
}

static void rain_drop(void)                     /* a single drop, somewhere */
{
    float pan = frand();
    int d = sky.which = (sky.which + 1) % NDROP;
    if (hymn_on())                              /* in the hymn the drops ring on the chord's tones */
        svf_coefs(drop[d].c, mtof((float)nearest(93, chord_pcs[irand(chord_nt)], 82, 103)), 0.025f);
    else
        svf_coefs(drop[d].c, 900.0f + 2600.0f * frand(), 0.025f);
    drop[d].hit = 0.25f + 0.75f * frand() * frand();
    drop[d].gl = 1.0f - pan;
    drop[d].gr = pan;
    sky.next = 1500 + (int32_t)(frand() * 22000.0f * (1.15f - rain_amt));
    en_drum_glow[2] = rain_amt;
}

EN_RAM static void rain_run(uint32_t j, uint32_t n, float rain)
{
    int d;
    for (; j < n; j++) {
        float nl = white(), nr = white(), v1, v2, v3, l, r;
        sky.hl += 0.32f * (nl - sky.hl);        /* rain: what is left above, softened */
        sky.hr += 0.32f * (nr - sky.hr);
        sky.hl2 += 0.25f * (nl - sky.hl - sky.hl2);
        sky.hr2 += 0.25f * (nr - sky.hr - sky.hr2);
        l = sky.hl2 * 0.22f * rain;
        r = sky.hr2 * 0.22f * rain;
        for (d = 0; d < NDROP; d++) {
            v3 = drop[d].hit - drop[d].s1;
            v1 = drop[d].c[0] * drop[d].s0 + drop[d].c[1] * v3;
            v2 = drop[d].s1 + drop[d].c[1] * drop[d].s0 + drop[d].c[2] * v3;
            drop[d].s0 = 2.0f * v1 - drop[d].s0;
            drop[d].s1 = 2.0f * v2 - drop[d].s1;
            drop[d].hit = 0.0f;
            l += v1 * 1.0f * rain * drop[d].gl;
            r += v1 * 1.0f * rain * drop[d].gr;
        }
        mixl[j] += l;
        mixr[j] += r;
        rsend[j] += (l + r) * 0.35f;
    }
}

static void render_sky(uint32_t n)
{
    const float dt = (float)n * (1.0f / EN_SR);
    const float g = pulse_vol;
    float rain;
    uint32_t j;
    int d;
    sky.gate += ((en_playing ? 1.0f : 0.0f) - sky.gate) * fm_minf(dt / (en_playing ? 3.0f : 4.0f), 1.0f);
    if (!en_playing && sky.gate < 1e-4f) {
        sky.gate = 0.0f;
        return;
    }
    rain = g * rain_amt * sky.gate * (1.0f + 0.3f * arcm);
    for (j = 0; j < n;) {
        uint32_t k;
        if (sky.next <= 1) {                    /* this sample brings a drop */
            rain_drop();
            sky.next++;
        }
        k = (uint32_t)(sky.next - 1);
        if (k > n - j)
            k = n - j;
        EN_CALL(rain_run)(j, j + k, rain);
        sky.next -= (int32_t)k;
        j += k;
    }
    for (d = 0; d < NDROP; d++) {
        drop[d].s0 = fm_flush(drop[d].s0);
        drop[d].s1 = fm_flush(drop[d].s1);
    }
    en_drum_glow[1] = 0.0f;
    if (city_amt > 0.0f)
    {
        render_city(n, g * city_amt * sky.gate * 3.4f * (1.0f - 0.45f * train.env));   /* the street gives way */
        render_train(n, g * city_amt * sky.gate * 3.6f);
    }
    if (machine_amt > 0.0f) {
        render_machine(n, g * machine_amt * sky.gate * 4.5f);
        en_drum_glow[1] = fm_maxf(en_drum_glow[1], fm_clampf(mach.env * mach.lump * machine_amt, 0.0f, 1.0f));
    }
}

/* tanh from a table, for the output: within 3e-5, and no divide or exp per sample */
EN_INLINE float soft_clip(float x)
{
    float a = fm_fabsf(x) * (float)(CLIP_N / 8), r;
    int i;
    if (a >= (float)CLIP_N)
        return x > 0.0f ? 1.0f : -1.0f;
    i = (int)a;
    r = clip_t[i] + (clip_t[i + 1] - clip_t[i]) * (a - (float)i);
    return x > 0.0f ? r : -r;
}

EN_RAM static void fx_run(int32_t *out, uint32_t n, float gain, float rg, float eg)
{
    uint32_t j;
    for (j = 0; j < n; j++) {
        float wl, wr, l, r, el, er, xl, xr;
        echoes(esend[j] * eg, &el, &er, &xl, &xr);
        reverb((rsend[j] * rg + (el + er + xl + xr) * 0.35f * rev_send) * 0.8f, &wl, &wr);
        l = (mixl[j] + 0.75f * el + 0.3f * xl + 1.3f * wl) * 0.36f * gain;
        r = (mixr[j] + 0.75f * er + 0.3f * xr + 1.3f * wr) * 0.36f * gain;
        out[2 * j] = (int32_t)(soft_clip(l) * 8300000.0f);
        out[2 * j + 1] = (int32_t)(soft_clip(r) * 8300000.0f);
    }
}

#ifdef DECKARD
/* Deckard only: stems. en_stem says which voices are heard (bit 0 pad, 1 bass, 2 drone and space, 3 chimes, 4 lead, 5 boom and sky).
 * A voice that is left out still runs, with its own state and its share of the random numbers, so the music is the same in every
 * pass; only what it adds to the mix and to the sends is taken back. The room and the echo then work on what is left. */
uint32_t en_stem = 0x3Fu;
static float stem_keep[4][BLK];
static void stem_hold(uint32_t n)
{
    uint32_t j;
    for (j = 0; j < n; j++) {
        stem_keep[0][j] = mixl[j];
        stem_keep[1][j] = mixr[j];
        stem_keep[2][j] = rsend[j];
        stem_keep[3][j] = esend[j];
    }
}
static void stem_back(uint32_t n)
{
    uint32_t j;
    for (j = 0; j < n; j++) {
        mixl[j] = stem_keep[0][j];
        mixr[j] = stem_keep[1][j];
        rsend[j] = stem_keep[2][j];
        esend[j] = stem_keep[3][j];
    }
}
#define VOICE(bit, call) do { if (en_stem & (1u << (bit))) { call; } else { stem_hold(n); call; stem_back(n); } } while (0)
#else
#define VOICE(bit, call) call
#endif

static void render_chunk(int32_t *out, uint32_t n, float gain)
{
    uint32_t j;
    const float rg = rev_send * rev_in_gain * (1.0f - 0.25f * arcm), eg = echo_send;
    for (j = 0; j < n; j++)
        mixl[j] = mixr[j] = rsend[j] = esend[j] = 0.0f;
    VOICE(0, render_pad(n));
    VOICE(1, render_bass(n));
    VOICE(2, render_drone(n); render_space(n));
#ifdef DECKARD
    drone_midi();
#endif
    VOICE(3, render_bells(n));
    VOICE(4, render_lead(n));
    VOICE(5, render_boom(n); render_sky(n));
    EN_CALL(fx_run)(out, n, gain, rg, eg);
}

/* the arc: a slow tide, minutes long, between sparse (-1) and full (+1); Motion sets how far it goes */
static float arc, arc_tgt;
static uint32_t arc_left;

static void control(uint32_t n)                 /* once a chunk: the slow things */
{
    int i;
    mods_step(n);
    heads_step(n);
    hopen += ((hymn_on() ? hymn_open() : 0.0f) - hopen) * (float)n * (1.0f / ((monument_on() ? 1.6f : 3.5f) * EN_SR));
    lead_step(n);
    celesta_step(n);
    if (arc_left <= n) {
        float r = frand() * 2.0f - 1.0f;
        arc_tgt = r * (0.6f + 0.4f * frand()) + (r > 0.0f ? 0.25f : -0.25f);   /* away from the middle */
        arc_left = (uint32_t)((50.0f + 100.0f * frand()) * EN_SR);
    } else {
        arc_left -= n;
    }
    if (en_playing)
        arc += (fm_clampf(arc_tgt, -1.0f, 1.0f) - arc) * (float)n * (1.0f / (35.0f * EN_SR));
    arcm = arc * motion;
    en_arc = arcm;
    pl_decay += ((en_frozen ? 0.9995f : pl_decay_t) - pl_decay) * 0.002f;
    pl_dd2 = fm_clampf(pl_decay + 0.15f, 0.25f, 0.5f);
    rev_in_gain += ((en_frozen ? 0.0f : 1.0f) - rev_in_gain) * 0.01f;
    if (en_playing)
        bar_clock += (float)n;
    if (en_playing && !en_frozen && nsteps && !en_next_ok && drift_total > 0.0f)
        (void)next_tones();                     /* (UI) the coming chord is chosen early: the screen names it */
    en_left_s = drift_total > 0.0f ? fm_maxf(drift_left, 0.0f) * (1.0f / EN_SR) : 0.0f;
    en_lead_note = lead.gate ? lead.midi_note : 0;
    en_bass_note = bass.rest ? 0 : bass.midi_note;
    en_keys_gate = bed_on() ? 0.0f : 1.0f;              /* (UI) Grain and End Titles: no chimes (the pattern notes are not played) */
    if (space_on() && sdr[sdr_cur].lvl > 0.0f) {
        const int dpc = ((int)sdr[sdr_cur].note) % 12;
        en_drone_mask = (uint16_t)((1u << dpc) | (1u << ((dpc + 7) % 12)) | (sp[SP_UP] > 0.05f ? 1u << ((dpc + 2) % 12) : 0u));
        en_drone_lvl = sdr[sdr_cur].lvl * (0.3f + 0.7f * sp[SP_ROOT]);
    } else if (grain_on() && drone.lvl > 0.0f) {
        const int dpc = ((int)drone.note) % 12;
        en_drone_mask = (uint16_t)((1u << dpc) | (1u << ((dpc + 7) % 12)));
        en_drone_lvl = drone.lvl;
    } else {
        en_drone_mask = 0;
        en_drone_lvl = 0.0f;
    }
    if (en_playing && !en_frozen && (change_pending || next_bar) && ((sixteenth - 1u) & 15u) >= next_from) {
        if (!next_known) {
            next_new = next_tones();
            next_known = 1;
        }
        en_next_mask = next_new;
        {   /* flashes an eighth long, twice as fast in the last second, twice again in the last two sixteenths; counted from the end, to finish at rest */
            uint32_t s = (sixteenth - 1u) & 15u;
            if (s >= 14u) {                     /* the last two sixteenths: twice as fast again (thirty-seconds), the pulse says which half */
                uint32_t idx = 2u * s + (((uint32_t)pulse + 5u) % 6u >= 3u ? 1u : 0u);
                en_next_on = (uint8_t)((31u - idx) & 1u);
            } else {
                en_next_on = s >= next_fast ? (uint8_t)((15u - s) & 1u) : (uint8_t)((next_fast - 1u - s) >> 1 & 1u);
            }
        }
    } else {
        en_next_mask = 0;
        en_next_on = 0;
    }
    if (en_playing && !en_frozen && !change_pending) {
        drift_left -= (float)n;
        if (!fifth_done && drift_left < 0.5f * drift_total) {
            fifth_done = 1;                      /* halfway: the bass may lean on the fifth */
            if (!hymn_on() && frand() < (float)par[P_FIFTH] * 0.01f && chord_nt >= 3)
                bass_to(chord_pcs[2]);
        }
        if (drift_left <= 0.0f)
            change_pending = 1;
    }
    en_drift = drift_total > 0.0f ? 1.0f - fm_clampf(drift_left / drift_total, 0.0f, 1.0f) : 0.0f;
    space_step(n);
    for (i = 0; i < EN_NLOOP; i++)
        en_loop_glow[i] *= 0.985f;
    for (i = 0; i < EN_NDRUM; i++)
        en_drum_glow[i] *= 0.95f;
}

void en_render(int32_t *out, uint32_t n, uint32_t gain_q12)
{
    const float gain = (float)gain_q12 * (1.0f / 4096.0f) * 2.0f;
    drain();
    if (en_ext && ++ext_age > 100u)
        en_ext = 0;
    while (n) {
        uint32_t k = n > BLK ? BLK : n;
        int timed = en_playing && !en_ext;
        if (timed) {
            if (pulse_left <= 0.0f) {
                clock_pulse();
                pulse_left += step_len * (1.0f / 6.0f);
            }
            if ((float)k > pulse_left)
                k = (uint32_t)pulse_left + 1u;
        }
        if (k > n)
            k = n;
        if (timed)
            pulse_left -= (float)k;
        control(k);
        render_chunk(out, k, gain);
        out += 2 * k;
        n -= k;
    }
}
