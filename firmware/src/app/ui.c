/* SPDX-License-Identifier: GPL-3.0-only */
/* OMNI UI: the panel and the screen. Part of the unity build (after gfx.c and project.c); the host
 * simulator includes it too.
 *
 *   white keys     the strum plate: each one plucks a string of the chord
 *   black keys     the chord buttons; hold ENV for the minor, LFO for the 7th, both for the m7
 *   PLAY           the rhythm on / off
 *   REC            records the chords you play into the sequencer (up to 64 steps); PLAY or REC again
 *                  ends the take. What is already there does not go away
 *   ARP            CHORD HOLD (hold it a moment: the ARP page)   OCT- / OCT+   the plate's octave
 *   HOME SEQ FX SEL GLO   the pages: PLAY, RHYTHM, SOUND, CHORDS, SETUP, VOICE, SEQ and ARP (EDIT
 *                         steps through them; VOICE has its sounds, SEQ the sequence, ARP the
 *                         arpeggiator's pattern, its note length and its rate)
 *   SELECT tempo   ALGORITHM rhythm   PRESETS transpose   KNOB 1-4 the page's four values
 *   SAVE           saves (nothing else does: a dot in the header shows unsaved changes) */

enum { V_PLAY, V_RHYTHM, V_SOUND, V_PADS, V_SETUP, V_TONE, V_SEQ, V_ARP, NVIEWS };
static const char *const VIEW_NAME[NVIEWS] = {"Play", "Rhythm", "Sound", "Chords", "Setup", "Voice", "Seq", "Arp"};
/* the four knobs of each page: a parameter, or one of these (the last fifteen are the values beside
 * P_*, in this order: sp_knob_of walks them) */
enum { K_PADROOT = 100, K_PADTYPE, K_LEDS, K_STRINGS, K_SOUND, K_CSOUND, K_SEQON, K_SEQSTEPS, K_SEQCUR,
       K_SEQCLR, K_SEQALL, K_SYNC, K_ARPO, K_ARPPAT, K_ARPLEN, K_ARPRATE, K_NONE };
static const uint8_t VIEW_KNOB[NVIEWS][4] = {
    {P_VOICE1, P_VOICE2, P_SUSTAIN, P_CHORD},
    {P_RHYTHM, P_TEMPO, P_RHYVOL, P_ABC},
    {P_REVERB, P_SPACE, P_WIDTH, P_CREV},
    {K_PADROOT, K_PADTYPE, P_TRANSPOSE, P_OCTAVE},
    {P_TUNE, P_MIDI, K_LEDS, K_SYNC},
    {K_SOUND, K_CSOUND, K_STRINGS, P_SUSTAIN},
    {K_SEQON, K_SEQSTEPS, K_SEQCUR, K_SEQCLR},
    {K_ARPO, K_ARPPAT, K_ARPLEN, K_ARPRATE},
};

static const uint8_t WHITE_K[OM_NSTR] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const uint8_t BLACK_K[NPADS] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};

/* the screen's colours: light and friendly. Cream paper, warm brown ink, one soft colour per section
 * (harp coral, chords teal, rhythm pink), each with a pale tint for the shapes at rest */
#define K_BG RGB(250, 244, 232)
#define K_PANEL RGB(236, 228, 212)
#define K_LINE RGB(216, 205, 186)
#define K_DIM RGB(150, 136, 118)
#define K_TEXT RGB(72, 58, 48)
#define K_WHITE RGB(255, 255, 255)
#define K_HARP RGB(242, 120, 72)
#define K_HARP_T RGB(248, 208, 184)
#define K_CHORD RGB(38, 166, 154)
#define K_CHORD_T RGB(196, 230, 222)
#define K_RHY RGB(232, 88, 128)
#define K_RHY_T RGB(246, 206, 218)

static struct {
    uint8_t view;
    uint32_t btn, keys, btn_used;
    uint32_t enc_t[NE];
    int8_t pad;                        /* the chord button sounding (or held), -1 none, -2 a chord from MIDI */
    uint8_t pad_sel;                   /* the chord button the CHORDS page edits */
    uint32_t arp_ms;                   /* when ARP went down (a long press opens the Arp page) */
    uint8_t npads_down;
    uint8_t root, type;                /* the chord (before transpose) */
    uint8_t armed;                     /* SYNC START waiting for a chord */
    uint8_t rec_was;                   /* recording last frame: its end hands the take to the project */
    uint8_t seq_cur;                   /* the Seq page's step: edited, cleared, and where a chord button writes */
    uint8_t save_open, save_bank;      /* SAVE: the choice of bank is on the screen, and the bank picked */
    uint32_t save_ms;                  /* when SAVE went down (held: the bank loads instead) */
    uint8_t dirty;                     /* the project changed since the last save */
    char msg[2][24];
    uint32_t msg_until;
    int8_t touched;                    /* the knob turned last (0..3), shown bright for a moment */
    uint32_t touch_until;
    uint32_t frame;
    uint32_t sig[3];                   /* what each band shows: redrawn when it changes */
} ui;

static uint8_t sp_said;                 /* a message went to the screen reader this frame: speak() leaves it be */
static void msg_text(const char *a, const char *b, char *t)   /* the message as a reader says it: "a b" */
{
    uint32_t i, k = 0;
    for (i = 0; i < 23u && a && a[i]; i++)
        t[k++] = a[i];
    if (b && b[0])
        t[k++] = ' ';
    for (i = 0; i < 23u && b && b[i]; i++)
        t[k++] = b[i];
    while (k && t[k - 1] == '.')               /* "UPDATE MODE IN 3..": the dots are for the eye */
        k--;
    t[k] = 0;
}
static void say_as(const char *a, const char *b, uint32_t flags)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    if (ann_on()) {                            /* and to a screen reader (announce.c) */
        msg_text(a, b, t);
        ann_say(t, 0, flags);
        sp_said = 1;
    }
}
static void say(const char *a, const char *b) { say_as(a, b, ANN_NOW); }
/* something did not happen: a screen reader says it whole (what follows does not cut it off) */
static void warn(const char *a, const char *b) { say_as(a, b, ANN_NOW | ANN_KEEP); }
void ui_say(const char *a, const char *b) { say(a, b); }

static void itoa_u(uint32_t v, char *b)
{
    char t[12];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static int str_len_(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}

static void mark_dirty(void) { ui.dirty = 1; }

static uint32_t kb_held[4];                    /* MIDI in channel 2: the notes held (128) */
static int kb_any(void) { return (kb_held[0] | kb_held[1] | kb_held[2] | kb_held[3]) != 0; }
int ui_dirty(void) { return ui.dirty != 0; }

static void chord_name(int root, int type, char *b)
{
    const char *n = OM_NOTE_NAME[((root + proj.par[P_TRANSPOSE]) % 12 + 12) % 12], *t = OM_TYPE_NAME[type];
    while (*n)
        *b++ = *n++;
    while (*t)
        *b++ = *t++;
    *b = 0;
}

/* ------------------------------------------------------------ values --- */
static int knob_get(int k)
{
    if (k < NPARAMS_SAVED)
        return proj.par[k];
    if (k == K_PADROOT)
        return proj.pad_root[ui.pad_sel];
    if (k == K_PADTYPE)
        return proj.pad_type[ui.pad_sel];
    if (k == K_LEDS)
        return proj.leds;
    if (k == K_STRINGS)
        return proj.strings;
    if (k == K_SOUND)
        return proj.sound;
    if (k == K_CSOUND)
        return proj.chord_sound;
    if (k == K_SEQON)
        return proj.seq_on;
    if (k == K_SEQSTEPS)
        return proj.seq_steps;
    if (k == K_SEQCUR)
        return ui.seq_cur + 1;
    if (k == K_SEQCLR || k == K_SEQALL)
        return 0;
    if (k == K_SYNC)
        return proj.sync;
    if (k == K_ARPO)
        return proj.arp_on;
    if (k == K_ARPPAT)
        return proj.arp_pat;
    if (k == K_ARPLEN)
        return proj.arp_len;
    if (k == K_ARPRATE)
        return proj.arp_rate;
    return 0;
}
/* the arpeggiator's four values are parameters (omni.h P_ARP*), kept in the project's own bytes */
static int arp_param(int k)
{
    return k == K_ARPO ? P_ARPON : k == K_ARPPAT ? P_ARPPAT : k == K_ARPLEN ? P_ARPLEN : P_ARPRATE;
}
static int is_arp(int k) { return k >= K_ARPO && k <= K_ARPRATE; }

static void knob_range(int k, int *lo, int *hi)
{
    if (k < P_NPARAMS) {
        *lo = om_param_info(k)->lo;
        *hi = om_param_info(k)->hi;
    } else if (is_arp(k)) {
        *lo = om_param_info(arp_param(k))->lo;
        *hi = om_param_info(arp_param(k))->hi;
    } else {
        *lo = k >= K_SEQSTEPS && k <= K_SEQALL ? 1 : 0;
        *hi = k == K_PADROOT ? 11 : k == K_PADTYPE ? CH_NTYPES - 1 : k == K_LEDS ? 2 : k == K_STRINGS ? 1
              : k == K_SOUND ? OM_NSOUND - 1 : k == K_CSOUND ? OM_NCSOUND - 1
              : k == K_SEQSTEPS ? OM_NSEQ : k == K_SEQCUR ? proj.seq_steps : 1;
    }
}
static const char *knob_name(int k)
{
    if (k < P_NPARAMS || is_arp(k))
        return om_param_info(k < P_NPARAMS ? k : arp_param(k))->name;
    return k == K_PADROOT ? "Root" : k == K_PADTYPE ? "Type" : k == K_LEDS ? "Lights"
           : k == K_STRINGS ? "Strings" : k == K_SOUND ? "Sound" : k == K_CSOUND ? "Chord"
           : k == K_SEQON ? "Seq" : k == K_SEQSTEPS ? "Steps" : k == K_SEQCUR ? "Step"
           : k == K_SEQCLR ? "Clear" : k == K_SEQALL ? "Clear all" : k == K_SYNC ? "Sync" : "";
}
static void knob_text(int k, char *b)
{
    int v = knob_get(k);
    if (k < P_NPARAMS) {
        om_param_text(k, v, b);
    } else if (is_arp(k)) {
        om_param_text(arp_param(k), v, b);
    } else if (k == K_PADROOT) {
        const char *n = OM_NOTE_NAME[v];
        while ((*b++ = *n++))
            ;
    } else if (k == K_PADTYPE) {
        const char *n = v ? OM_TYPE_NAME[v] : "maj";
        while ((*b++ = *n++))
            ;
    } else if (k == K_SOUND || k == K_CSOUND) {
        const char *n = k == K_SOUND ? om_sound_name(v)
                        : v == OM_CSOUND_FOLLOW ? "Follow" : om_sound_name(v - 1);
        int i = 0;
        while (n[i] && i < 9) {
            b[i] = n[i];
            i++;
        }
        b[i] = 0;
    } else if (k == K_LEDS) {                    /* On: the keys, and the unlit buttons glow; Keys: no glow */
        const char *n = v == 2 ? "Keys" : v ? "On" : "Off";
        while ((*b++ = *n++))
            ;
    } else if (k == K_STRINGS) {                 /* on a chord change, ringing strings keep their notes or follow */
        const char *n = v ? "Follow" : "Ring";
        while ((*b++ = *n++))
            ;
    } else if (k == K_SEQON) {
        const char *n = v ? "Play" : "Off";
        while ((*b++ = *n++))
            ;
    } else if (k == K_SEQSTEPS || k == K_SEQCUR) {
        itoa_u((uint32_t)v, b);
    } else if (k == K_SEQCLR) {                  /* an action: the step it clears */
        const char *n = "Step";
        while ((*b++ = *n++))
            ;
    } else if (k == K_SEQALL) {                  /* an action: the whole take */
        const char *n = "All";
        while ((*b++ = *n++))
            ;
    } else if (k == K_SYNC) {
        const char *n = v ? "On" : "Off";
        while ((*b++ = *n++))
            ;
    } else {
        b[0] = 0;
    }
}

static void sound_chord(void);
static void rec_button(int on);

/* the Seq page's two deletes: the cursor's step (OCT-) and the whole take (OCT+) */
static void seq_clear_step(void)
{
    char t[8];
    if (ui.seq_cur >= proj.seq_steps)
        return;
    om_seq_put(ui.seq_cur, -1);
    itoa_u(ui.seq_cur + 1u, t);
    say("CLEARED STEP", t);
    mark_dirty();
}
static void seq_clear_all(void)
{
    om_seq_clear();
    proj.seq_len = 0;
    say("CLEARED", "ALL STEPS");
    mark_dirty();
}
static void knob_set(int k, int v)
{
    int lo, hi;
    knob_range(k, &lo, &hi);
    v = v < lo ? lo : v > hi ? hi : v;
    if (v == knob_get(k))
        return;
    if (k < NPARAMS_SAVED) {
        proj.par[k] = (int16_t)v;
        om_set(k, v);
    } else if (k == K_PADROOT || k == K_PADTYPE) {
        if (k == K_PADROOT)
            proj.pad_root[ui.pad_sel] = (uint8_t)v;
        else
            proj.pad_type[ui.pad_sel] = (uint8_t)v;
        if (ui.pad == (int8_t)ui.pad_sel) {        /* the button being edited is the one sounding */
            ui.root = proj.pad_root[ui.pad_sel];
            ui.type = proj.pad_type[ui.pad_sel];
            om_chord(ui.root, ui.type);
        }
    } else if (k == K_LEDS) {
        proj.leds = (uint8_t)v;
    } else if (k == K_SOUND) {
        proj.sound = (uint8_t)v;
        om_sound(v);
    } else if (k == K_CSOUND) {
        proj.chord_sound = (uint8_t)v;
        om_chord_sound(v);
    } else if (k == K_SEQON) {
        proj.seq_on = (uint8_t)v;
        om_seq_play(v);
    } else if (k == K_SEQSTEPS) {
        proj.seq_steps = (uint8_t)v;
        om_seq_steps(v);
        if (ui.seq_cur >= v)
            ui.seq_cur = (uint8_t)(v - 1);
    } else if (k == K_SEQCUR) {                   /* the step the Seq page points at */
        ui.seq_cur = (uint8_t)(v - 1);
        return;
    } else if (k == K_SEQCLR) {                   /* delete the step under the cursor */
        seq_clear_step();
        return;
    } else if (k == K_SEQALL) {                  /* delete the whole take at once */
        seq_clear_all();
        return;
    } else if (is_arp(k)) {
        if (k == K_ARPO)
            proj.arp_on = (uint8_t)v;
        else if (k == K_ARPPAT)
            proj.arp_pat = (uint8_t)v;
        else if (k == K_ARPLEN)
            proj.arp_len = (uint8_t)v;
        else
            proj.arp_rate = (uint8_t)v;
        om_set(arp_param(k), v);
    } else if (k == K_SYNC) {
        proj.sync = (uint8_t)v;
    } else if (k == K_STRINGS) {
        proj.strings = (uint8_t)v;
        om_strings(v);
    }
    mark_dirty();
}

/* knob acceleration by speed: a slow turn is one step a detent, a quick one up to 6 */
static uint8_t accel_off;              /* the host simulator's "spin": exact steps */
static int32_t accel(int role, int32_t s, int range)
{
    uint32_t now = plat_ms(), dt = now - ui.enc_t[role], a = (uint32_t)(s < 0 ? -s : s), m;
    ui.enc_t[role] = now;
    if (range <= 24 || !a || accel_off)
        return s;
    if (a > 1)
        dt /= a;
    m = dt < 15u ? 6u : dt < 30u ? 4u : dt < 60u ? 2u : 1u;
    return s * (int32_t)m;
}

static void turn(int role, int k, int32_t e)
{
    int lo, hi;
    if (!e || k == K_NONE)
        return;
    knob_range(k, &lo, &hi);
    knob_set(k, knob_get(k) + accel(role, e, hi - lo));
}

/* ------------------------------------------------------------- chords --- */
static void sound_chord(void) { om_chord(ui.root, ui.type); }

static void pad_down(int p)
{
    uint32_t b = ui.btn;
    int type = proj.pad_type[p];
    int mods = (b >> B_ENV & 1u) | (b >> B_LFO & 1u) << 1;
    if (mods)                                    /* the OM's rows: minor, 7th, both: m7 */
        type = mods == 1 ? CH_MIN : mods == 2 ? CH_7 : CH_M7;
    if (mods & 1)
        ui.btn_used |= 1u << B_ENV;
    if (mods & 2)
        ui.btn_used |= 1u << B_LFO;
    if (ui.view == V_PADS)
        ui.pad_sel = (uint8_t)p;
    if (proj.hold && ui.pad == p && !ui.npads_down && ui.root == proj.pad_root[p] && ui.type == type) {
        ui.pad = -1;                             /* HOLD: the sounding button again lets it go */
        om_gate(0);
        ui.npads_down++;
        return;
    }
    ui.npads_down++;
    ui.pad = (int8_t)p;
    ui.root = proj.pad_root[p];
    ui.type = (uint8_t)type;
    sound_chord();
    om_gate(1);
    if (ui.armed) {                              /* SYNC START: the rhythm starts with the chord */
        ui.armed = 0;
        om_play(1);
    }
    if (ui.view == V_SEQ && !om_seq_rec) {        /* the Seq page: a chord button writes the cursor's step */
        om_seq_put(ui.seq_cur, ui.root * CH_NTYPES + ui.type);
        mark_dirty();
        ui.seq_cur = (uint8_t)((ui.seq_cur + 1u) % proj.seq_steps);
    }
}

static void pad_up(int p)
{
    if (ui.npads_down)
        ui.npads_down--;
    if (ui.npads_down || proj.hold)
        return;
    if (ui.pad == p || ui.pad >= 0) {
        om_gate(0);
        ui.pad = -1;
    }
}

/* ------------------------------------------------------------ buttons --- */
static void set_view(int v)
{
    ui.view = (uint8_t)v;
    ui.touched = -1;
}

/* REC: a new take from the top, the rhythm running; REC again (or PLAY) ends it and keeps it */
static void rec_button(int on)
{
    char t[8];
    if (on) {
        om_seq_steps(proj.seq_steps);
        om_seq_record(1);                       /* from the top; the old take stays until overwritten */
        proj.seq_on = 1;
        ui.seq_cur = 0;
        ui.rec_was = 1;
        say("RECORDING", "FROM THE TOP");
    } else {
        om_seq_record(0);
        proj.seq_len = om_seq_len;
        ui.rec_was = 0;
        itoa_u(om_seq_len, t);
        say("RECORDED", t);
    }
    mark_dirty();
}

/* the bank the SAVE choice is on, said as its number */
static void say_bank(const char *a)
{
    char t[4];
    itoa_u(ui.save_bank + 1u, t);
    say(a, t);
}

static void button(int b)
{
    if (ui.save_open && b != B_SAVE)
        ui.save_open = 0;                      /* any other button drops the bank choice */
    switch (b) {
    case B_HOME: set_view(V_PLAY); break;
    case B_SEQ: set_view(V_SEQ); break;
    case B_FX: set_view(V_SOUND); break;
    case B_SEL: set_view(V_PADS); break;
    case B_GLO: set_view(V_SETUP); break;
    case B_EDIT: set_view((ui.view + 1) % NVIEWS); break;
    case B_PLAY:
        if (om_playing) {
            om_play(0);
            ui.armed = 0;
        } else if (ui.armed) {
            ui.armed = 0;
            say("SYNC START", "CANCELLED");
        } else if (proj.sync && ui.pad == -1) {
            ui.armed = 1;
            say("WAITING FOR", "A CHORD");
        } else {
            om_play(1);
        }
        break;
    case B_REC:
        rec_button(!om_seq_rec);
        break;
    case B_ARP:
        if (plat_ms() - ui.arp_ms >= 500u) {    /* held a moment: the arpeggiator's page */
            set_view(V_ARP);
            say("ARP PAGE", 0);
            break;
        }
        proj.hold = (uint8_t)!proj.hold;
        if (!proj.hold && !ui.npads_down && ui.pad != -1 && !(ui.pad == -2 && kb_any())) {
            om_gate(0);
            ui.pad = -1;
        }
        say("CHORD HOLD", proj.hold ? "ON" : "OFF");
        mark_dirty();
        break;
    case B_OCTDN: case B_OCTUP:
        if (ui.view == V_SEQ) {                 /* the Seq page: OCT- clears the step, OCT+ all of them */
            if (b == B_OCTDN)
                seq_clear_step();
            else
                seq_clear_all();
            break;
        }
        knob_set(P_OCTAVE, proj.par[P_OCTAVE] + (b == B_OCTUP ? 1 : -1));
        {
            char t[8];
            om_param_text(P_OCTAVE, proj.par[P_OCTAVE], t);
            say("OCTAVE", t);
        }
        break;
    case B_SAVE:
        if (!ui.save_open) {                    /* the bank choice: which one to save into */
            ui.save_open = 1;
            ui.save_bank = (uint8_t)project_bank();
            say_bank("SAVE TO BANK");
        } else if (plat_ms() - ui.save_ms >= 500u) {   /* held: that bank loads */
            if (project_load_bank(ui.save_bank) == 0) {
                project_apply();
                om_gate(0);
                ui.pad = -1;
                ui.root = proj.pad_root[1];
                ui.type = proj.pad_type[1];
                sound_chord();
                ui.seq_cur = 0;
                ui.dirty = 0;
                ui.save_open = 0;
                say_bank("LOADED BANK");
            } else {
                warn("NOT LOADED", "FLASH ERROR");
            }
        } else if (project_save(ui.save_bank) == 0) {   /* a tap: the setup goes into it */
            ui.dirty = 0;
            ui.save_open = 0;
            say_bank("SAVED BANK");
        } else {
            warn("NOT SAVED", "FLASH ERROR");
        }
        break;
    default: break;
    }
}

/* MIDI in, channel 2: the chord held on a keyboard. The best fit of the nine types: a root among the
 * notes (the lowest preferred), as many of its tones held as possible and nothing left over but its
 * fifth (a held C E G Bb is C7, which the OM plays without the G). Under two notes: no chord. */
static int kb_chord(int *root, int *type)
{
    uint32_t pcs = 0, n;
    int low = -1, r, t, best = -1;
    for (n = 0; n < 128u; n++)
        if (kb_held[n >> 5] >> (n & 31u) & 1u) {
            pcs |= 1u << (n % 12u);
            if (low < 0)
                low = (int)(n % 12u);
        }
    if (low < 0 || !(pcs & (pcs - 1u)))
        return 0;
    for (r = 0; r < 12; r++) {
        if (!(pcs >> r & 1u))
            continue;
        for (t = 0; t < CH_NTYPES; t++) {
            uint32_t tones = 0, k;
            int score, hit = 0, extra = 0;
            for (k = 0; k < 3u; k++)
                tones |= 1u << ((r + OM_TYPE_TONES[t][k]) % 12);
            for (k = 0; k < 12u; k++) {
                hit += (pcs & tones) >> k & 1u;
                extra += (pcs & ~tones & ~(1u << ((r + 7) % 12))) >> k & 1u;
            }
            score = hit * 10 - extra * 3 + (r == low) * 2 - t / 4;   /* the common types first, on a tie */
            if (score > best) {
                best = score;
                *root = r;
                *type = t;
            }
        }
    }
    return best >= 20;
}

static void kb_update(void)
{
    int root, type;
    if (kb_chord(&root, &type)) {
        if (ui.pad == -2 && ui.root == root && ui.type == type)
            return;
        ui.root = (uint8_t)root;
        ui.type = (uint8_t)type;
        ui.pad = -2;                             /* a chord from MIDI: no button lit */
        sound_chord();
        om_gate(1);
        if (ui.armed) {
            ui.armed = 0;
            om_play(1);
        }
    } else if (ui.pad == -2 && !kb_any() && !proj.hold) {
        ui.pad = -1;                             /* all let go */
        om_gate(0);
    }
}

/* channel 3: the FM-1's own keys, F3..G5 (key 0 is F3): a white key's note plucks its string, a black
 * key's note presses its chord button until its note off (a foot controller changes the chords) */
#define MIDI_KEY0 53
static uint32_t midi_keys;                       /* the keys channel 3 holds down */
static void midi_key(uint32_t n, int down)
{
    int k = (int)n - MIDI_KEY0, i;
    uint32_t m;
    if (k < 0 || k >= NKEYS)
        return;
    m = 1u << k;
    if (down == !!(midi_keys & m))
        return;                                  /* a second note on, or an off for a key not held */
    midi_keys ^= m;
    for (i = 0; i < OM_NSTR; i++)
        if (WHITE_K[i] == k && down)
            om_strum(i);
    for (i = 0; i < NPADS; i++)
        if (BLACK_K[i] == k) {
            if (down)
                pad_down(i);
            else
                pad_up(i);
        }
}

/* MIDI in (USB and the TRS jack): channel 1 notes pluck the nearest string, channel 2 notes pick the
 * chord, channel 3 notes are the FM-1's keys, clock and start / stop drive the rhythm */
static void midi_in(void)
{
    uint32_t pkt;
    int chords = 0;
    while (plat_midi_in(&pkt)) {
        uint32_t st = (pkt >> 8) & 0xFFu, n = (pkt >> 16) & 0x7Fu, v = pkt >> 24;
        if (st == 0x92u || st == 0x82u) {
            midi_key(n, st == 0x92u && v);
            continue;
        }
        if (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu) {
            om_clock(st == 0xF8u ? OM_CLK_TICK : st == 0xFAu ? OM_CLK_START : st == 0xFBu ? OM_CLK_CONTINUE : OM_CLK_STOP);
            if (st == 0xFAu)
                ui.armed = 0;
        } else if (st == 0x90u && v) {
            int s, best = 0, bd = 999;
            for (s = 0; s < OM_NSTR; s++) {
                int d = om_str_note[s] - (int)n;
                d = d < 0 ? -d : d;
                if (d < bd) {
                    bd = d;
                    best = s;
                }
            }
            om_strum(best);
        } else if (st == 0x91u || st == 0x81u) {
            if (st == 0x91u && v)
                kb_held[n >> 5] |= 1u << (n & 31u);
            else
                kb_held[n >> 5] &= ~(1u << (n & 31u));
            chords = 1;
        }
    }
    if (chords)
        kb_update();
}

static void input(void)
{
    uint32_t btn = plat_buttons(), keys = plat_keys(), ch, i;
    int32_t e;
    ch = btn ^ ui.btn;
    ui.btn = btn;
    for (i = 0; i < NB; i++) {
        uint32_t m = 1u << i;
        if (!(ch & m))
            continue;
        if (btn & m) {
            ui.btn_used &= ~m;
            if (i == B_PLAY)                   /* transport on the press */
                button((int)i);
            else if (i == B_ARP)
                ui.arp_ms = plat_ms();         /* (a long press opens the Arp page) */
            else if (i == B_SAVE)
                ui.save_ms = plat_ms();        /* (held, it loads the bank instead of saving) */
        } else if (!(ui.btn_used & m) && i != B_PLAY && i != B_ENV && i != B_LFO) {
            button((int)i);
        }
    }
    ch = keys ^ ui.keys;
    ui.keys = keys;
    for (i = 0; i < OM_NSTR; i++)              /* strings first: a strum is the fastest thing here */
        if ((ch & keys) >> WHITE_K[i] & 1u)
            om_strum((int)i);
    for (i = 0; i < NPADS; i++)
        if (ch >> BLACK_K[i] & 1u) {
            if (keys >> BLACK_K[i] & 1u)
                pad_down((int)i);
            else
                pad_up((int)i);
        }
    midi_in();
    if ((e = plat_enc(EN_SELECT)) != 0)
        turn(EN_SELECT, P_TEMPO, e);
    if ((e = plat_enc(EN_ALGO)) != 0)
        knob_set(P_RHYTHM, proj.par[P_RHYTHM] + (e > 0 ? 1 : -1));
    if ((e = plat_enc(EN_PRESET)) != 0)
        knob_set(P_TRANSPOSE, proj.par[P_TRANSPOSE] + (e > 0 ? 1 : -1));
    for (i = 0; i < 4; i++)
        if ((e = plat_enc(EN_K1 + (int)i)) != 0 && ui.save_open && i == 3) {
            int b = (int)ui.save_bank + (e > 0 ? 1 : -1);   /* the SAVE choice: KNOB 4 picks the bank */
            b = b < 0 ? 0 : b >= NBANKS ? NBANKS - 1 : b;
            if ((uint8_t)b != ui.save_bank) {
                ui.save_bank = (uint8_t)b;
                say_bank("BANK");
            }
        } else if (e != 0) {
            turn(EN_K1 + (int)i, VIEW_KNOB[ui.view][i], e);
            ui.touched = (int8_t)i;
            ui.touch_until = plat_ms() + 1200u;
        }
}

/* ------------------------------------------------------------- screen --- */
/* three bands: the header (52 px: the page and the tags, then the rhythm and the tempo), the
 * instrument (112), the knobs (76). The chord now lives in the header, so the main area can hold more */
#define HDR_H 52
#define MAIN_Y 52
#define MAIN_H 112
#define KNB_Y 164
#define KNB_H 76

static uint32_t hash(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }

/* a rectangle with rounded corners (radius r, up to 6) */
static void cv_round(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    static const uint8_t IN[7][6] = {{0}, {1}, {1, 0}, {2, 1, 0}, {2, 1, 0, 0}, {3, 2, 1, 0, 0}, {4, 2, 1, 1, 0, 0}};
    int32_t j;
    if (r > 6)
        r = 6;
    if (r > h / 2)
        r = h / 2;
    cv_rect(x, y + r, w, h - 2 * r, c);
    for (j = 0; j < r; j++) {
        int32_t d = IN[r][j];
        cv_rect(x + d, y + j, w - 2 * d, 1, c);
        cv_rect(x + d, y + h - 1 - j, w - 2 * d, 1, c);
    }
}

static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}

static uint16_t mix(uint16_t a, uint16_t b, int t);
static void draw_header(void)
{
    char t[24];
    int msg = plat_ms() < ui.msg_until;
    uint32_t h = hash(hash(hash(2166136261u, ui.view), om_playing | ui.armed << 1 | proj.hold << 2 | proj.sync << 3 |
                                                       ui.dirty << 4 | (uint32_t)msg << 5 | (uint32_t)om_seq_rec << 6 |
                                                       (uint32_t)om_seq_on << 7),
                      (uint32_t)proj.par[P_RHYTHM] << 8 | (uint32_t)proj.par[P_TEMPO] | (uint32_t)om_ext << 20);
    h = hash(h, (uint32_t)ui.seq_cur << 8 | (uint32_t)om_seq_count);
    if (msg)
        h = hash(hash(h, (uint32_t)ui.msg[0][0] << 8 | ui.msg[0][1]), ui.msg_until);
    if (om_playing)
        h = hash(h, om_step / 4u);
    if (h == ui.sig[0])
        return;
    ui.sig[0] = h;
    cv_begin(240, HDR_H, K_BG);
    if (msg) {
        int32_t x = cv_text(10, 14, &FONT_B, ui.msg[0], K_TEXT);
        cv_text(x + 8, 14, &FONT_B, ui.msg[1], K_HARP);
    } else {
        int32_t x = 10;
        cv_text(x, 3, &FONT_B, VIEW_NAME[ui.view], K_TEXT);
        x = 18 + text_w(&FONT_B, VIEW_NAME[ui.view]);
        if (ui.view == V_SEQ) {                   /* the step the cursor is on */
            int32_t w;
            t[0] = 'S';
            t[1] = 'T';
            t[2] = 'E';
            t[3] = 'P';
            t[4] = ' ';
            itoa_u(ui.seq_cur + 1u, t + 5);
            w = text_w(&FONT_XS, t) + 10;
            cv_round(x, 2, w, 16, 6, K_CHORD_T);
            cv_text(x + 5, 3, &FONT_XS, t, K_CHORD);
            x += w + 4;
        }
        if (proj.hold) {                          /* little tags */
            int32_t w = text_w(&FONT_XS, "HOLD") + 10;
            cv_round(x, 2, w, 16, 6, K_CHORD_T);
            cv_text(x + 5, 3, &FONT_XS, "HOLD", K_CHORD);
            x += w + 4;
        }
        if (proj.sync) {
            int32_t w = text_w(&FONT_XS, "SYNC") + 10;
            cv_round(x, 2, w, 16, 6, K_RHY_T);
            cv_text(x + 5, 3, &FONT_XS, "SYNC", K_RHY);
            x += w + 4;
        }
        if (om_seq_rec) {
            int32_t w = text_w(&FONT_XS, "REC") + 10;
            cv_round(x, 2, w, 16, 6, K_HARP_T);
            cv_text(x + 5, 3, &FONT_XS, "REC", K_HARP);
            x += w + 4;
        }
        if (ui.dirty)
            cv_round(x, 8, 5, 5, 2, K_DIM);
        if (ui.view != V_SEQ) {                /* the chord, up in the header: its name (big) and its type */
            char cname[16], cnotes[24];
            uint16_t cc = mix(K_TEXT, K_CHORD, (int)(om_chord_level * 16.0f));
            int32_t cx;
            const char *tn = OM_TYPE_NAME[ui.type];
            chord_name(ui.root, ui.type, cname);
            cname[str_len_(cname) - str_len_(tn)] = 0;
            cx = cv_text(10, 20, &FONT_L, cname, cc);
            cv_text(cx + 2, 32, &FONT_B, tn, cc);
            {   /* the three notes, small, under the name */
                uint8_t hp[OM_NSTR], cn[OM_NCHORD], bn;
                int i, k = 0;
                om_voicing(ui.root, ui.type, proj.par[P_TRANSPOSE], proj.par[P_OCTAVE], hp, cn, &bn);
                for (i = 0; i < 3; i++) {
                    const char *n = OM_NOTE_NAME[cn[i] % 12];
                    if (i)
                        cnotes[k++] = ' ';
                    while (*n)
                        cnotes[k++] = *n++;
                }
                cnotes[k] = 0;
                cv_text(10, 38, &FONT_XS, cnotes, K_DIM);
            }
        }
        x = 232;
        {   /* line two, right: the tempo big, the rhythm beside it, and the state */
            if (om_ext) {                         /* following MIDI clock */
                t[0] = 'E';
                t[1] = 'X';
                t[2] = 'T';
                t[3] = 0;
            } else {
                itoa_u((uint32_t)proj.par[P_TEMPO], t);
            }
            x -= text_w(&FONT_L, t);
            cv_text(x, 20, &FONT_L, t, om_playing ? K_TEXT : K_DIM);
            x -= 18;
            if (om_playing) {                     /* a beat light */
                int on = (om_step & 3u) < 2u;
                cv_round(x, 32, 10, 10, 5, on ? K_RHY : K_RHY_T);
            } else if (ui.armed) {
                cv_round(x, 32, 10, 10, 5, (ui.frame / 8u) & 1u ? K_RHY : K_RHY_T);
            } else {
                int32_t j;                        /* stopped: a play triangle */
                for (j = 0; j < 5; j++)
                    cv_rect(x + j, 33 + j, 1, 11 - 2 * j, K_DIM);
            }
            x -= 8 + text_w(&FONT_B, om_rhythm(proj.par[P_RHYTHM])->name);
            cv_text(x, 33, &FONT_B, om_rhythm(proj.par[P_RHYTHM])->name, om_playing ? K_RHY : K_DIM);
        }
    }
    cv_blit(0, 0);
}

static uint16_t mix(uint16_t a, uint16_t b, int t)   /* t 0..16: a -> b */
{
    int r = ((a >> 11) * (16 - t) + (b >> 11) * t) / 16, g = (((a >> 5) & 63) * (16 - t) + ((b >> 5) & 63) * t) / 16,
        bl = ((a & 31) * (16 - t) + (b & 31) * t) / 16;
    return (uint16_t)(r << 11 | g << 5 | bl);
}

static void draw_strings(int32_t y0, int32_t h)
{
    int s;
    for (s = 0; s < OM_NSTR; s++) {
        float lv = om_str_level[s];
        int t = (int)(lv * 16.0f + 0.5f), x = 9 + s * 14, w = 1 + (int)(lv * 4.0f + 0.3f);
        uint16_t c = mix(K_HARP_T, K_HARP, t > 16 ? 16 : t);
        int amp = (int)(lv * 3.0f), y;
        if (amp && (ui.frame & 1u))
            amp = -amp;
        for (y = 0; y < h; y++) {                  /* a string: bowed out in the middle while it rings */
            int d = (y < h / 2 ? y : h - 1 - y) * amp * 2 / h;
            cv_rect(x + 6 - w / 2 + d, y0 + y, w, 1, c);
        }
        if ((om_str_note[s] % 12) == (uint8_t)(((ui.root + proj.par[P_TRANSPOSE]) % 12 + 12) % 12))
            cv_round(x + 4, y0 + h + 3, 5, 5, 2, t > 2 ? K_HARP : K_LINE);   /* the roots: the plate's dots */
    }
}

static void draw_rhythm(int32_t y0, int32_t h)
{
    const om_rhythm_t *r = om_rhythm(proj.par[P_RHYTHM]);
    int len = r->len, s, d, cw = 224 / len;
    int32_t x0 = 120 - cw * len / 2, rowh = h / 6;
    static const char *const DN[5] = {"BD", "CL", "HH", "CY", "SD"};
    for (d = 0; d < 6; d++) {
        for (s = 0; s < len; s++) {
            int on, cur = om_playing && om_step == s;
            uint16_t c;
            if (d < 5) {
                on = r->drum[s] >> d & 1u;
                c = on ? (cur ? K_TEXT : K_RHY) : (s % 4 ? K_PANEL : K_RHY_T);
            } else {                               /* the bass line */
                on = r->bass[s] == 'T' || r->bass[s] == 'O';
                c = on ? (cur ? K_TEXT : K_CHORD) : (s % 4 ? K_PANEL : K_CHORD_T);
            }
            cv_round(x0 + s * cw, y0 + d * rowh, cw - 1, rowh - 2, 2, c);
        }
        (void)DN;
    }
}

/* the sequence: a cell a step, its chord's name (as much as the cell holds), the step playing now bright */
static void draw_seq(int32_t y0, int32_t h)
{
    int n = om_seq_count < 1 ? 1 : om_seq_count, cols = n <= 8 ? n : n <= 16 ? 8 : 16, rows = (n + cols - 1) / cols,
        cw = 224 / cols, rh = rows > 4 ? (h - (rows - 1) * 2) / rows : 18;
    int i;
    if (rh > 18)
        rh = 18;
    for (i = 0; i < n; i++) {
        int v = om_seq_map[i], cur = om_playing && om_seq_pos == (uint8_t)i;
        int32_t x = 8 + (i % cols) * cw, y = y0 + (i / cols) * (rh + 2);
        uint16_t c = v != OM_SEQ_NONE ? (cur ? K_TEXT : K_CHORD) : (cur ? K_CHORD_T : K_PANEL);
        if (i == ui.seq_cur) {                   /* the cursor: a dark frame around the step */
            cv_rect(x - 1, y - 1, cw - 1, 1, K_TEXT);
            cv_rect(x - 1, y + rh, cw - 1, 1, K_TEXT);
            cv_rect(x - 1, y, 1, rh, K_TEXT);
            cv_rect(x + cw - 3, y, 1, rh, K_TEXT);
        }
        cv_round(x, y, cw - 2, rh, 3, c);
        if (v != OM_SEQ_NONE && v < 12 * CH_NTYPES) {
            char t[12];
            chord_name(v / CH_NTYPES, v % CH_NTYPES, t);
            if (text_w(&FONT_XS, t) <= cw - 6)
                text_c(x + cw / 2 - 1, y + (rh - 7) / 2, &FONT_XS, t, K_WHITE);
        }
    }
}

/* the SAVE choice: four banks, KNOB 4 picks one, SAVE keeps the setup in it (held: it loads) */
static void draw_save_banks(void)
{
    char t[4];
    int32_t x0 = 22, y0 = 4, w = 196, h = 96, i;
    cv_round(x0 - 2, y0 - 2, w + 4, h + 4, 6, K_TEXT);
    cv_round(x0, y0, w, h, 5, K_BG);
    text_c(120, y0 + 8, &FONT_B, "SAVE TO BANK", K_TEXT);
    for (i = 0; i < NBANKS; i++) {
        int32_t x = x0 + 16 + i * 42;
        int sel = i == (int)ui.save_bank;
        t[0] = (char)('1' + i);
        t[1] = 0;
        cv_round(x, y0 + 32, 32, 32, 5, sel ? K_HARP : K_HARP_T);
        text_c(x + 16, y0 + 42, &FONT_M, t, sel ? K_WHITE : K_TEXT);
    }
    text_c(120, y0 + 70, &FONT_XS, "KNOB 4 PICKS", K_DIM);
    text_c(120, y0 + 80, &FONT_XS, "SAVE KEEPS, HOLD LOADS", K_DIM);
}

static void draw_pads(int32_t y0)
{
    int p;
    for (p = 0; p < NPADS; p++) {
        char t[12];
        int32_t x = 4 + p * 20 + ((p >= 3) + (p >= 5) + (p >= 8) + (p >= 10)) * 3;   /* grouped as the keys are */
        int on = ui.pad == p, sel = ui.view == V_PADS && ui.pad_sel == p;
        if (sel)
            cv_round(x - 1, y0 - 1, 20, 30, 6, K_TEXT);
        cv_round(x, y0, 18, 28, 5, on ? K_CHORD : K_CHORD_T);
        chord_name(proj.pad_root[p], 0, t);
        text_c(x + 9, y0 + 1, &FONT_XS, t, on ? K_WHITE : K_TEXT);
        text_c(x + 9, y0 + 13, &FONT_XS, proj.pad_type[p] ? OM_TYPE_NAME[proj.pad_type[p]] : "", on ? K_WHITE : K_CHORD);
    }
}

static void draw_main(void)
{
    uint32_t h = hash(2166136261u, ui.view), s;
    for (s = 0; s < OM_NSTR; s++)
        h = hash(h, (uint32_t)(om_str_level[s] * 24.0f) | (uint32_t)om_str_note[s] << 8);
    h = hash(hash(h, (uint32_t)ui.pad | ui.pad_sel << 8 | ui.root << 16 | ui.type << 24),
             (uint32_t)proj.par[P_TRANSPOSE] << 8 | (uint32_t)(om_chord_level * 8.0f));
    for (s = 0; s < NPADS; s++)
        h = hash(h, proj.pad_root[s] | proj.pad_type[s] << 4);
    if (ui.view == V_RHYTHM)
        h = hash(hash(h, om_playing ? om_step : 255u), (uint32_t)proj.par[P_RHYTHM]);
    if (ui.view == V_SEQ) {
        h = hash(h, (uint32_t)(om_playing ? om_seq_pos : 255u) | (uint32_t)om_seq_count << 8 |
                     (uint32_t)om_seq_rec << 16 | (uint32_t)proj.seq_on << 24);
        h = hash(h, ui.seq_cur);
        for (s = 0; s < OM_NSEQ; s++)
            h = hash(h, om_seq_map[s]);
    }
    h = hash(h, (uint32_t)ui.save_open | (uint32_t)ui.save_bank << 8);
    if (h == ui.sig[1])
        return;
    ui.sig[1] = h;
    cv_begin(240, MAIN_H, K_BG);
    if (ui.view == V_RHYTHM)
        draw_rhythm(4, 72);
    else if (ui.view == V_SEQ)
        draw_seq(4, 72);
    else
        draw_strings(4, 32);
    draw_pads(80);
    if (ui.save_open)
        draw_save_banks();
    cv_blit(0, MAIN_Y);
}

static void draw_knobs(void)
{
    uint32_t h = hash(2166136261u, ui.view | (uint32_t)ui.touched << 8 | ui.pad_sel << 16), i;
    int now_touch = plat_ms() < ui.touch_until;
    for (i = 0; i < 4; i++)
        h = hash(h, (uint32_t)knob_get(VIEW_KNOB[ui.view][i]));
    h = hash(h, (uint32_t)now_touch);
    if (h == ui.sig[2])
        return;
    ui.sig[2] = h;
    cv_begin(240, KNB_H, K_BG);
    cv_round(4, 2, 232, KNB_H - 6, 6, K_PANEL);
    for (i = 0; i < 4; i++) {
        int k = VIEW_KNOB[ui.view][i], lo, hi, v;
        int32_t x = (int32_t)i * 60, cx = x + 30, bw;
        int hot = now_touch && ui.touched == (int)i;
        char t[16];
        if (k == K_NONE)
            continue;
        if (i)
            cv_rect(x, 12, 1, KNB_H - 26, K_LINE);
        knob_range(k, &lo, &hi);
        v = knob_get(k);
        text_c(cx, 4, &FONT_XS, knob_name(k), hot ? K_TEXT : K_DIM);
        knob_text(k, t);
        {   /* the value: big, unless it has lower case (the big face has none) or is long */
            const char *q = t;
            int lower = 0;
            for (; *q; q++)
                lower |= *q >= 'a' && *q <= 'z';
            if (lower)
                text_c(cx, 28, &FONT_B, t, hot ? K_HARP : K_TEXT);
            else if (text_w(&FONT_L, t) <= 56)
                text_c(cx, 18, &FONT_L, t, hot ? K_HARP : K_TEXT);
            else
                text_c(cx, 24, &FONT_M, t, hot ? K_HARP : K_TEXT);
        }
        bw = hi > lo ? (int32_t)(48 * (v - lo) / (hi - lo)) : 0;
        cv_round(cx - 24, 56, 48, 6, 3, K_LINE);
        if (lo < 0) {                                /* centred values: a bar from the middle */
            int32_t m = cx - 24 + 48 * (0 - lo) / (hi - lo), e = cx - 24 + bw;
            cv_round(e < m ? e : m, 56, (e < m ? m - e : e - m) + 6, 6, 3, hot ? K_HARP : K_CHORD);
        } else if (bw) {
            cv_round(cx - 24, 56, bw < 6 ? 6 : bw, 6, 3, hot ? K_HARP : K_CHORD);
        }
    }
    cv_blit(0, KNB_Y);
}

static void leds(void)
{
    uint32_t b = 0, k = 0, i;
    static const uint8_t VIEW_BTN[NVIEWS] = {B_HOME, B_SEQ, B_FX, B_SEL, B_GLO, B_EDIT, B_SEQ, B_ARP};
    b |= 1u << VIEW_BTN[ui.view];
    if (om_playing)
        b |= (om_step & 3u) < 2u ? 1u << B_PLAY : 0u;
    else if (ui.armed && (ui.frame / 8u) & 1u)
        b |= 1u << B_PLAY;
    if (om_seq_rec)                            /* recording: REC lit, and PLAY's other LED red */
        b |= 1u << B_REC;
    else if (proj.sync)
        b |= 1u << B_REC;
    if (proj.hold || proj.arp_on)
        b |= 1u << B_ARP;
    if (proj.leds) {
        if (ui.pad >= 0)
            k |= 1u << BLACK_K[ui.pad];
        for (i = 0; i < OM_NSTR; i++)
            if (om_str_level[i] > 0.2f)
                k |= 1u << WHITE_K[i];
    }
    plat_play_red(om_seq_rec);
    plat_glow(proj.leds == 1);
    plat_leds(b, k);
}

/* ------------------------------------------------------ screen reader --- */
/* The screen as text for a screen reader on the computer (announce.c; fm1-reader): a page once it settles,
 * with its knobs; a knob's value as it turns; the chord a button (or MIDI) plays; play and stop; what a
 * button did (say). WHERE (the reader asks, or it has just started listening) is everything on the screen.
 * Nothing is built while no reader listens. */
#define SP_NV (NPARAMS_SAVED + 15)             /* the values watched: the parameters, the button's root and type, lights,
                                                * strings, the plate's sound, the chord's, the sequence's (its on,
                                                * steps and cursor), SYNC and the arpeggiator's four */
static struct {
    uint32_t ctx;                              /* the page, hashed: a change is said */
    int32_t chord;                             /* the chord said last: button | root | type, -1 none */
    int16_t val[SP_NV];
    int8_t playing, armed;
    uint8_t started;
} sp OM_POOL;
static char sp_buf[ANN_MAX + 1] OM_POOL;
static uint32_t sp_n;
/* the chord types in words: the screen's "m" and "M7" differ only in capitals, which the words file ignores */
static const char *const TYPE_SAID[CH_NTYPES] = {"major", "minor", "7", "major 7", "minor 7", "diminished",
                                                 "augmented", "suspended 4", "add 9"};

static void sp_cat(const char *s)
{
    while (*s && sp_n < ANN_MAX)
        sp_buf[sp_n++] = *s++;
    sp_buf[sp_n] = 0;
}
static int sp_knob_of(int i) { return i < NPARAMS_SAVED ? i : K_PADROOT + (i - NPARAMS_SAVED); }
static void sp_knob(int k)                     /* "Voice 1 80", "Type minor 7" */
{
    char t[16];
    sp_cat(knob_name(k));
    sp_cat(" ");
    if (k == K_PADTYPE) {
        sp_cat(TYPE_SAID[knob_get(k)]);
    } else {
        knob_text(k, t);
        sp_cat(t);
    }
}
static void sp_chord(int root, int type)       /* "C# minor 7" (transposed, as the screen shows it) */
{
    sp_cat(OM_NOTE_NAME[((root + proj.par[P_TRANSPOSE]) % 12 + 12) % 12]);
    sp_cat(" ");
    sp_cat(TYPE_SAID[type]);
}

/* the page: its name, and its knobs; all: the header and the chord too */
static void sp_screen(int all)
{
    char t[12];
    int i;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat(VIEW_NAME[ui.view]);
    sp_cat(" page");                           /* "Play page": not the transport's "Play" */
    if (ui.view == V_PADS) {
        sp_cat(", button ");
        itoa_u(ui.pad_sel + 1u, t);
        sp_cat(t);
    }
    for (i = 0; i < 4; i++)
        if (VIEW_KNOB[ui.view][i] != K_NONE) {
            sp_cat(i ? ", " : ": ");
            sp_knob(VIEW_KNOB[ui.view][i]);
        }
    if (!all)
        return;
    sp_cat(". Chord ");                        /* the big name in the middle, then the header */
    sp_chord(ui.root, ui.type);
    sp_cat(". Rhythm ");
    sp_cat(om_rhythm(proj.par[P_RHYTHM])->name);
    sp_cat(", tempo ");
    if (om_ext) {
        sp_cat("EXT");
    } else {
        itoa_u((uint32_t)proj.par[P_TEMPO], t);
        sp_cat(t);
    }
    sp_cat(om_playing ? ", playing" : ui.armed ? ", waiting for a chord" : ", stopped");
    if (proj.hold)
        sp_cat(". Chord hold on");
    if (proj.sync)
        sp_cat(". Sync start on");
    if (om_seq_rec) {
        sp_cat(". Recording");
    } else if (proj.seq_on) {
        sp_cat(". Sequence on, ");
        itoa_u(om_seq_len, t);
        sp_cat(t);
        sp_cat(" steps");
    }
}

static uint32_t sp_ctx_sig(void) { return hash(hash(2166136261u, ui.view), ui.view == V_PADS ? ui.pad_sel : 0u); }
static int32_t sp_chord_now(void) { return ui.pad == -1 ? -1 : (int32_t)((uint8_t)ui.pad | ui.root << 8 | ui.type << 16); }
static void sp_snap(void)
{
    int i;
    for (i = 0; i < SP_NV; i++)
        sp.val[i] = (int16_t)knob_get(sp_knob_of(i));
    sp.chord = sp_chord_now();
    sp.playing = (int8_t)om_playing;
    sp.armed = (int8_t)ui.armed;
}

static void speak(void)
{
    uint32_t now = plat_ms(), c;
    int where = ann_where(), i, changed = -1;
    int32_t ch;
    if (!ann_on()) {
        sp.started = 0;
        sp_said = 0;
        return;
    }
    if (!sp.started || where) {                       /* everything on the screen */
        sp.started = 1;
        sp.ctx = sp_ctx_sig();
        sp_snap();
        sp_screen(1);
        ann_say(sp_buf, 0, ANN_NOW);
        sp_said = 0;
        return;
    }
    if (sp_said) {                                    /* a button said what it did (and what it changed) */
        sp_said = 0;
        sp_snap();
        return;
    }
    if (om_playing != sp.playing) {
        sp.playing = (int8_t)om_playing;
        ann_say(om_playing ? "Play" : "Stop", 0, ANN_NOW);
    }
    c = sp_ctx_sig();
    if (c != sp.ctx) {                                /* a new page: said when it settles */
        sp.ctx = c;
        sp_snap();
        sp_screen(0);
        ann_later(sp_buf, ANN_NOW, 200u, now);
        return;
    }
    for (i = 0; i < SP_NV; i++) {                     /* a knob turning (or an encoder) */
        int v = knob_get(sp_knob_of(i));
        if (v != sp.val[i]) {
            sp.val[i] = (int16_t)v;
            if (changed < 0)
                changed = i;
        }
    }
    ch = sp_chord_now();
    if (changed >= 0) {
        sp.chord = ch;                                /* (a root or a type turned: the readout says it) */
        sp_n = 0;
        sp_knob(sp_knob_of(changed));
        ann_later(sp_buf, ANN_NOW, 120u, now);
        return;
    }
    if (ch != sp.chord) {                             /* a chord played: its name */
        sp.chord = ch;
        if (ch >= 0) {
            sp_n = 0;
            sp_chord(ui.root, ui.type);
            ann_say(sp_buf, 0, ANN_NOW);
        }
    }
}

#ifdef OM_HOST
/* every page, knob value, chord and message as a screen reader gets them (the "speakdump" command):
 * KIND <tab> the text sent (fm1-reader/tools/audit.mjs puts it in words with web/words/ and checks it) */
static void sp_print(const char *kind, const char *t) { printf("%s\t%s\n", kind, t); }
static void speak_dump(void)
{
    static const char *const MSG[][2] = {{"UPDATE MODE IN", "3.."}, {"UPDATE MODE", "CANCELLED"}};
    uint8_t keep_view = ui.view, keep_sel = ui.pad_sel, keep_ext = om_ext;
    project_t keep = proj;
    int v, q, i, x, lo, hi;
    for (v = 0; v < NVIEWS; v++)
        for (q = 0; q < (v == V_PADS ? NPADS : 1); q++) {
            ui.view = (uint8_t)v;
            ui.pad_sel = (uint8_t)q;
            sp_screen(0);
            sp_print("SCREEN", sp_buf);
            for (i = 0; i < 4; i++) {
                int k = VIEW_KNOB[v][i];
                if (k == K_NONE || (v == V_PADS && q))
                    continue;
                knob_range(k, &lo, &hi);
                for (x = lo; x <= hi; x++) {
                    if (k < NPARAMS_SAVED)
                        proj.par[k] = (int16_t)x;
                    else if (k == K_PADROOT)
                        proj.pad_root[0] = (uint8_t)x;
                    else if (k == K_PADTYPE)
                        proj.pad_type[0] = (uint8_t)x;
                    else if (k == K_LEDS)
                        proj.leds = (uint8_t)x;
                    else if (k == K_SOUND)
                        proj.sound = (uint8_t)x;
                    else if (k == K_CSOUND)
                        proj.chord_sound = (uint8_t)x;
                    else if (k == K_SEQON)
                        proj.seq_on = (uint8_t)x;
                    else if (k == K_SEQSTEPS)
                        proj.seq_steps = (uint8_t)x;
                    else if (k == K_SYNC)
                        proj.sync = (uint8_t)x;
                    else if (k == K_SEQCLR || k == K_SEQALL)
                        ;                              /* (an action; the words are what it says) */
                    else if (k == K_ARPO)
                        proj.arp_on = (uint8_t)x;
                    else if (k == K_ARPPAT)
                        proj.arp_pat = (uint8_t)x;
                    else if (k == K_ARPLEN)
                        proj.arp_len = (uint8_t)x;
                    else if (k == K_ARPRATE)
                        proj.arp_rate = (uint8_t)x;
                    else
                        proj.strings = (uint8_t)x;
                    sp_n = 0;
                    sp_knob(k);
                    sp_print("KNOB", sp_buf);
                }
                proj = keep;
            }
        }
    ui.view = V_PLAY;
    for (x = 0; x < 4; x++) {                         /* WHERE: stopped, playing, waiting, the clock from MIDI */
        proj.hold = proj.sync = (uint8_t)(x & 1);
        om_ext = (uint8_t)(x == 3);
        om_playing = (uint8_t)(x == 1 || x == 3);
        ui.armed = (uint8_t)(x == 2);
        sp_screen(1);
        sp_print("WHERE", sp_buf);
    }
    proj = keep;
    om_ext = keep_ext;
    om_playing = 0;
    ui.armed = 0;
    for (x = 0; x < 12; x++)
        for (i = 0; i < CH_NTYPES; i++) {
            sp_n = 0;
            sp_chord(x, i);
            sp_print("CHORD", sp_buf);
        }
    for (i = 0; i < (int)(sizeof MSG / sizeof MSG[0]); i++) {   /* main_fm1.c's (not in the simulator) */
        msg_text(MSG[i][0], MSG[i][1], sp_buf);
        sp_print("MSG", sp_buf);
    }
    ui.view = keep_view;
    ui.pad_sel = keep_sel;
}
#endif

void ui_init(void)
{
    memset(&ui, 0, sizeof ui);
    ui.pad = -1;
    ui.seq_cur = 0;
    ui.touched = -1;
    ui.root = proj.pad_root[1];                  /* C, the second button */
    ui.type = proj.pad_type[1];
    sound_chord();
    lcd_fill(0, 0, 240, 240, K_BG);
}

void ui_frame(void)
{
    input();
    if (ui.rec_was && !om_seq_rec) {           /* the take ended (REC again, or PLAY): keep what it holds */
        ui.rec_was = 0;
        proj.seq_len = om_seq_len;
        mark_dirty();
    }
    if (om_seq_rec)
        mark_dirty();                          /* the take has changed since the last save */
    draw_header();
    draw_main();
    draw_knobs();
    leds();
    speak();
    ann_tick(plat_ms());
    ui.frame++;
}

void ui_input_only(void) { input(); }
