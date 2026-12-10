/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The instrument on the host: the pure parts (Euclid, scales, chords, voice leading, names) and the
 * render (sound, no NaN, bounded, the loops evolve, the chord drifts, freeze holds). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "amb.h"

static int fails;
#define CHECK(c, ...)                                                                                              \
    do {                                                                                                           \
        if (!(c)) {                                                                                                \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                            \
            printf(__VA_ARGS__);                                                                                   \
            printf("\n");                                                                                          \
            fails++;                                                                                               \
        }                                                                                                          \
    } while (0)

static uint32_t midi_count, midi_pcs[4];        /* the pitch classes struck, per channel */
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    if ((st & 0xF0u) == 0x90u && d2)
        midi_pcs[st & 3u] |= 1u << (d1 % 12u);
    midi_count++;
}

static uint32_t pat(const char *s)
{
    uint32_t m = 0;
    int i;
    for (i = 0; s[i]; i++)
        if (s[i] == 'x')
            m |= 1u << i;
    return m;
}

static int popcount(uint32_t m)
{
    int c = 0;
    while (m) {
        c += (int)(m & 1u);
        m >>= 1;
    }
    return c;
}

static int32_t buf[2 * 256];
static float peak, sum2;
static int bad;
static void run(float secs)
{
    int blocks = (int)(secs * 44100.0f / 256.0f), b, j;
    for (b = 0; b < blocks; b++) {
        en_render(buf, 256, 2048);
        for (j = 0; j < 512; j++) {
            float x = (float)buf[j] / 8388608.0f;
            if (x != x)
                bad++;
            if (fabsf(x) > peak)
                peak = fabsf(x);
            sum2 += x * x;
        }
    }
}

int main(void)
{
    int pcs[4], n, i;
    char name[16];

    /* Euclid: the classic patterns */
    CHECK(en_euclid(3, 8, 0) == pat("x..x..x."), "E(3,8) %x", en_euclid(3, 8, 0));
    CHECK(en_euclid(5, 8, 0) == pat("x.xx.xx."), "E(5,8) %x", en_euclid(5, 8, 0));
    CHECK(en_euclid(4, 16, 0) == pat("x...x...x...x..."), "E(4,16)");
    CHECK(en_euclid(0, 16, 0) == 0, "E(0,16)");
    CHECK(en_euclid(7, 7, 0) == 0x7Fu, "E(7,7)");
    for (i = 0; i <= 12; i++)
        CHECK(popcount(en_euclid(i, 12, 5)) == i, "E(%d,12) has %d hits", i, popcount(en_euclid(i, 12, 5)));
    CHECK(en_euclid(1, 7, 3) == 1u << 3, "rotation");

    /* scales and chords */
    {
        int st[12];
        CHECK(en_scale(EN_MODE_POOL[MODE_DORIAN], st) == 7 && st[2] == 3 && st[6] == 10, "Dorian steps");
        CHECK(en_scale(EN_MODE_POOL[MODE_PENT_MIN], st) == 5, "pentatonic minor has 5");
        CHECK(en_scale(0, st) == 1, "the root is always in");
    }
    n = en_chord_tones(EN_MODE_POOL[MODE_IONIAN], 0, 0, pcs);
    CHECK(n == 4 && pcs[0] == 0 && pcs[1] == 4 && pcs[2] == 7 && pcs[3] == 11, "C Ionian I = Cmaj7");
    CHECK(!strcmp(en_chord_name(pcs, n, name), "CM7"), "name %s", name);
    n = en_chord_tones(EN_MODE_POOL[MODE_DORIAN], 2, 0, pcs);
    CHECK(!strcmp(en_chord_name(pcs, n, name), "Dm7"), "D Dorian i: %s", name);
    n = en_chord_tones(EN_MODE_POOL[MODE_DORIAN], 2, 3, pcs);
    CHECK(!strcmp(en_chord_name(pcs, n, name), "G7"), "D Dorian IV: %s", name);
    n = en_chord_tones(EN_MODE_POOL[MODE_PENT_MAJ], 0, 0, pcs);
    CHECK(n == 3, "pentatonic chords have three tones (%d)", n);
    n = en_chord_tones(1u | 1u << 4 | 1u << 7 | 1u << 9, 0, 0, pcs);   /* four notes: no doubled tones */
    CHECK(n == 3 && pcs[0] != pcs[1] && pcs[1] != pcs[2] && pcs[0] != pcs[2], "4-note pool: distinct");
    n = en_chord_tones(1u | 1u << 4 | 1u << 7, 0, 1, pcs);
    CHECK(n == 3, "3-note pool: all three (%d)", n);

    /* voice leading: small moves, in range, no unisons */
    {
        int from[4] = {50, 57, 62, 66}, to[4], cm7[4] = {0, 4, 7, 11}, f7[4] = {5, 9, 0, 4}, tot = 0;
        en_voice_lead(from, cm7, 4, to, 48, 77);
        for (i = 0; i < 4; i++) {
            CHECK(to[i] >= 48 && to[i] <= 77, "range %d", to[i]);
            tot += abs(to[i] - from[i]);
        }
        CHECK(tot <= 8, "Cmaj7 from D-ish: moved %d", tot);
        memcpy(from, to, sizeof from);
        en_voice_lead(from, f7, 4, to, 48, 77);
        tot = 0;
        for (i = 0; i < 4; i++)
            tot += abs(to[i] - from[i]);
        CHECK(tot <= 6, "CM7 -> FM7 moved %d", tot);
        CHECK(to[0] != to[1] && to[1] != to[2] && to[2] != to[3] && to[0] != to[3], "no unisons");
    }

    /* texts */
    {
        char t[12];
        en_param_text(P_DRIFT, 0, t);
        CHECK(!strcmp(t, "20s"), "drift 0: %s", t);
        en_param_text(P_DRIFT, 100, t);
        CHECK(!strcmp(t, "5:00"), "drift 100: %s", t);
        en_param_text(P_ETIME, 3, t);
        CHECK(!strcmp(t, "1 bar"), "etime: %s", t);
        en_param_text(P_BOCT, 1, t);
        CHECK(!strcmp(t, "+1"), "boct: %s", t);
    }

    /* the render: silent at rest, sound when growing, never NaN, bounded */
    en_init();
    run(1.0f);
    CHECK(peak == 0.0f, "silent before play (%f)", (double)peak);
    en_play(1);
    peak = sum2 = 0.0f;
    run(20.0f);
    CHECK(!bad, "NaN in the output");
    CHECK(peak > 0.05f && peak < 0.99f, "peak %f", (double)peak);
    printf("  20 s playing: peak %.3f, rms %.4f, bars %u\n", (double)peak,
           (double)sqrtf(sum2 / (20.0f * 44100.0f * 2.0f)), en_bars / 16u);
    CHECK(en_bars / 16u >= 5u, "the grid ran (%u sixteenths)", en_bars);
    run(10.0f);                                 /* (a chord change at 20 s can still hold it down) */
    CHECK(en_pad_level > 0.5f, "the pad swelled (%f)", (double)en_pad_level);

    /* the chord drifts: with Drift at its shortest, a few changes in two minutes */
    {
        int changes = 0, last = en_chord_root * 16 + en_chord[0] % 16, k;
        en_set(P_DRIFT, 0);
        for (k = 0; k < 120; k++) {
            int now;
            run(1.0f);
            now = en_chord_root * 16 + en_chord[0] % 16;
            changes += now != last;
            last = now;
        }
        CHECK(changes >= 3, "chord changes in 2 min at Drift 0: %d", changes);
        printf("  chord changes in 2 min: %d\n", changes);
    }

    /* a chord change is heard: within 2 s no sounding voice sings a note outside the new chord */
    {
        int k, i, bad_s = 0, changes = 0, last = -1;
        en_set(P_DRIFT, 0);
        for (k = 0; k < 90 * 4; k++) {
            int sig = en_chord[0] | en_chord[1] << 7 | en_chord[2] << 14 | en_chord[3] << 21;
            static int since = -1;
            run(0.25f);
            if (sig != last) {
                if (last >= 0) {
                    changes++;
                    since = 0;
                }
                last = sig;
            } else if (since >= 0 && ++since == 8) {   /* 2 s after a change */
                uint32_t pcs = 0;
                for (i = 0; i < EN_NPAD; i++)
                    pcs |= 1u << (en_chord[i] % 12);
                for (i = 0; i < EN_NPAD; i++)
                    if (en_pad_amp[i] > 0.05f && !(pcs >> (en_pad_note[i] % 12) & 1u))
                        bad_s++;
                since = -1;
            }
        }
        CHECK(changes >= 3, "chord changes in 90 s at Drift 0: %d", changes);
        CHECK(!bad_s, "%d voices still off the new chord 2 s after a change", bad_s);
    }

    /* the loops evolve: with Evolve at 100, the phrases change */
    {
        int8_t before[EN_NLOOP][EN_LOOP_MAX];
        int diff = 0, l;
        en_set(P_EVOLVE, 100);
        en_set(P_DENSITY, 80);
        memcpy(before, (const void *)en_loop_note, sizeof before);
        run(90.0f);
        for (l = 0; l < EN_NLOOP; l++)
            for (i = 0; i < EN_LOOP_MAX; i++)
                diff += before[l][i] != en_loop_note[l][i];
        CHECK(diff > 0, "the loops evolved");
        for (l = 0; l < EN_NLOOP; l++)
            for (i = EN_LOOP_LEN[l]; i < EN_LOOP_MAX; i++)
                CHECK(en_loop_note[l][i] == -1, "loop %d slot %d past its end", l, i);
    }

    /* freeze: the chord holds */
    {
        int held = en_chord[0] + 128 * en_chord[1], k;
        en_freeze(1);
        for (k = 0; k < 60; k++) {
            run(1.0f);
            CHECK(en_chord[0] + 128 * en_chord[1] == held, "the chord moved while frozen");
        }
        en_freeze(0);
    }

    /* a new key while playing (a piece, the root, the scale): within 3 s no voice still sings the old
     * chord (a voice only takes its note at its next breath otherwise, up to a minute later) */
    {
        int k, stale = 0;
        en_freeze(0);
        en_set(P_ROOT, 6);                       /* a tritone away: nothing in common to hide behind */
        en_pool(EN_MODE_POOL[MODE_LYDIAN]);
        en_regrow();
        run(3.0f);
        for (k = 0; k < EN_NPAD; k++)
            if (en_pad_amp[k] > 0.02f && en_pad_note[k] != en_chord[k]) {
                printf("  voice %d sings %d, the chord has %d (amp %.2f)\n", k, en_pad_note[k], en_chord[k],
                       (double)en_pad_amp[k]);
                stale++;
            }
        CHECK(!stale, "%d voices still in the old key after 3 s", stale);
        en_set(P_ROOT, 2);
    }

    /* a pool change: the chord's tones are in it */
    {
        uint32_t pent = EN_MODE_POOL[MODE_PENT_MIN];
        en_pool(pent);
        run(0.1f);
        for (i = 0; i < 4; i++)
            CHECK(pent >> ((en_chord[i] - 2 + 120) % 12) & 1u, "chord note %d not in the pool", en_chord[i]);
    }

    /* every setting at its extremes: still bounded */
    {
        int p;
        for (p = 0; p < P_NPARAMS; p++)
            en_set(p, en_param_info(p)->hi);
        en_set(P_MIDI, 1);
        peak = 0.0f;
        run(30.0f);
        CHECK(!bad && peak < 1.0f, "all at max: peak %f", (double)peak);
        for (p = 0; p < P_NPARAMS; p++)
            en_set(p, en_param_info(p)->lo);
        en_set(P_TEMPO, 30);
        run(10.0f);
        CHECK(!bad, "all at min: NaN");
    }

    /* Bell tone and Bell oct are heard: brighter (zero crossings) and higher with them, bells alone */
    {
        float zc[3], br[3];
        int k;
        static const int TONE[3] = {0, 100, 0}, OCT[3] = {0, 0, 2};
        for (k = 0; k < 3; k++) {
            int b2, j;
            long z = 0;
            float prev = 0.0f;
            double diff = 0.0, mag = 0.0;
            en_init();
            en_set(P_PAD, 0);
            en_set(P_BASS, 0);
            en_set(P_PULSE, 0);
            en_set(P_ECHO, 0);
            en_set(P_REVERB, 0);
            en_set(P_DENSITY, 100);
            en_set(P_BTONE, TONE[k]);
            en_set(P_BOCT, OCT[k]);
            en_play(1);
            for (b2 = 0; b2 < 20 * 44100 / 256; b2++) {
                en_render(buf, 256, 2048);
                for (j = 0; j < 256; j++) {
                    float x = (float)buf[2 * j];
                    z += (x > 0.0f) != (prev > 0.0f);
                    diff += (double)fabsf(x - prev);
                    mag += (double)fabsf(x);
                    prev = x;
                }
            }
            zc[k] = (float)z;
            br[k] = (float)(diff / (mag + 1.0));
        }
        /* brightness as the slope against the level: the lead holds most zero crossings at its pitch */
        printf("  tone 0 / 100: brightness %.4f / %.4f; oct 0 / +2: crossings %.0f / %.0f\n", (double)br[0],
               (double)br[1], (double)zc[0], (double)zc[2]);
        CHECK(br[1] > 1.4f * br[0], "Lead tone 100 not brighter: %.4f vs %.4f", (double)br[1], (double)br[0]);
        CHECK(zc[2] > 1.8f * zc[0], "Bell oct +2 not higher: %.0f vs %.0f", (double)zc[2], (double)zc[0]);
        en_init();
        en_play(1);
    }

    /* the hymn (Tears): a written form, in order and round again, with its slash basses; Root transposes it */
    {
        static const char *const FORM[17] = {"Dsus2", "Dmaj9", "Bm7/D", "Gmaj7#11/D", "Dmaj7/F#", "Gmaj9", "Asus4",
                                             "Aadd9", "Bm9", "Em9", "F#m7", "Gmaj7#11", "Asus4", "Bm7/D", "Dsus2",
                                             "D5", "Dsus2"};
        int16_t par[P_NPARAMS];
        uint16_t pool;
        int p, k, j;
        en_play(0);
        run(20.0f);                       /* from silence, whatever the voices were left doing */
        en_init();
        en_piece(4, par, &pool);
        for (p = 0; p < P_NPARAMS; p++)
            en_set(p, par[p]);
        en_pool(pool);
        en_regrow();
        en_play(1);
        run(0.5f);
        {   /* Velvet: a tone shared by two chords stays sounding through the change (A and E into Dmaj9) */
            int held = 0;
            run(8.0f);
            en_next();
            while (!strcmp(en_chord_label(), "Dsus2"))
                run(0.1f);
            run(1.0f);
            for (j = 0; j < 4; j++)
                if ((en_chord[j] == 57 || en_chord[j] == 64) && en_pad_note[j] == en_chord[j] && en_pad_amp[j] > 0.2f)
                    held++;
            CHECK(held == 2, "Velvet holds the shared tones: %d of 2", held);
            en_regrow();
            run(0.5f);
        }
        for (k = 0; k < 17; k++) {
            CHECK(!strcmp(en_chord_label(), FORM[k]), "hymn chord %d: %s, not %s", k, en_chord_label(), FORM[k]);
            if (k == 15)
                for (j = 0; j < 4; j++)
                    CHECK(en_chord[j] % 12 == 2 || en_chord[j] % 12 == 9, "D5 has only D and A: %d", en_chord[j]);
            en_next();                          /* taken at the next bar (4.6 s here) */
            run(4.7f);
        }
        {   /* the celesta (Tears' keys): it rings now and then, and Lead at 0 silences it */
            uint32_t before;
            CHECK(par[P_KEYS] == 3, "Tears has the celesta: %d", par[P_KEYS]);
            before = midi_count;
            run(30.0f);
            CHECK(midi_count > before, "nothing played in 30 s");
        }
        en_set(P_ROOT, 4);
        run(0.5f);
        en_regrow();
        run(0.5f);
        CHECK(!strcmp(en_chord_label(), "Esus2"), "hymn in E: %s", en_chord_label());
        en_set(P_STYLE, 0);
        en_next();
        run(6.0f);
        CHECK(!*en_chord_label(), "no written chord without the hymn: %s", en_chord_label());
        en_init();
        en_play(1);
    }

    /* the monument (Los Angeles): seven minor chords round, the bass never leaving D, and bells and lead only
     * on what may sound over each */
    {
        static const char *const FORM[8] = {"Dm", "Bb/D", "Gm/D", "Dm", "Dm7", "Bb/D", "Gm/D", "Dm"};
#define PC(a) (1u << (a))
#define DMI (PC(2) | PC(5) | PC(7) | PC(9) | PC(0))
#define BBM (PC(10) | PC(0) | PC(2) | PC(5) | PC(7))
#define GMI (PC(7) | PC(10) | PC(0) | PC(2) | PC(5))
        static const uint16_t SING[8] = {DMI, BBM, GMI, DMI, DMI, BBM, GMI, DMI};
        int16_t par[P_NPARAMS];
        uint16_t pool;
        int p, k, j;
        uint32_t heard = 0;
        en_init();
        en_piece(0, par, &pool);
        for (p = 0; p < P_NPARAMS; p++)
            en_set(p, par[p]);
        en_set(P_DENSITY, 100);
        en_pool(pool);
        en_regrow();
        en_play(1);
        run(0.5f);
        peak = 0.0f;
        for (k = 0; k < 8; k++) {
            CHECK(!strcmp(en_chord_label(), FORM[k]), "monument chord %d: %s, not %s", k, en_chord_label(), FORM[k]);
            midi_pcs[1] = midi_pcs[2] = midi_pcs[3] = 0;
            run(9.0f);
            heard |= midi_pcs[1] | midi_pcs[3];
            CHECK(!((midi_pcs[1] | midi_pcs[3]) & ~(uint32_t)SING[k]), "monument chord %d: bells %x lead %x outside %x",
                  k, midi_pcs[1], midi_pcs[3], SING[k]);
            CHECK(!(midi_pcs[2] & ~PC(2)), "monument: the bass left D: %x", midi_pcs[2]);
            for (j = 0; j < 4; j++)
                CHECK(en_pad_amp[j] > 0.1f, "monument chord %d: pad voice %d silent", k, j);
            en_next();
            while (!strcmp(en_chord_label(), FORM[k]))
                run(0.1f);
            run(0.2f);
        }
#undef PC
#undef DMI
#undef BBM
#undef GMI
        CHECK(heard, "no bells or lead heard");
        printf("  monument peak %.3f\n", (double)peak);
        CHECK(peak < 0.99f, "monument clips: %f", (double)peak);
        en_init();
        en_play(1);
    }

    /* Grain: written chords of whole bars, only the tones D E F G A B C, the bass on D and A, at any tempo */
    {
        static const char *const FORM[8] = {"Dm7", "Am7", "Fmaj7/D", "Am9", "Dsus2", "Em7/A", "Gsus2/D", "Cmaj7/A"};
#define PC(a) (1u << (a))
#define CMAJ (PC(0) | PC(2) | PC(4) | PC(5) | PC(7) | PC(9) | PC(11))
        int16_t par[P_NPARAMS];
        uint16_t pool;
        int p, k = 0, steps, tempo, bad_len = 0, changes = 0;
        uint32_t last = 0, heard = 0;
        char was[16];
        en_init();
        en_piece(6, par, &pool);
        for (p = 0; p < P_NPARAMS; p++)
            en_set(p, par[p]);
        en_set(P_DENSITY, 100);
        en_set(P_BELLS, 100);
        en_pool(pool);
        en_regrow();
        en_play(1);
        run(0.1f);
        for (tempo = 72; tempo <= 120; tempo += 48) {
            en_set(P_TEMPO, tempo);
            midi_pcs[0] = midi_pcs[1] = midi_pcs[2] = midi_pcs[3] = 0;
            snprintf(was, sizeof was, "%s", en_chord_label());
            last = 0;
            for (steps = 0; steps < 40000 && changes < 18; steps++) {
                run(0.006f);
                if (strcmp(was, en_chord_label())) {
                    CHECK(!strcmp(en_chord_label(), FORM[k = (k + 1) % 8]), "grain chord %s, not %s", en_chord_label(), FORM[k]);
                    if (last && en_bars - last != 48u && en_bars - last != 47u && en_bars - last != 49u) {
                        bad_len++;
                        printf("  grain chord %s after %u sixteenths at %d\n", was, (unsigned)(en_bars - last), tempo);
                    }
                    last = en_bars;
                    changes++;
                    snprintf(was, sizeof was, "%s", en_chord_label());
                }
            }
            CHECK(!(midi_pcs[0] & ~CMAJ) && !(midi_pcs[1] & ~CMAJ) && !(midi_pcs[3] & ~CMAJ),
                  "grain: tones outside D E F G A B C (pad %x bells %x lead %x)", midi_pcs[0], midi_pcs[1], midi_pcs[3]);
            CHECK(!(midi_pcs[2] & ~(PC(2) | PC(9))) && (midi_pcs[2] & PC(2)) && (midi_pcs[2] & PC(9)), "grain: the bass is not D and A: %x", midi_pcs[2]);
            heard |= midi_pcs[1] | midi_pcs[3];
            changes = 0;
        }
        CHECK(!bad_len, "grain chords not three bars: %d", bad_len);
        CHECK(heard, "grain: no bells or lead heard");
        for (p = 0; p < 4; p++)
            CHECK(en_pad_amp[p] > 0.05f, "grain: pad voice %d silent", p);
        en_set(P_MODE, MODE_AEOLIAN);
        en_next();
        run(6.0f);
        CHECK(!*en_chord_label(), "no written chord outside Dorian: %s", en_chord_label());
#undef PC
#undef CMAJ
        en_init();
    }

    /* End Titles: Dm(add9) and Bbmaj7 by turns, sixteen bars each, the bass on D and Bb, the melody on F E A */
    {
#define PC(a) (1u << (a))
        int16_t par[P_NPARAMS];
        uint16_t pool;
        int p, steps, tempo, bad_len = 0, bad_name = 0, changes = 0;
        uint32_t last = 0, heard = 0;
        char was[16];
        en_init();
        en_piece(7, par, &pool);
        for (p = 0; p < P_NPARAMS; p++)
            en_set(p, par[p]);
        en_set(P_DENSITY, 100);
        en_pool(pool);
        en_regrow();
        en_play(1);
        run(0.1f);
        CHECK(!strcmp(en_chord_label(), "Dm(add9)"), "space starts on %s", en_chord_label());
        for (tempo = 64; tempo <= 120; tempo += 56) {
            en_set(P_TEMPO, tempo);
            midi_pcs[0] = midi_pcs[1] = midi_pcs[2] = midi_pcs[3] = 0;
            snprintf(was, sizeof was, "%s", en_chord_label());
            last = 0;
            for (steps = 0; steps < 20000 && changes < 8; steps++) {
                run(0.05f);
                if (strcmp(was, en_chord_label())) {
                    bad_name += strcmp(en_chord_label(), !strcmp(was, "Dm(add9)") ? "Bbmaj7" : "Dm(add9)") != 0;
                    if (last && (en_bars - last + 1u) % 256u > 2u) {   /* (the form ends on Dm and begins on it: 32 bars there) */
                        bad_len++;
                        printf("  space chord %s after %u sixteenths at %d\n", was, (unsigned)(en_bars - last), tempo);
                    }
                    last = en_bars;
                    changes++;
                    snprintf(was, sizeof was, "%s", en_chord_label());
                }
            }
            CHECK(changes == 8, "space: %d changes at %d", changes, tempo);
            CHECK(!(midi_pcs[0] & ~(PC(2) | PC(4) | PC(5) | PC(9) | PC(10))), "space: the pad outside its chords: %x", midi_pcs[0]);
            CHECK(!(midi_pcs[2] & ~(PC(2) | PC(10))) && (midi_pcs[2] & PC(2)) && (midi_pcs[2] & PC(10)), "space: the bass is not D and Bb: %x", midi_pcs[2]);
            CHECK(!((midi_pcs[1] | midi_pcs[3]) & ~(PC(4) | PC(5) | PC(9))), "space: bells or lead off F E A: %x %x", midi_pcs[1], midi_pcs[3]);
            heard |= midi_pcs[3];
            changes = 0;
        }
        CHECK(!bad_name, "space: the chords do not take turns: %d", bad_name);
        CHECK(!bad_len, "space chords not sixteen bars: %d", bad_len);
        CHECK(heard, "space: no melody heard");
        en_set(P_MODE, MODE_IONIAN);
        en_next();
        run(6.0f);
        CHECK(!*en_chord_label(), "no written chord outside D minor: %s", en_chord_label());
#undef PC
        en_init();
        en_play(1);
    }

    /* the preview: just before a change, the tones the coming chord has and this one has not */
    {
        static const int WHICH[6] = {0, 1, 2, 3, 4, 6};     /* a written form, three generated, the hymn, Grain */
        int w, shown = 0, wrong = 0, early = 0, late = 0, silent = 0, quick = 0, pace = 0;
        for (w = 0; w < 6; w++) {
            int16_t par[P_NPARAMS];
            uint16_t pool, mask = 0, was = 0;
            uint32_t from = 0, flip = 0;
            int p, j, changes = 0, step, root, lit = -1;
            char label[32];
            en_play(0);
            run(20.0f);
            en_init();
            en_piece(WHICH[w], par, &pool);
            for (p = 0; p < P_NPARAMS; p++)
                en_set(p, par[p]);
            en_set(P_DRIFT, 0);
            en_pool(pool);
            en_regrow();
            en_play(1);
            run(0.3f);
            snprintf(label, sizeof label, "%s", en_chord_label());
            root = en_chord_root;
            for (step = 0; step < 4000 && changes < 5; step++) {
                run(0.05f);
                if (strcmp(label, en_chord_label()) || root != en_chord_root) {   /* the chord moved */
                    uint16_t now = 0;
                    uint32_t bars = en_bars - from;
                    for (j = 0; j < 4; j++)
                        now |= (uint16_t)(1u << en_chord[j] % 12);
                    run(0.05f);
                    if (mask) {
                        shown++;
                        wrong += (mask & ~en_key_mask) != 0;     /* they sound as pressed now */
                        if (WHICH[w] != 0 && WHICH[w] != 4 && WHICH[w] != 6)      /* generated: exactly the pad's new tones */
                            wrong += (now & ~was) != mask;
                        early += (float)bars * 15.0f / (float)par[P_TEMPO] > 3.0f;     /* s: about 2.5 */
                        late += (float)bars * 15.0f / (float)par[P_TEMPO] < 1.9f;
                    } else {
                        silent++;
                    }
                    snprintf(label, sizeof label, "%s", en_chord_label());
                    root = en_chord_root;
                    mask = 0;
                    changes++;
                    continue;
                }
                if (en_next_mask && !mask) {
                    mask = en_next_mask;
                    from = en_bars;
                    was = 0;
                    for (j = 0; j < 4; j++)
                        was |= (uint16_t)(1u << en_chord[j] % 12);
                } else if (en_next_mask) {
                    wrong += en_next_mask != mask;               /* the same tones all the bar */
                }
                if (!en_next_mask) {
                    lit = -1;
                    flip = 0;
                } else if (lit != en_next_on) {                  /* the blink: how long since it last turned */
                    float left = (float)(16u - ((en_bars - 1u) & 15u)) * 15.0f / (float)par[P_TEMPO];   /* s */
                    if (flip && en_bars - flip <= 1u)         /* (a sixteenth, or the last two sixteenths' thirty-seconds) */
                        quick++, pace += left > 1.3f;            /* quick only near the end */
                    else if (flip)
                        pace += left < 0.7f;                     /* and never slow at the very end */
                    flip = lit < 0 ? 0 : en_bars;
                    lit = en_next_on;
                }
            }
            CHECK(changes == 5, "preview: piece %d moved %d times", WHICH[w], changes);
        }
        printf("  preview: shown before %d changes, nothing new before %d\n", shown, silent);
        CHECK(shown >= 15, "preview shown before only %d changes", shown);
        CHECK(!wrong, "preview: %d wrong", wrong);
        CHECK(quick >= 2 * shown && !pace, "preview pace: %d quick turns, %d out of place", quick, pace);
        printf("  preview: %d quick turns in the last second of %d warnings\n", quick, shown);
        CHECK(!early && !late, "preview: %d too early, %d too late", early, late);
        {   /* EDIT: at once; frozen: nothing */
            int k;
            for (k = 0; k < 400 && en_next_mask; k++)
                run(0.05f);
            en_freeze(1);
            en_next();
            run(8.0f);
            CHECK(!en_next_mask, "preview while frozen");
            en_freeze(0);
            en_play(1);
        }
    }

    /* stop: the tails die away */
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, en_param_info(i)->def);
    en_play(0);
    run(40.0f);
    peak = 0.0f;
    run(1.0f);
    CHECK(peak < 0.01f, "quiet after stopping (%f)", (double)peak);
    CHECK(midi_count > 50u, "MIDI out (%u)", midi_count);

    printf(fails ? "amb: %d FAILED\n" : "amb: ok\n", fails);
    return fails != 0;
}
