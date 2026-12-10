/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* AMB-1 project: one flash object (OBJ_PROJ). A project of another format, or none, gives the
 * defaults. Part of the unity build, after app.h.
 *
 * The pieces (their recipes are the engine's, en_piece): each keeps its own settings as you leave it;
 * Tune and MIDI out are global. */
project_t proj;

const char *piece_name(int i) { return en_piece_name(i); }

static int global_par(int p) { return p == P_TUNE || p == P_MIDI; }

static void recipe(int i, slot_t *s) { en_piece(i, s->par, &s->pool); }

static void take(const slot_t *s)                /* a piece's settings into play, the globals kept */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        if (!global_par(p))
            proj.par[p] = s->par[p];
    proj.pool = s->pool;
}

static void keep(void)                           /* the piece playing, into its slot */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        proj.slot[proj.piece].par[p] = proj.par[p];
    proj.slot[proj.piece].pool = proj.pool;
}

void project_defaults(void)
{
    int i;
    memset(&proj, 0, sizeof proj);
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    for (i = 0; i < NPIECES; i++)
        recipe(i, &proj.slot[i]);
    for (i = 0; i < P_NPARAMS; i++)
        proj.par[i] = en_param_info(i)->def;
    take(&proj.slot[0]);
    proj.leds = 1;
}

static int pool_ok(uint32_t p)                   /* the root and at least two more notes */
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return (p & 1u) && !(p >> 12) && n >= 3;
}

static int pars_ok(const int16_t *par)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++) {
        const en_param_t *p = en_param_info(i);
        if (par[i] < p->lo || par[i] > p->hi)
            return 0;
    }
    return 1;
}

static int project_valid(void)                  /* an older format: the recipes again */
{
    int i;
    if (proj.magic != PROJ_MAGIC || !pool_ok(proj.pool) || !pars_ok(proj.par))
        return 0;
    if (proj.format != PROJ_FORMAT || proj.piece >= NPIECES || proj.keysfree > 1u || proj.quiet_next > 1u)
        return 0;
    for (i = 0; i < NPIECES; i++)
        if (!pool_ok(proj.slot[i].pool) || !pars_ok(proj.slot[i].par))
            return 0;
    return 1;
}

/* format 3 (0.9 before the layer pages): 23 settings a piece. Carried over: each piece's own, the
 * new ones from its recipe */
/* up to format 13 there were eight scenes: Los Angeles, Off-World, Pyramid, Neon, Implants, Replicant, Tears, Orion.
 * Pyramid has gone since, and Replicant (format 17), and Neon is called Replicant now */
#define OLD_NPIECES 8
#define GRAIN_PIECE 6                    /* new in format 15: from its recipe */
#define SPACE_PIECE 7                    /* End Titles, new in format 16: from its recipe */
#define OLD_PYRAMID 2
#define OLD_REPLICANT 5
static int old_of(int i)                         /* where scene i was kept (Grain and End Titles: nowhere; 0) */
{
    static const int8_t OF[NPIECES] = {0, 1, 3, 4, 6, 7, 0, 0};
    return OF[(unsigned)i < NPIECES ? i : 0];
}
static int new_of(int o)                         /* the scene at the old place o; a gone one, or none: Los Angeles */
{
    static const int8_t TO[OLD_NPIECES] = {0, 1, 0, 2, 3, 0, 4, 5};
    return (unsigned)o < OLD_NPIECES ? TO[o] : 0;
}
static int gone(int o) { return o == OLD_PYRAMID || o == OLD_REPLICANT; }

#define V3_NPARAMS (P_PADTONE + 1)
typedef struct {
    int16_t par[V3_NPARAMS];
    uint16_t pool;
} slot_v3_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V3_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v3_t slot[OLD_NPIECES];
    uint8_t rsv[16];
} project_v3_t;

static void from_v3(const project_v3_t *o)
{
    slot_t r;
    int i, p;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = (uint8_t)new_of(o->piece);
    for (i = 0; i < NPIECES; i++) {
        const slot_v3_t *s = &o->slot[old_of(i)];
        recipe(i, &r);
        if (i >= GRAIN_PIECE) {
            proj.slot[i] = r;
            continue;
        }
        for (p = 0; p < P_NPARAMS; p++)
            proj.slot[i].par[p] = p < V3_NPARAMS && p != P_CHIMEVOL ? s->par[p] : r.par[p];
        proj.slot[i].pool = s->pool;
    }
    recipe(proj.piece, &r);
    for (p = 0; p < P_NPARAMS; p++)
        proj.par[p] = p < V3_NPARAMS && p != P_CHIMEVOL ? o->par[p] : r.par[p];
    if (gone(o->piece)) {                        /* Pyramid was playing: Los Angeles, as it was kept */
        for (p = 0; p < P_NPARAMS; p++)
            if (!global_par(p))
                proj.par[p] = proj.slot[0].par[p];
        proj.pool = proj.slot[0].pool;
    }
}

/* format 10: the settings up to the style. Carried over whole; the celesta's level from the recipe, and a
 * Neon still on its old strings takes its new pad */
#define V10_NPARAMS (P_STYLE + 1)
typedef struct {
    int16_t par[V10_NPARAMS];
    uint16_t pool;
} slot_v10_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V10_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, keysfree, rsv0;
    slot_v10_t slot[OLD_NPIECES];
    uint8_t rsv[16];
} project_v10_t;

#define NEON_PIECE 2
#define LA_PIECE 0                              /* redone in format 12: it starts from its recipe */
static void carry(int16_t *to, const int16_t *from, int piece)
{
    slot_t r;
    int p;
    recipe(piece, &r);
    if (piece == LA_PIECE) {
        for (p = 0; p < P_NPARAMS; p++)
            to[p] = p == P_TUNE || p == P_MIDI ? from[p] : r.par[p];
        return;
    }
    for (p = 0; p < P_NPARAMS; p++)
        to[p] = p < V10_NPARAMS ? from[p] : r.par[p];
    if (piece == NEON_PIECE && to[P_PADTONE] == 2)
        to[P_PADTONE] = r.par[P_PADTONE];
}

static void from_v10(const project_v10_t *o)
{
    int i;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.keysfree = o->keysfree;
    proj.piece = (uint8_t)new_of(o->piece);
    for (i = 0; i < NPIECES; i++) {
        if (i >= GRAIN_PIECE) {
            recipe(i, &proj.slot[i]);
            continue;
        }
        carry(proj.slot[i].par, o->slot[old_of(i)].par, i);
        proj.slot[i].pool = o->slot[old_of(i)].pool;
    }
    carry(proj.par, o->par, proj.piece);
    if (gone(o->piece)) {
        take(&proj.slot[0]);
        proj.par[P_TUNE] = o->par[P_TUNE];
        proj.par[P_MIDI] = o->par[P_MIDI];
    }
}

/* formats 11..13: today's layout but for the eighth scene. 11 and 12: Los Angeles from its recipe */
typedef struct {
    uint32_t magic, format;
    int16_t par[P_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, keysfree, quiet_next;
    slot_t slot[OLD_NPIECES];
    uint8_t rsv[16];
} project_v13_t;

static void from_v13(const project_v13_t *o)
{
    slot_t r;
    int i, p;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    for (p = 0; p < P_NPARAMS; p++)
        proj.par[p] = o->par[p];
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.keysfree = o->keysfree;
    proj.quiet_next = o->quiet_next;
    proj.piece = (uint8_t)new_of(o->piece);
    for (i = 0; i < NPIECES; i++) {
        if (i >= GRAIN_PIECE)
            recipe(i, &proj.slot[i]);
        else
            proj.slot[i] = o->slot[old_of(i)];
    }
    if (gone(o->piece))
        take(&proj.slot[0]);
    if (o->format < 13u) {
        recipe(LA_PIECE, &r);
        proj.slot[LA_PIECE] = r;
        if (proj.piece == LA_PIECE)
            take(&r);
    }
}

/* formats 14..16: Los Angeles, Off-World, Neon, Implants, Replicant, Tears, Orion, then Grain (15) and Deep Space
 * (16). Replicant is gone (format 17); what was not kept comes from its recipe */
#define L9_REPLICANT 4
typedef struct {
    uint32_t magic, format;
    int16_t par[P_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, keysfree, quiet_next;
    slot_t slot[9];
    uint8_t rsv[16];
} project_v16_t;
typedef project_v16_t project_l9_t;
static int l9_of(int i) { return i < L9_REPLICANT ? i : i + 1; }   /* where scene i was kept */
static int l9_new(int o) { return o < L9_REPLICANT ? o : o == L9_REPLICANT ? 0 : o - 1; }

static void from_l9(const project_l9_t *o, int nslots)
{
    int i, p;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    for (p = 0; p < P_NPARAMS; p++)
        proj.par[p] = o->par[p];
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = (uint8_t)(o->piece < nslots ? l9_new(o->piece) : 0);
    proj.keysfree = o->keysfree;
    proj.quiet_next = o->quiet_next;
    for (i = 0; i < NPIECES; i++) {
        if (l9_of(i) < nslots)
            proj.slot[i] = o->slot[l9_of(i)];
        else
            recipe(i, &proj.slot[i]);
    }
    if (o->piece == L9_REPLICANT || o->piece >= nslots)   /* Replicant was playing: Los Angeles, as it was kept */
        take(&proj.slot[0]);
}

int project_load(void)
{
    static union {
        project_t now;
        project_v3_t v3;
        project_v10_t v10;
        project_v13_t v13;
        project_l9_t l9;
    } buf;
    int n;
    memset(&buf, 0, sizeof buf);
    n = plat_store_load(OBJ_PROJ, &buf, sizeof buf);
    if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 3u)
        from_v3(&buf.v3);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 10u)
        from_v10(&buf.v10);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format >= 11u && buf.now.format <= 13u)
        from_v13(&buf.v13);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format >= 14u && buf.now.format <= 16u)
        from_l9(&buf.l9, (int)buf.now.format - 7);
    else
        proj = buf.now;
    if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format < PROJ_FORMAT) {   /* any older format: the chimes as loud as the lead was */
        int i;
        if (buf.now.format == 17u)
            proj.format = PROJ_FORMAT;
        proj.par[P_CHIMEVOL] = proj.par[P_BELLS];
        for (i = 0; i < NPIECES; i++)
            proj.slot[i].par[P_CHIMEVOL] = proj.slot[i].par[P_BELLS];
    }
    if (n >= 8 && project_valid())
        return 0;
    project_defaults();
    return -1;
}

int project_save(void)
{
    keep();
    return plat_store_save(OBJ_PROJ, &proj, sizeof proj);
}

void project_piece(int i)
{
    keep();
    proj.piece = (uint8_t)((i % NPIECES + NPIECES) % NPIECES);
    take(&proj.slot[proj.piece]);
}

void project_piece_reset(void)
{
    slot_t s;
    recipe(proj.piece, &s);
    take(&s);
}

void project_apply(void)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, proj.par[i]);
    en_pool(proj.pool);
    en_key_free(proj.keysfree);
    en_scene(proj.piece);
}
