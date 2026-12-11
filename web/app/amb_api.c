/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The engine for the web app: dsp/amb.c alone, the same code the FM-1 runs, behind a few exports.
 * One instance runs in the AudioWorklet (en_render); another on the page answers the pure questions
 * (parameter names and texts, chord names, the pieces' recipes). No device, no panel, no screen.
 *
 *   web/app/build.sh  ->  build/app/amb.wasm */
#include <stdint.h>
#include "amb.h"

#define API __attribute__((used, visibility("default")))

#ifdef DECKARD
/* The engine's MIDI out (the MIDI parameter): kept as three bytes a message until the page has read them.
 * Channels: 1 pad, 2 chimes and celesta, 3 bass, 4 lead, 10 the boom; also clock, start and stop. */
#define MQ 512
static uint8_t mq[MQ * 3];
static int mqn;
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    if (mqn >= MQ)
        return;
    mq[mqn * 3] = (uint8_t)st;
    mq[mqn * 3 + 1] = (uint8_t)d1;
    mq[mqn * 3 + 2] = (uint8_t)d2;
    mqn++;
}
API int app_midi_n(void) { return mqn; }
API uint8_t *app_midi_buf(void) { return mq; }
API void app_midi_clear(void) { mqn = 0; }
#else
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    (void)st;
    (void)d1;
    (void)d2;
}
#endif

/* ---- control */
API void app_init(void) { en_init(); }
#ifdef DECKARD
/* Controllers beside the notes (only with the MIDI parameter on): what a synth in a DAW cannot work out from notes alone.
 * About 20 times a second, and only when a value moved. Channel 1 pad, 2 chimes, 3 bass, 4 lead (0-based here).
 *   CC11 expression: the pad's loudness (ch 1) and the bass's (ch 3), as the engine breathes it
 *   CC1  modulation: the arc of the piece, 0..127 around the middle (ch 1, 2, 3, 4)
 *   CC74 brightness: the Bright parameter (ch 1) and the Bells tone (ch 2) */
static int pv[64];
static int cc_acc;
static int16_t cc_last[8];
static const uint8_t CC_CH[8] = {0, 0, 0, 1, 1, 2, 2, 3};
static const uint8_t CC_NO[8] = {11, 1, 74, 1, 74, 11, 1, 1};
static int cc_value(int k)
{
    float v = 0.0f;
    switch (k) {
    case 0: v = en_pad_level; break;
    case 5: v = en_bass_level; break;
    case 2: v = (float)pv[P_BRIGHT] * 0.01f; break;
    case 4: v = (float)pv[P_BTONE] * 0.01f; break;
    default: v = (en_arc + 1.0f) * 0.5f; break;
    }
    if (v < 0.0f)
        v = 0.0f;
    if (v > 1.0f)
        v = 1.0f;
    return (int)(v * 127.0f + 0.5f);
}
static void cc_tick(void)
{
    int k;
    for (k = 0; k < 8; k++) {
        int v = cc_value(k);
        if (v != cc_last[k]) {
            cc_last[k] = (int16_t)v;
            en_midi_out(0xB0u | CC_CH[k], CC_NO[k], (uint32_t)v);
        }
    }
}
API void app_set(int p, int v)
{
    int k;
    if (p >= 0 && p < 64)
        pv[p] = v;
    if (p == P_MIDI && v)
        for (k = 0; k < 8; k++)
            cc_last[k] = -1;                       /* send them all again when MIDI is switched on */
    en_set(p, v);
}
#else
API void app_set(int p, int v) { en_set(p, v); }
#endif
API void app_pool(int pool) { en_pool((uint32_t)pool); }
#ifdef DECKARD
extern uint32_t en_stem;
API void app_stem(unsigned mask) { en_stem = mask; }
#endif
API void app_play(int on) { en_play(on); }
API void app_next(void) { en_next(); }
API void app_freeze(int on) { en_freeze(on); }
API void app_seed(int s) { en_seed((uint32_t)s); }
API void app_regrow(void) { en_regrow(); }
API void app_panic(void) { en_panic(); }
API void app_key(int note, int on) { en_key(note, on); }
API void app_key_free(int f) { en_key_free(f); }
API void app_key_fall(void) { en_key_fall(); }

/* ---- audio: n (<= 1024) frames into out_l / out_r, float */
static int32_t buf[2 * 1024];
static float out_l[1024], out_r[1024];
API float *app_out_l(void) { return out_l; }
API float *app_out_r(void) { return out_r; }
API void app_render(int n, int gain_q12)
{
    int i;
    if (n > 1024)
        n = 1024;
    en_render(buf, (uint32_t)n, (uint32_t)gain_q12);
#ifdef DECKARD
    cc_acc += n;
    if (cc_acc >= 2205) {                          /* 50 ms */
        cc_acc -= 2205;
        if (pv[P_MIDI])
            cc_tick();
    }
#endif
    for (i = 0; i < n; i++) {
        out_l[i] = (float)buf[2 * i] * (1.0f / 8388608.0f);
        out_r[i] = (float)buf[2 * i + 1] * (1.0f / 8388608.0f);
    }
}

/* ---- what the screen draws: one flat array (layout in app.js, STATE) */
#define ST_KEY (32 + EN_NLOOP * EN_LOOP_MAX)        /* the keys: note, mask, state */
#define ST_FORM (ST_KEY + 3)                       /* the written chord (en_form) */
#define ST_X (ST_KEY + 6)                         /* the coming chord, the time left, who sings what */
#define ST_N (ST_X + 17)
static float st[ST_N];
API float *app_state(void)
{
    int i, l;
    st[0] = en_playing;
    st[1] = en_frozen;
    st[2] = en_chord_root;
    st[3] = en_chord_n;
    for (i = 0; i < EN_NPAD; i++) {
        st[4 + i] = en_chord[i];
        st[8 + i] = en_pad_amp[i];
    }
    st[12] = en_drift;
    st[13] = en_pad_level;
    st[14] = en_bass_level;
    st[15] = en_arc;
    st[16] = (float)en_bars;
    for (l = 0; l < EN_NLOOP; l++) {
        st[17 + l] = en_loop_pos[l];
        st[21 + l] = en_loop_glow[l];
    }
    for (i = 0; i < EN_NDRUM; i++) {
        st[25 + i] = en_drum_pos[i];
        st[28 + i] = en_drum_glow[i];
    }
    st[31] = en_pulse_rest;
    for (l = 0; l < EN_NLOOP; l++)
        for (i = 0; i < EN_LOOP_MAX; i++)
            st[32 + l * EN_LOOP_MAX + i] = en_loop_note[l][i];
    st[ST_KEY] = en_key_note;
    st[ST_KEY + 1] = en_key_mask;
    st[ST_KEY + 2] = en_key_state;
    st[ST_FORM] = en_form;
    st[ST_KEY + 4] = en_next_mask;
    st[ST_KEY + 5] = en_next_on;
    st[ST_X] = en_next_ok;
    st[ST_X + 1] = en_next_form;
    for (i = 0; i < 5; i++)
        st[ST_X + 2 + i] = en_next_pc[i];
    st[ST_X + 7] = en_next_n;
    st[ST_X + 8] = en_left_s;
    st[ST_X + 9] = en_lead_note;
    st[ST_X + 10] = en_bass_note;
    st[ST_X + 11] = en_drone_mask;
    st[ST_X + 12] = en_drone_lvl;
    st[ST_X + 13] = en_next_all;
    st[ST_X + 14] = en_keys_gate;
    st[ST_X + 15] = en_cel_note;
    st[ST_X + 16] = en_cel_count;
    return st;
}
API int app_state_len(void) { return ST_N; }
API int app_drum_pat(int d) { return (int)en_drum_pat[d % EN_NDRUM]; }

/* ---- the pure parts, for the page */
static char text[32];
API int app_nparams(void) { return P_NPARAMS; }
API const char *app_param_name(int p) { return en_param_info(p)->name; }
API int app_param_lo(int p) { return en_param_info(p)->lo; }
API int app_param_hi(int p) { return en_param_info(p)->hi; }
API int app_param_def(int p) { return en_param_info(p)->def; }
API const char *app_param_text(int p, int v)
{
    en_param_text(p, v, text);
    return text;
}
API const char *app_chord_name(int root, int a, int b, int c, int d, int form)
{
    int pcs[5] = {root % 12, a % 12, b % 12, c % 12, d % 12};
    if (form)                                   /* the hymn's written chord */
        return en_form_name(form / 16 - 1, form % 16, text);
    return en_chord_name(pcs, 5, text);
}
API int app_npieces(void) { return EN_NPIECES; }
API const char *app_piece_name(int i) { return en_piece_name(i); }
static int16_t rpar[P_NPARAMS];
static uint16_t rpool;
API int app_piece_par(int i, int p)
{
    en_piece(i, rpar, &rpool);
    return rpar[p % P_NPARAMS];
}
API int app_piece_pool(int i)
{
    en_piece(i, rpar, &rpool);
    return rpool;
}
API int app_mode_pool(int m) { return EN_MODE_POOL[(unsigned)m < EN_NMODES ? m : 0]; }
API int app_nmodes(void) { return EN_NMODES; }
API const char *app_note_name(int n) { return EN_NOTE_NAME[((n % 12) + 12) % 12]; }
API int app_loop_len(int l) { return EN_LOOP_LEN[l % EN_NLOOP]; }
API int app_drum_n(int d) { return EN_DRUM_N[d % EN_NDRUM]; }
