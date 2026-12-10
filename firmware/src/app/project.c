/* SPDX-License-Identifier: GPL-3.0-only */
/* OMNI project: one flash object (OBJ_PROJ) that holds four setups, the banks, and which one is in use.
 * A project of another format, or none, gives the defaults. Part of the unity build, after app.h. */
project_t proj;

/* the four setups as they are saved: all four travel together, so a save keeps the other banks */
typedef struct {
    uint32_t magic, format;
    uint8_t bank;                        /* the bank in use */
    uint8_t rsv[3];
    project_t b[NBANKS];
} bankfile_t;
#define BANKS_MAGIC 0x4B4E4253u          /* "SBNK" */
#define BANKS_FORMAT 1u
static bankfile_t banks;
typedef char bankfile_fits[(sizeof(bankfile_t) <= PLAT_STORE_MAX) ? 1 : -1];   /* one flash object */

/* the factory chord buttons, left to right, in C: the primary chords on the first group of three,
 * their relative minors on the next two, then the dominants that lead into them */
static const uint8_t PAD_ROOT[NPADS] = {5, 0, 7, 2, 9, 4, 7, 4, 2, 10, 9};
static const uint8_t PAD_TYPE[NPADS] = {CH_MAJ, CH_MAJ, CH_MAJ, CH_MIN, CH_MIN, CH_MIN, CH_7, CH_7, CH_7, CH_MAJ,
                                        CH_7};

void project_defaults(void)
{
    int i;
    memset(&proj, 0, sizeof proj);
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    for (i = 0; i < NPARAMS_SAVED; i++)
        proj.par[i] = om_param_info(i)->def;
    for (i = 0; i < NPADS; i++) {
        proj.pad_root[i] = PAD_ROOT[i];
        proj.pad_type[i] = PAD_TYPE[i];
    }
    proj.leds = 1;                               /* (the chord sound: Follow, the plate's, as the OM-84's) */
    proj.seq_steps = 16;                         /* an empty sequence of two bars */
    for (i = 0; i < OM_NSEQ; i++)
        proj.seq[i] = OM_SEQ_NONE;
    proj.arp_on = 0;                             /* the arpeggiator off, up, a half beat a note */
    proj.arp_pat = OM_ARP_UP;
    proj.arp_len = 50;
    proj.arp_rate = 1;
}

static int project_valid(project_t *p)
{
    int i;
    int was_old;
    if (p->magic != PROJ_MAGIC ||
        (p->format != PROJ_FORMAT && p->format != 1u && p->format != 2u && p->format != 3u))
        return 0;
    was_old = p->format != PROJ_FORMAT;          /* 0.1..0.5: the arpeggiator's bytes read as zeros */
    if (p->format == 1u)                         /* 0.1: that slot was Lo-fi (0 / 1) */
        p->par[P_CREV] = om_param_info(P_CREV)->def;
    p->format = PROJ_FORMAT;
    for (i = 0; i < NPARAMS_SAVED; i++) {
        const om_param_t *q = om_param_info(i);
        if (p->par[i] < q->lo || p->par[i] > q->hi)
            return 0;
    }
    for (i = 0; i < NPADS; i++)
        if (p->pad_root[i] > 11u || p->pad_type[i] >= CH_NTYPES)
            return 0;
    if (p->strings > 1u)                         /* (a project from before Strings has 0 here: Ring) */
        p->strings = 0;
    if (p->sound >= OM_NSOUND)                   /* (from before the sounds: 0, the harp) */
        p->sound = 0;
    if (p->chord_sound >= OM_NCSOUND)            /* (0 here: Follow, the plate's, as before the chord sound) */
        p->chord_sound = OM_CSOUND_FOLLOW;
    if (p->seq_steps < 1u || p->seq_steps > OM_NSEQ)   /* (0 in a project from before the sequencer) */
        p->seq_steps = 16;
    if (p->seq_on > 1u)
        p->seq_on = 0;
    if (p->seq_len > p->seq_steps)
        p->seq_len = p->seq_steps;
    for (i = 0; i < OM_NSEQ; i++)
        if (p->seq[i] >= 12u * CH_NTYPES)
            p->seq[i] = OM_SEQ_NONE;
    if (was_old || p->arp_len < 5u || p->arp_len > 100u)
        p->arp_len = (uint8_t)om_param_info(P_ARPLEN)->def;
    if (p->arp_pat >= OM_ARP_NPAT)
        p->arp_pat = OM_ARP_UP;
    if (p->arp_rate > 3u)
        p->arp_rate = 1;
    if (p->arp_on > 1u)
        p->arp_on = 0;
    return 1;
}

/* all four banks at the defaults, bank 1 in use */
static void banks_default(void)
{
    int i;
    banks.magic = BANKS_MAGIC;
    banks.format = BANKS_FORMAT;
    banks.bank = 0;
    banks.rsv[0] = banks.rsv[1] = banks.rsv[2] = 0;
    for (i = 0; i < NBANKS; i++) {
        project_defaults();
        banks.b[i] = proj;
    }
}

int project_load(void)
{
    int i, n;
    project_t one;
    memset(&banks, 0, sizeof banks);
    n = plat_store_load(OBJ_PROJ, &banks, sizeof banks);
    if (n == (int)sizeof banks && banks.magic == BANKS_MAGIC && banks.format == BANKS_FORMAT &&
        banks.bank < NBANKS) {
        for (i = 0; i < NBANKS; i++)             /* a bank that does not check out gets the defaults */
            if (!project_valid(&banks.b[i])) {
                project_defaults();
                banks.b[i] = proj;
            }
        proj = banks.b[banks.bank];
        return 0;
    }
    n = plat_store_load(OBJ_PROJ, &one, sizeof one);
    if (n >= 8 && project_valid(&one)) {         /* one setup, as 0.9 and before saved it: bank 1 */
        banks_default();
        banks.b[0] = one;
        proj = one;
        return 0;
    }
    banks_default();
    proj = banks.b[0];
    return -1;
}

int project_save(int bank)
{
    int i;
    if (bank < 0 || bank >= NBANKS)
        return -1;
    for (i = 0; i < OM_NSEQ; i++)                /* the take the engine holds (REC, the Seq page) */
        proj.seq[i] = om_seq_map[i];
    proj.seq_len = om_seq_len;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    banks.b[bank] = proj;
    banks.bank = (uint8_t)bank;
    banks.magic = BANKS_MAGIC;
    banks.format = BANKS_FORMAT;
    return plat_store_save(OBJ_PROJ, &banks, sizeof banks);
}

int project_load_bank(int bank)
{
    if (bank < 0 || bank >= NBANKS)
        return -1;
    proj = banks.b[bank];
    banks.bank = (uint8_t)bank;
    return 0;
}

int project_bank(void) { return banks.bank; }

void project_apply(void)
{
    int i;
    for (i = 0; i < NPARAMS_SAVED; i++)
        om_set(i, proj.par[i]);
    om_sound(proj.sound);
    om_chord_sound(proj.chord_sound);
    om_strings(proj.strings);
    om_seq_load(proj.seq, proj.seq_len, proj.seq_steps, proj.seq_on);
    om_set(P_ARPPAT, proj.arp_pat);
    om_set(P_ARPRATE, proj.arp_rate);
    om_set(P_ARPLEN, proj.arp_len);
    om_set(P_ARPON, proj.arp_on);
}
