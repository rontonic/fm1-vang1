/* A bare-bones host: loads the .clap, creates every plugin in it, runs a few seconds and prints what comes out.
 * Not a replacement for Bitwig; it only proves the plugin's own logic and the CLAP calls. */
#include <clap/clap.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int nev; static char lines[4096][64]; static int ids_on[16];
static bool push(const clap_output_events_t *l, const clap_event_header_t *h)
{
    (void)l; if (nev >= 4096) return false;
    if (h->type == CLAP_EVENT_MIDI) { const clap_event_midi_t *m = (const clap_event_midi_t *)h; snprintf(lines[nev++], 64, "t+%-5u MIDI %02X %3d %3d", h->time, m->data[0], m->data[1], m->data[2]); }
    else { const clap_event_note_t *n = (const clap_event_note_t *)h; snprintf(lines[nev++], 64, "t+%-5u CLAP %s ch%d key %3d id %d", h->time, h->type == CLAP_EVENT_NOTE_ON ? "on " : "off", n->channel, n->key, n->note_id); }
    (void)ids_on; return true;
}
static uint32_t isize(const clap_input_events_t *l) { (void)l; return 0; }
static const clap_event_header_t *iget(const clap_input_events_t *l, uint32_t i) { (void)l; (void)i; return NULL; }
static const void *hext(const clap_host_t *h, const char *id) { (void)h; (void)id; return NULL; }
static void hnop(const clap_host_t *h) { (void)h; }

int main(int argc, char **argv)
{
    if (argc < 2) return 2;
    void *lib = dlopen(argv[1], RTLD_NOW); if (!lib) { puts(dlerror()); return 1; }
    const clap_plugin_entry_t *en = dlsym(lib, "clap_entry"); if (!en) { puts("no clap_entry"); return 1; }
    if (!en->init(argv[1])) return 1;
    const clap_plugin_factory_t *f = en->get_factory(CLAP_PLUGIN_FACTORY_ID);
    clap_host_t host = { CLAP_VERSION_INIT, NULL, "hosttest", "x", "", "0", hext, hnop, hnop, hnop };
    int bad = 0;
    for (uint32_t i = 0; i < f->get_plugin_count(f); i++) {
        const clap_plugin_descriptor_t *d = f->get_plugin_descriptor(f, i);
        printf("== %s (%s)\n", d->name, d->id);
        const clap_plugin_t *p = f->create_plugin(f, &host, d->id);
        if (!p || !p->init(p)) { puts("create/init failed"); bad++; continue; }
        const clap_plugin_note_ports_t *np = p->get_extension(p, CLAP_EXT_NOTE_PORTS);
        const clap_plugin_audio_ports_t *ap = p->get_extension(p, CLAP_EXT_AUDIO_PORTS);
        clap_note_port_info_t ni; np->get(p, 0, false, &ni);
        printf("note out: %s, dialects %u, preferred %u; audio out ports: %u\n", ni.name, ni.supported_dialects, ni.preferred_dialect, ap->count(p, false));
        p->activate(p, 48000.0, 32, 512); p->start_processing(p);
        float L[512], R[512]; float *ch[2] = { L, R };
        clap_audio_buffer_t ob = { .data32 = ch, .data64 = NULL, .channel_count = 2, .latency = 0, .constant_mask = 0 };
        clap_input_events_t in = { NULL, isize, iget }; clap_output_events_t out = { NULL, push };
        nev = 0;
        for (int blk = 0; blk < 48000 * 6 / 480; blk++) {        /* six seconds in blocks of 480 */
            clap_process_t pr; memset(&pr, 0, sizeof pr);
            pr.steady_time = (int64_t)blk * 480; pr.frames_count = 480; pr.audio_outputs = ap->count(p, false) ? &ob : NULL;
            pr.audio_outputs_count = ap->count(p, false); pr.in_events = &in; pr.out_events = &out;
            if (p->process(p, &pr) == CLAP_PROCESS_ERROR) { puts("process error"); bad++; break; }
            if (nev && blk < 2000) { for (int k = 0; k < nev; k++) printf("  blk %3d %s\n", blk, lines[k]); nev = 0; }
        }
        p->stop_processing(p); p->deactivate(p); p->destroy(p);
    }
    en->deinit();
    return bad;
}
