/* fm1-vang1 note test: a tiny CLAP plugin that only plays notes, on three MIDI channels.
 *
 * It exists to answer one question in Bitwig before anything bigger is built: can a plugin on one
 * track send each voice on its own MIDI channel, so that other tracks take one channel each?
 * Four plugins in one file, so the host's choices can be compared:
 *   instrument / note effect  x  MIDI events / CLAP note events
 * Channel 1: a slow chord line (C3 E3 G3 B3), channel 2: a high line (C5 E5 G5 B5), channel 3: a bass note.
 * Fixed 120 bpm, independent of the host's transport. No sound, no audio input.   MPL-2.0 */
#include <clap/clap.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#define NCH 3
typedef struct { double period, len; int n; int keys[4]; } line_t;
static const line_t LINES[NCH] = {
    { 1.0, 0.9, 4, {48, 52, 55, 59} },       /* channel 1 */
    { 2.0, 1.6, 4, {72, 76, 79, 83} },       /* channel 2 */
    { 4.0, 3.5, 2, {36, 43, 36, 43} },       /* channel 3 */
};

typedef struct {
    clap_plugin_t plugin;
    const clap_host_t *host;
    int midi_dialect, is_instrument;
    double sr;
    int64_t pos;                               /* samples since the plugin was activated */
    int64_t next_on[NCH], off_at[NCH];         /* off_at < 0: no note sounding */
    int idx[NCH], key[NCH];
    int32_t note_id;
} nt_t;

#define VARIANTS 4
static const char *const FEAT_I[] = { CLAP_PLUGIN_FEATURE_INSTRUMENT, NULL };
static const char *const FEAT_N[] = { CLAP_PLUGIN_FEATURE_NOTE_EFFECT, NULL };
static const clap_plugin_descriptor_t DESC[VARIANTS] = {
    { CLAP_VERSION_INIT, "no.rontonic.fm1vang1.notetest.inst.midi", "VANG1 notetest instrument (MIDI)", "fm1-vang1", "https://github.com/rontonic/fm1-vang1", "", "", "0.1", "Plays notes on three MIDI channels (MIDI events)", FEAT_I },
    { CLAP_VERSION_INIT, "no.rontonic.fm1vang1.notetest.inst.clap", "VANG1 notetest instrument (CLAP)", "fm1-vang1", "https://github.com/rontonic/fm1-vang1", "", "", "0.1", "Plays notes on three MIDI channels (CLAP note events)", FEAT_I },
    { CLAP_VERSION_INIT, "no.rontonic.fm1vang1.notetest.fx.midi",   "VANG1 notetest note effect (MIDI)", "fm1-vang1", "https://github.com/rontonic/fm1-vang1", "", "", "0.1", "Plays notes on three MIDI channels (MIDI events)", FEAT_N },
    { CLAP_VERSION_INIT, "no.rontonic.fm1vang1.notetest.fx.clap",   "VANG1 notetest note effect (CLAP)", "fm1-vang1", "https://github.com/rontonic/fm1-vang1", "", "", "0.1", "Plays notes on three MIDI channels (CLAP note events)", FEAT_N },
};

static void nt_reset(nt_t *p)
{
    p->pos = 0; p->note_id = 0;
    for (int c = 0; c < NCH; c++) { p->next_on[c] = 0; p->off_at[c] = -1; p->idx[c] = 0; p->key[c] = 0; }
}

static void put_note(nt_t *p, const clap_output_events_t *out, uint32_t t, int on, int ch, int key, int32_t id)
{
    if (p->midi_dialect) {
        clap_event_midi_t e; memset(&e, 0, sizeof e);
        e.header.size = sizeof e; e.header.time = t; e.header.space_id = CLAP_CORE_EVENT_SPACE_ID;
        e.header.type = CLAP_EVENT_MIDI; e.header.flags = 0;
        e.port_index = 0;
        e.data[0] = (uint8_t)((on ? 0x90 : 0x80) | ch); e.data[1] = (uint8_t)key; e.data[2] = on ? 90 : 0;
        out->try_push(out, &e.header);
    } else {
        clap_event_note_t e; memset(&e, 0, sizeof e);
        e.header.size = sizeof e; e.header.time = t; e.header.space_id = CLAP_CORE_EVENT_SPACE_ID;
        e.header.type = on ? CLAP_EVENT_NOTE_ON : CLAP_EVENT_NOTE_OFF; e.header.flags = 0;
        e.note_id = id; e.port_index = 0; e.channel = (int16_t)ch; e.key = (int16_t)key; e.velocity = on ? 0.7 : 0.0;
        out->try_push(out, &e.header);
    }
}

static clap_process_status nt_process(const clap_plugin_t *pl, const clap_process_t *pr)
{
    nt_t *p = (nt_t *)pl->plugin_data;
    int64_t end = p->pos + pr->frames_count;
    for (;;) {                                  /* the earliest pending event in this block, until none is left */
        int64_t best = end; int bc = -1, bon = 0;
        for (int c = 0; c < NCH; c++) {
            if (p->off_at[c] >= 0 && p->off_at[c] < best) { best = p->off_at[c]; bc = c; bon = 0; }
            if (p->next_on[c] < best)                      { best = p->next_on[c]; bc = c; bon = 1; }
        }
        if (bc < 0) break;
        uint32_t t = (uint32_t)(best - p->pos);
        if (bon) {
            const line_t *L = &LINES[bc];
            if (p->off_at[bc] >= 0) { put_note(p, pr->out_events, t, 0, bc, p->key[bc], p->note_id - 1); p->off_at[bc] = -1; }
            p->key[bc] = L->keys[p->idx[bc] % L->n]; p->idx[bc]++;
            put_note(p, pr->out_events, t, 1, bc, p->key[bc], p->note_id++);
            p->off_at[bc] = best + (int64_t)(L->len * 0.5 * p->sr);
            p->next_on[bc] = best + (int64_t)(L->period * 0.5 * p->sr);
        } else {
            put_note(p, pr->out_events, t, 0, bc, p->key[bc], p->note_id - 1);
            p->off_at[bc] = -1;
        }
    }
    p->pos = end;
    if (pr->audio_outputs_count > 0)             /* silence */
        for (uint32_t c = 0; c < pr->audio_outputs[0].channel_count; c++)
            memset(pr->audio_outputs[0].data32[c], 0, pr->frames_count * sizeof(float));
    return CLAP_PROCESS_CONTINUE;
}

static uint32_t np_count(const clap_plugin_t *pl, bool is_input) { (void)pl; (void)is_input; return 1; }
static bool np_get(const clap_plugin_t *pl, uint32_t i, bool is_input, clap_note_port_info_t *info)
{
    nt_t *p = (nt_t *)pl->plugin_data;
    if (i != 0) return false;
    info->id = 0;
    info->supported_dialects = CLAP_NOTE_DIALECT_CLAP | CLAP_NOTE_DIALECT_MIDI;
    info->preferred_dialect = p->midi_dialect ? CLAP_NOTE_DIALECT_MIDI : CLAP_NOTE_DIALECT_CLAP;
    strcpy(info->name, is_input ? "Notes in" : "Voices");
    return true;
}
static const clap_plugin_note_ports_t NOTE_PORTS = { np_count, np_get };

static uint32_t ap_count(const clap_plugin_t *pl, bool is_input) { (void)is_input; return ((nt_t *)pl->plugin_data)->is_instrument && !is_input ? 1 : 0; }
static bool ap_get(const clap_plugin_t *pl, uint32_t i, bool is_input, clap_audio_port_info_t *info)
{
    (void)pl;
    if (i != 0 || is_input) return false;
    info->id = 0; strcpy(info->name, "Silence"); info->flags = CLAP_AUDIO_PORT_IS_MAIN;
    info->channel_count = 2; info->port_type = CLAP_PORT_STEREO; info->in_place_pair = CLAP_INVALID_ID;
    return true;
}
static const clap_plugin_audio_ports_t AUDIO_PORTS = { ap_count, ap_get };

static bool nt_init(const clap_plugin_t *pl) { (void)pl; return true; }
static void nt_destroy(const clap_plugin_t *pl) { free(pl->plugin_data); }
static bool nt_activate(const clap_plugin_t *pl, double sr, uint32_t mn, uint32_t mx) { (void)mn; (void)mx; nt_t *p = (nt_t *)pl->plugin_data; p->sr = sr; nt_reset(p); return true; }
static void nt_deactivate(const clap_plugin_t *pl) { (void)pl; }
static bool nt_start(const clap_plugin_t *pl) { (void)pl; return true; }
static void nt_stop(const clap_plugin_t *pl) { (void)pl; }
static void nt_reset_cb(const clap_plugin_t *pl) { nt_reset((nt_t *)pl->plugin_data); }
static const void *nt_ext(const clap_plugin_t *pl, const char *id)
{
    (void)pl;
    if (!strcmp(id, CLAP_EXT_NOTE_PORTS)) return &NOTE_PORTS;
    if (!strcmp(id, CLAP_EXT_AUDIO_PORTS)) return &AUDIO_PORTS;
    return NULL;
}
static void nt_main(const clap_plugin_t *pl) { (void)pl; }

static uint32_t f_count(const clap_plugin_factory_t *f) { (void)f; return VARIANTS; }
static const clap_plugin_descriptor_t *f_desc(const clap_plugin_factory_t *f, uint32_t i) { (void)f; return i < VARIANTS ? &DESC[i] : NULL; }
static const clap_plugin_t *f_create(const clap_plugin_factory_t *f, const clap_host_t *host, const char *id)
{
    (void)f;
    for (int v = 0; v < VARIANTS; v++) {
        if (strcmp(id, DESC[v].id)) continue;
        nt_t *p = (nt_t *)calloc(1, sizeof *p);
        if (!p) return NULL;
        p->host = host; p->is_instrument = (v < 2); p->midi_dialect = (v == 0 || v == 2); p->sr = 48000.0;
        p->plugin.desc = &DESC[v]; p->plugin.plugin_data = p;
        p->plugin.init = nt_init; p->plugin.destroy = nt_destroy; p->plugin.activate = nt_activate;
        p->plugin.deactivate = nt_deactivate; p->plugin.start_processing = nt_start; p->plugin.stop_processing = nt_stop;
        p->plugin.reset = nt_reset_cb; p->plugin.process = nt_process; p->plugin.get_extension = nt_ext; p->plugin.on_main_thread = nt_main;
        nt_reset(p);
        return &p->plugin;
    }
    return NULL;
}
static const clap_plugin_factory_t FACTORY = { f_count, f_desc, f_create };

static bool e_init(const char *path) { (void)path; return true; }
static void e_deinit(void) {}
static const void *e_factory(const char *id) { return !strcmp(id, CLAP_PLUGIN_FACTORY_ID) ? &FACTORY : NULL; }
CLAP_EXPORT const clap_plugin_entry_t clap_entry = { CLAP_VERSION_INIT, e_init, e_deinit, e_factory };
