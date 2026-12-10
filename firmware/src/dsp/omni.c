/* SPDX-License-Identifier: GPL-3.0-only */
/* The instrument (omni.h). One compilation unit, -O2. Waves, envelope shapes, voicing and rhythms
 * after Chordian (Jan125/pb.chordian, CC0 1.0); its rates were written for 96 kHz and are converted
 * here where they are per sample (the filters), not where they are per second (the envelopes). */
#include "omni.h"
#include "fastmath.h"
#include "om_data.h"
#include "om_drums.h"
#include "om_rhythm_extra.h"
#include "om_sounds.h"

/* Chordian's ten (om_data.h), then this firmware's extra accompaniments (om_rhythm_extra.h) */
#define OM_NRHYTHM_ALL (OM_NRHYTHM + OM_NRHYTHM_EXTRA)

#ifdef OM_HOST
#define OM_POOL
#else
#define OM_POOL __attribute__((section(".pool")))
#endif
#define BARRIER() __asm__ volatile("" ::: "memory")

const char *const OM_TYPE_NAME[CH_NTYPES] = {"", "m", "7", "M7", "m7", "dim", "aug", "sus4", "add9"};
const char *const OM_NOTE_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
/* the three tones (semitones over the root); the third tone of a 7th is the 7th, as on the OM */
const int8_t OM_TYPE_TONES[CH_NTYPES][3] = {
    {0, 4, 7}, {0, 3, 7}, {0, 4, 10}, {0, 4, 11}, {0, 3, 10}, {0, 3, 6}, {0, 4, 8}, {0, 5, 7}, {0, 4, 2}};

static const om_param_t PARAMS[P_NPARAMS] = {
    {"Voice 1", 0, 100, 80}, {"Voice 2", 0, 100, 45}, {"Sustain", 0, 100, 50}, {"Chord", 0, 100, 60},
    {"Rhythm", 0, OM_NRHYTHM_ALL - 1, 0}, {"Tempo", 60, 240, 116}, {"Drums", 0, 100, 70},
    {"Auto bass", 0, 1, 1},
    {"Reverb", 0, 100, 30}, {"Space", 0, 100, 55}, {"Tune", -50, 50, 0}, {"Chord rev", 0, 100, 25},
    {"Transpose", -6, 6, 0}, {"Octave", -1, 1, 0}, {"Width", 0, 100, 60}, {"MIDI out", 0, 1, 1},
    {"Arp", 0, 1, 0}, {"Pattern", 0, OM_ARP_NPAT - 1, 0}, {"Length", 5, 100, 50}, {"Rate", 0, 3, 1},
};

/* the numbers of Chordian's ten stay what they were (a saved project keeps its rhythm); the extras
 * follow them */
static const om_rhythm_t *rhythm_at(int i)
{
    return i < OM_NRHYTHM ? &OM_RHYTHM[i] : &OM_RHYTHM_EXTRA[i - OM_NRHYTHM];
}
const om_rhythm_t *om_rhythm(int i) { return (unsigned)i < OM_NRHYTHM_ALL ? rhythm_at(i) : &OM_RHYTHM[0]; }
const char *om_sound_name(int s) { return OM_SOUND[(unsigned)s < OM_NSOUND ? s : 0].name; }

const om_param_t *om_param_info(int i) { return (i >= 0 && i < P_NPARAMS) ? &PARAMS[i] : &PARAMS[0]; }

static void itoa_s(int v, char *b)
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
}

void om_param_text(int i, int v, char *b)
{
    static const char *const ONOFF[2] = {"Off", "On"};
    static const char *const PAT[OM_ARP_NPAT] = {"Up", "Down", "Up-Dn", "RND"};
    static const char *const RATE[4] = {"1/4", "1/8", "1/16", "1/32"};
    const char *s = 0;
    if (i == P_RHYTHM)
        s = om_rhythm(v)->name;
    else if (i == P_ABC || i == P_MIDI || i == P_ARPON)
        s = ONOFF[v ? 1 : 0];
    else if (i == P_ARPPAT)
        s = PAT[(unsigned)v < OM_ARP_NPAT ? v : 0];
    else if (i == P_ARPRATE)
        s = RATE[(unsigned)v < 4u ? v : 1];
    if (s) {
        int k = 0;
        while (s[k] && k < 9) {
            b[k] = s[k];
            k++;
        }
        b[k] = 0;
        return;
    }
    if ((i == P_TRANSPOSE || i == P_OCTAVE || i == P_TUNE) && v > 0) {
        *b++ = '+';
    }
    itoa_s(v, b);
    if (i == P_ARPLEN) {                       /* a note's length: a part of the step */
        int n = 0;
        while (b[n])
            n++;
        b[n] = '%';
        b[n + 1] = 0;
    }
}

/* ------------------------------------------------------------- voicing --- */
static int fold(int pc, int lo) { return lo + (((pc - lo) % 12) + 12) % 12; }

void om_voicing(int root, int type, int transpose, int octave, uint8_t harp[OM_NSTR], uint8_t chord[OM_NCHORD],
                uint8_t *bass)
{
    const int8_t *t = OM_TYPE_TONES[(unsigned)type < CH_NTYPES ? type : 0];
    int r = root + transpose, k, i;
    for (k = 0; k < 5; k++)                       /* windows F#2..F3, F#3..F4, ...: root, 2nd, 3rd tone */
        for (i = 0; i < 3; i++)
            harp[3 * k + i] = (uint8_t)fold(r + t[i], 42 + 12 * k + 12 * octave);
    harp[15] = (uint8_t)fold(r, 42 + 60 + 12 * octave);
    for (i = 0; i < 3; i++)
        chord[i] = (uint8_t)fold(r + t[i], 54);  /* F#3..F4, the OM's chord register */
    *bass = (uint8_t)fold(r, 36);                 /* C2..B2 */
}

/* ------------------------------------------------------------ commands --- */
enum { C_SET, C_CHORD, C_GATE, C_STRUM, C_PLAY, C_PANIC, C_CLOCK, C_STRINGS, C_SOUND, C_CSOUND, C_SEQPLAY,
       C_SEQCOUNT, C_SEQREC, C_SEQCLR, C_SEQLOAD, C_SEQPUT };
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
void om_set(int p, int v) { post(C_SET, p, v); }
void om_chord(int root, int type) { post(C_CHORD, root, type); }
void om_gate(int on) { post(C_GATE, on, 0); }
void om_strum(int s) { post(C_STRUM, s, 0); }
void om_play(int on) { post(C_PLAY, on, 0); }
void om_panic(void) { post(C_PANIC, 0, 0); }
void om_clock(int msg) { post(C_CLOCK, msg, 0); }
void om_strings(int on) { post(C_STRINGS, on, 0); }
void om_sound(int s) { post(C_SOUND, s, 0); }
void om_chord_sound(int s) { post(C_CSOUND, s, 0); }
/* the take the main loop hands over (stored in the project): C_SEQLOAD copies it in the render */
static uint8_t seq_in[OM_NSEQ];
static uint8_t seq_in_len, seq_in_count = 16, seq_in_on;
void om_seq_play(int on) { post(C_SEQPLAY, on, 0); }
void om_seq_steps(int n) { post(C_SEQCOUNT, n, 0); }
void om_seq_record(int on) { post(C_SEQREC, on, 0); }
void om_seq_clear(void) { post(C_SEQCLR, 0, 0); }
void om_seq_put(int step, int val) { post(C_SEQPUT, step, val); }
void om_seq_load(const uint8_t *s, int len, int count, int on)
{
    int i;
    for (i = 0; i < OM_NSEQ; i++)
        seq_in[i] = i < len ? s[i] : OM_SEQ_NONE;
    seq_in_len = (uint8_t)(len < 0 ? 0 : len > OM_NSEQ ? OM_NSEQ : len);
    seq_in_count = (uint8_t)(count < 1 ? 1 : count > OM_NSEQ ? OM_NSEQ : count);
    seq_in_on = (uint8_t)(on != 0);
    BARRIER();
    post(C_SEQLOAD, 0, 0);
}

/* -------------------------------------------------------------- state --- */
volatile float om_str_level[OM_NSTR];
volatile uint8_t om_str_note[OM_NSTR];        /* the note a pluck plays now */
volatile float om_chord_level, om_bass_level;
volatile float om_arp_level;
volatile uint8_t om_arp_note;
volatile uint8_t om_playing, om_step, om_steps = 32;
volatile uint8_t om_drum_hit;
volatile uint8_t om_ext;
volatile uint8_t om_seq_pos, om_seq_len, om_seq_count = 16, om_seq_on, om_seq_rec;
volatile uint8_t om_seq_map[OM_NSEQ];

static int16_t par[P_NPARAMS];
static float tunefac = 1.0f, v1, v2, cvol, rvol, rsend, csend, sus_rate;
static const om_sound_t *S = &OM_SOUND[SND_HARP];   /* the plate's sound (om_sounds.h) */
static const om_sound_t *CS;                       /* the chord section's own (0: the plate's) */
static float sus_base, atk_k = 1.0f, detune_fac = 1.0f;
static float pan_l[OM_NSTR], pan_r[OM_NSTR];
static int root, type;
static uint8_t harp_n[OM_NSTR], chord_n[OM_NCHORD], bass_n;
static uint8_t follow;                            /* om_strings(): strings still ringing follow a chord change */
static int gate;

static float sin3[360];                       /* Chordian's shimmer shape: |sin|^0.6 */
static float shim_ph, shim_rate;
/* the shimmer's rate follows the chord's root (Chordian, Hz, C..B) */
static const float SHIM_HZ[12] = {3.761f, 2.910f, 4.275f, 4.565f, 5.050f, 6.333f, 2.843f, 3.125f, 3.162f, 3.419f,
                                  3.667f, 3.953f};

/* The table a note plays (om_sounds.h): the whole wave, or one whose highest harmonic (24, 12, 6,
 * 3 of them) is still under Nyquist. Without it a saw at C10 folds its 15th harmonic down to 300 Hz.
 * The harp has one table at every level, so its sound is exactly as before. */
static int level_for(int n)
{
    return n < 80 ? 0 : n < 92 ? 1 : n < 104 ? 2 : 3;
}

static float note_inc(int n)                   /* wave positions (100 per cycle) per sample */
{
    return 440.0f * tunefac * fm_exp2f((float)(n - 69) * (1.0f / 12.0f)) * (100.0f / OM_SR);
}

static inline float wave(const float *w, float pos)
{
    int i = (int)pos;
    float f = pos - (float)i, a = w[i], b = w[i + 1 < 100 ? i + 1 : 0];
    return a + (b - a) * f;
}
static inline float adv(float pos, float inc)
{
    pos += inc;
    while (pos >= 100.0f)
        pos -= 100.0f;
    return pos;
}

/* ---- harp strings */
typedef struct {
    float pos, pos2, inc, inc2, a, v, g, y1, y2, k, c, m, modamt;
    uint16_t shim_off;
    uint8_t on, note, lev;                     /* lev: the band-limited table this note plays */
} str_t;
static str_t str[OM_NSTR];

static void midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    if (par[P_MIDI])
        om_midi_out(st, d1, d2);
}

/* a string's note: its pitch and its filter (Chordian's per-note brightness, darker as the note decays) */
static void str_note(str_t *v, int n)
{
    float u = fm_exp2f((float)(n - 69) * (1.0f / 12.0f)) * tunefac,
          base = fm_clampf(fm_maxf(((18.0f - u) / 18.0f) * 0.31f + 0.34f, 0.05f) * S->bright, 0.03f, 0.99f);
    v->note = (uint8_t)n;
    v->lev = (uint8_t)level_for(n);
    v->inc = note_inc(n);
    v->inc2 = v->inc * detune_fac;                 /* the detuned layer's (an ensemble) */
    v->k = fm_powf(base, 2.85f);
}

static void strum(int s)
{
    str_t *v = &str[s];
    int n = harp_n[s];
    if (v->on && v->note != n)
        midi(0x80, v->note, 0);
    if (v->on)
        midi(0x80, n, 0);
    midi(0x90, (uint32_t)n, 100);
    if (!v->on) {
        v->y1 = v->y2 = 0.0f;
        v->g = 0.0f;
    }
    v->on = 1;
    str_note(v, n);
    v->pos2 = 0.0f;
    v->a = S->attack > 0.0f ? 0.0f : 1.0f;           /* a soft sound comes in */
    v->v = 1.0f;
    {   /* the shimmer: less on the higher strings; each string its own phase (Chordian's offsets) */
        int i = s * 12 / 15;
        v->modamt = 1.0f - (float)i / 17.0f;
        v->shim_off = (uint16_t)(((i & 1) ? 27 * i : 14 * i) % 360);
    }
}

/* ---- chord and bass */
enum { E_OFF, E_DEC, E_SUS, E_REL, E_BDEC, E_CUT };
typedef struct {
    float pos, inc, v, g, z;                    /* z: the chord wave's filter */
    uint8_t st, note;
} cv_t;
static cv_t chv[OM_NCHORD], bsv;
static int8_t bass_off;                        /* the step's note above the root: 0 3 4 5 6 7 8 12 -12 */

/* the auto bass's voices: one per rhythm (om_rhythm_t.bass_style), so each accompaniment has a bass of
 * its own. h2: the overtone wave's level at the attack, cut: the note's one-pole lowpass (dark 0.1, open
 * 0.5), dec: the decay and release as a multiple of the OM's, oct: its octave beside the chord's root */
typedef struct {
    float h2, cut, dec, lvl;
    int8_t oct;
} bass_voice_t;
static const bass_voice_t BASS_VOICE[OM_BASS_NSTYLE] = {
    /* ROUND: warm and round, the OM-84's own bass */ {1.0f, 0.26f, 1.00f, 1.00f, 0},
    /* PLUCK: short and bright, a pop bass */ {0.6f, 0.44f, 0.36f, 0.95f, 0},
    /* DUB: deep below the chord, long and dark */ {0.3f, 0.12f, 2.40f, 1.15f, -1},
    /* SLAP: very short, its overtones at the attack */ {1.1f, 0.50f, 0.28f, 1.00f, 0},
    /* SAW: short and biting, for the dance floor */ {1.2f, 0.36f, 0.30f, 0.85f, 0},
    /* UPRIGHT: woody, an octave below, a quick decay */ {0.55f, 0.20f, 0.62f, 1.10f, -1},
    /* SQUARE: hollow and steady, for rock */ {1.3f, 0.30f, 1.10f, 0.85f, 0},
    /* SUB: the fundamental alone, slow and deep */ {0.0f, 0.09f, 2.00f, 1.15f, -1},
};
static uint8_t bass_sty;
static float bass_dec = 1.0f;                  /* the decay now (bass_cmd sets it from the voice) */

static void bass_set(int s) { bass_sty = (uint8_t)((unsigned)s < OM_BASS_NSTYLE ? s : OM_BASS_ROUND); }

static int bass_note(void)
{
    int n = bass_n + (int)bass_off + BASS_VOICE[bass_sty].oct * 12;
    return n < 0 ? 0 : n > 127 ? 127 : n;
}

/* a step's bass note, from the chord now: a scale step of it, or the root an octave up or down */
static int bass_off_for(char which)
{
    int third = OM_TYPE_TONES[type][1];
    switch (which) {
    case '3': return third;
    case '4': return 5;
    case '5': return 7;
    case '6': return third == 3 ? 8 : 9;        /* a minor chord's sixth is flat */
    case '8': return 12;
    case 'L': return -12;
    default: return 0;
    }
}

static void chord_cmd(char c)
{
    int i;
    if (c == 'T' || c == 'O') {
        for (i = 0; i < OM_NCHORD; i++) {
            if (chv[i].st != E_OFF)
                midi(0x81, chv[i].note, 0);
            chv[i].note = chord_n[i];
            chv[i].inc = note_inc(chord_n[i]);
            chv[i].z = 0.0f;
            chv[i].v = 1.0f;
            chv[i].st = c == 'T' ? E_DEC : E_REL;
            midi(0x91, chord_n[i], 90);
        }
    } else if (c == 'R' || c == 'N') {
        for (i = 0; i < OM_NCHORD; i++)
            if (chv[i].st != E_OFF)
                chv[i].st = c == 'R' ? E_REL : E_CUT;
    }
}

static void bass_cmd(char c, char which)
{
    if (c == 'T' || c == 'O') {
        bass_off = (int8_t)bass_off_for(which);
        bass_dec = BASS_VOICE[bass_sty].dec;
        if (bsv.st != E_OFF)
            midi(0x82, bsv.note, 0);
        bsv.note = (uint8_t)bass_note();
        bsv.inc = note_inc(bsv.note);
        bsv.z = 0.0f;
        bsv.v = 1.0f;
        bsv.st = c == 'T' ? E_SUS : E_BDEC;
        midi(0x92, bsv.note, 100);
    } else if ((c == 'R' || c == 'N') && bsv.st != E_OFF) {
        bsv.st = c == 'R' ? E_REL : E_CUT;
    }
}

/* the same bass note again, in the voice the rhythm gives now: a new rhythm's filter, decay and octave
 * take over a bass that is already ringing (its note can move an octave with the voice) */
static void bass_again(void)
{
    if (bsv.st == E_OFF)
        return;
    bass_dec = BASS_VOICE[bass_sty].dec;
    midi(0x82, bsv.note, 0);
    bsv.note = (uint8_t)bass_note();
    bsv.inc = note_inc(bsv.note);
    bsv.v = 1.0f;
    bsv.z = 0.0f;
    bsv.st = E_SUS;
    midi(0x92, bsv.note, 100);
}

/* ---- the arpeggiator (P_ARP*): the chord you hold, one note at a time. Its notes and their order
 * come from the chord now, so it follows a chord change and a transposition. */
static cv_t arv;                               /* its one voice */
static const float ARP_DIV[4] = {1.0f, 2.0f, 4.0f, 8.0f};   /* P_ARPRATE: a quarter to a 32nd note */
static float arp_left, arp_gate, arp_period = OM_SR * 60.0f / (116.0f * 2.0f);
static uint8_t arp_on, arp_run, arp_i;
static uint32_t arp_seed = 2463534242u;        /* the random pattern's */

static void arp_note(void)
{
    uint8_t t[OM_NCHORD];
    int i, j, n;
    for (i = 0; i < OM_NCHORD; i++) {          /* the chord's notes, low to high */
        uint8_t q = chord_n[i];
        for (j = i; j > 0 && t[j - 1] > q; j--)
            t[j] = t[j - 1];
        t[j] = q;
    }
    switch (par[P_ARPPAT]) {
    case OM_ARP_DOWN:
        n = t[OM_NCHORD - 1 - arp_i % OM_NCHORD];
        break;
    case OM_ARP_UPDN: {                        /* up, then down, without the same note twice */
        static const uint8_t W[4] = {0, 1, 2, 1};
        n = t[W[arp_i & 3u]];
        break;
    }
    case OM_ARP_RAND:
        arp_seed ^= arp_seed << 13;
        arp_seed ^= arp_seed >> 17;
        arp_seed ^= arp_seed << 5;
        n = t[arp_seed % OM_NCHORD];
        break;
    default:
        n = t[arp_i % OM_NCHORD];
        break;
    }
    arp_i = (uint8_t)(arp_i + 1u);
    if (arv.st != E_OFF)
        midi(0x81, arv.note, 0);
    arv.note = (uint8_t)n;
    arv.inc = note_inc(n);
    arv.pos = 0.0f;
    arv.z = 0.0f;
    arv.v = 1.0f;
    arv.st = E_SUS;
    om_arp_note = (uint8_t)n;
    midi(0x91, (uint32_t)n, 100);
    arp_gate = arp_period * (float)par[P_ARPLEN] * 0.01f;
}

static void arp_start(void)
{
    if (!arp_on)
        return;
    arp_run = 1;
    arp_i = 0;
    arp_left = 0.0f;                           /* the first note at once */
    arp_gate = 0.0f;
}

static void arp_stop(void)
{
    arp_run = 0;
    if (arv.st != E_OFF)
        arv.st = E_REL;
}

/* the chord changed: what sounds moves to it (the OM's chord and bass follow the buttons). The strings still
 * ringing keep their notes, or with Follow (om_strings) each goes on, legato, at the new chord's note for its
 * place on the plate */
static void retune(void)
{
    int i;
    om_voicing(root, type, par[P_TRANSPOSE], par[P_OCTAVE], harp_n, chord_n, &bass_n);
    for (i = 0; i < OM_NSTR; i++) {
        str_t *v = &str[i];
        om_str_note[i] = harp_n[i];
        if (follow && v->on && v->v > 0.0f && v->note != harp_n[i]) {   /* (a string in its last fade just ends) */
            int vel = (int)(v->v * 100.0f);
            midi(0x80, v->note, 0);
            str_note(v, harp_n[i]);
            midi(0x90, harp_n[i], (uint32_t)(vel < 1 ? 1 : vel));
        }
    }
    for (i = 0; i < OM_NCHORD; i++)
        if (chv[i].st != E_OFF && chv[i].note != chord_n[i]) {
            midi(0x81, chv[i].note, 0);
            chv[i].note = chord_n[i];
            chv[i].inc = note_inc(chord_n[i]);
            midi(0x91, chord_n[i], 90);
        }
    if (bsv.st != E_OFF && bsv.note != bass_note()) {
        midi(0x82, bsv.note, 0);
        bsv.note = (uint8_t)bass_note();
        bsv.inc = note_inc(bsv.note);
        midi(0x92, bsv.note, 100);
    }
    shim_rate = SHIM_HZ[((root + par[P_TRANSPOSE]) % 12 + 12) % 12] * 360.0f / OM_SR * S->shim_hz;
}

/* ---- rhythm */
typedef struct {
    uint32_t pos;
    uint8_t on;
} drum_t;
static drum_t drum[OM_NDRUM];
static int rh, rh_next, step, pulse;            /* pulse: MIDI clock, 0..5 within a step */
static float pulse_left, step_len;
static uint32_t ext_age;                         /* render calls since the last clock tick */
static const uint8_t GM_DRUM[OM_NDRUM] = {36, 75, 42, 51, 38};   /* BD, claves, closed hat, ride, snare */

/* ---- sequencer (REC) */
static uint8_t seq_take[OM_NSEQ];               /* a step: root * CH_NTYPES + type, or OM_SEQ_NONE */
static uint8_t seq_len, seq_count = 16, seq_on, seq_rec, seq_pos;
static uint8_t seq_at;                          /* the step that sounds now (REC writes there) */
static uint8_t seq_hold;                        /* the sequence's chord is sounding */

/* the arp's chord: the one you hold on the pad, or the sequence's. It runs as long as one of them
 * sounds, and its notes come from the chord now, so it follows a chord change of either. */
static void arp_hold(void)
{
    if (arp_on && (gate || seq_hold)) {
        if (!arp_run)
            arp_start();
    } else if (arp_run) {
        arp_stop();
    }
}

/* A new rhythm, from its first step. Its accompaniment takes over at once: a chord that is still
 * ringing (the pad's or the take's) sounds again in the new rhythm's bass voice, so the sound you hear
 * and the drums you hear are the same rhythm's. */
static void rhythm_take(int to)
{
    rh = to;
    om_steps = om_rhythm(rh)->len;
    if (!(gate || seq_hold))
        return;                                  /* nothing to accompany */
    if (par[P_ABC]) {
        bass_set(om_rhythm(rh)->bass_style);
        bass_again();
    }
    if (!arp_on && !gate)
        chord_cmd('T');                          /* (the pad's chord follows its rhythm's own line) */
    arp_hold();
}

static void seq_publish(void)                   /* what the screen shows (and the project saves) */
{
    int i;
    for (i = 0; i < OM_NSEQ; i++)
        om_seq_map[i] = seq_take[i];
    om_seq_len = seq_len;
    om_seq_count = seq_count;
    om_seq_on = seq_on;
    om_seq_rec = seq_rec;
    om_seq_pos = seq_pos;
}

static void tempo_set(void)
{
    step_len = OM_SR * 60.0f / ((float)par[P_TEMPO] * 4.0f);
    arp_period = OM_SR * 60.0f / ((float)par[P_TEMPO] * ARP_DIV[(unsigned)par[P_ARPRATE] < 4u ? par[P_ARPRATE] : 1]);
}

/* A step of the sequence: its chord takes over and rings until the next chord. The rhythm's own chord
 * and bass line strike it, exactly as they strike a chord held on the buttons, so the take sounds like
 * the pad in that rhythm. A rest leaves the sound alone, so the chord goes on to the next one. A chord
 * held on the buttons has the gate: the sequence leaves its sound alone and picks up again on the next
 * step after the buttons are let go. The arp takes the sequence's chord like the pad's. */
static void seq_step(void)
{
    uint8_t c;
    seq_at = seq_pos;
    if (gate)
        return;
    if (!seq_on) {
        if (seq_hold) {                          /* turned off mid-chord: let it go */
            seq_hold = 0;
            chord_cmd('R');
            bass_cmd('R', 'R');
            arp_hold();
        }
        return;
    }
    c = seq_take[seq_pos];
    if (c != OM_SEQ_NONE && c < 12u * CH_NTYPES) {
        root = c / CH_NTYPES;
        type = c % CH_NTYPES;
        retune();
        if (!par[P_ABC] && !arp_on)              /* without the accompaniment the chord just sounds; with
                                                  * it, the rhythm's own line strikes it (do_step) */
            chord_cmd('T');
        seq_hold = 1;
    }
    arp_hold();                                  /* the sequence's chord, not just the pad's */
}

static void do_step(void)
{
    const om_rhythm_t *r = om_rhythm(rh);
    uint8_t d = r->drum[step];
    int i;
    for (i = 0; i < OM_NDRUM; i++)
        if (d >> i & 1u) {
            drum[i].pos = 0;
            drum[i].on = 1;
            midi(0x99, GM_DRUM[i], 100);
            midi(0x89, GM_DRUM[i], 0);
        }
    om_drum_hit |= d;
    seq_step();                                   /* the sequence's chord first: the bass follows it */
    if ((gate || seq_hold) && par[P_ABC]) {       /* the rhythm's own line: on the pad's chord or the take's */
        char b = r->bass[step], c = r->chord[step];
        bass_set(r->bass_style);
        if (b != '-')                             /* (a rest leaves the note ringing, as on the pad) */
            bass_cmd(b, r->note[step]);
        if (!arp_on && c != '-')
            chord_cmd(c);
    }
    om_step = (uint8_t)step;
    seq_pos = (uint8_t)(seq_pos + 1 >= seq_count ? 0 : seq_pos + 1);
    om_seq_pos = seq_pos;
    if (++step >= r->len) {
        step = 0;
        if (rh_next != rh)                       /* a new rhythm starts on the bar */
            rhythm_take(rh_next);
    }
}

/* ---- reverb: Dattorro's plate (J. Dattorro, "Effect Design, Part 1", JAES 1997): a predelay, four
 * input diffusers, then a figure-eight tank of two halves, each a modulated allpass, a delay, a damping
 * lowpass, an allpass and a delay, feeding the other half. Stereo out from seven taps a side. The
 * paper's lengths are for 29761 Hz; DS() scales them to 44.1 kHz. */
#define DS(n) (((n) * 14818 + 5000) / 10000)          /* 44100 / 29761 */
#define PRE_N 442                                    /* 10 ms */
#define EXC DS(16)                                   /* the tank allpasses' modulation, samples */
enum { L_PRE, L_IN1, L_IN2, L_IN3, L_IN4, L_APL, L_D1L, L_AP2L, L_D2L, L_APR, L_D1R, L_AP2R, L_D2R, L_N };
static const int DL_LEN[L_N] = {PRE_N, DS(142), DS(107), DS(379), DS(277), DS(672) + EXC + 2, DS(4453), DS(1800),
                                DS(3720), DS(908) + EXC + 2, DS(4217), DS(2656), DS(3163)};
#define DL_TOTAL (PRE_N + DS(142) + DS(107) + DS(379) + DS(277) + DS(672) + DS(4453) + DS(1800) + DS(3720) + DS(908) + \
                  DS(4217) + DS(2656) + DS(3163) + 2 * (EXC + 2))
static float pl_buf[DL_TOTAL] OM_POOL;
typedef struct {
    float *b;
    int n, i;
} dl_t;
static dl_t dl[L_N];
static float pl_bw, pl_damp_l, pl_damp_r, pl_decay = 0.5f, pl_dd2 = 0.5f, lfo_s, lfo_c = 1.0f;

static inline float tap(const dl_t *d, int k)          /* the value written k samples ago, 1..n */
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
static inline float allpass_mod(dl_t *d, float len, float x, float g)   /* a fractional, moving length */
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
    pl_bw += 0.7f * (x - pl_bw);                     /* input bandwidth */
    x = allpass(&dl[L_IN1], DS(142), pl_bw, 0.75f);
    x = allpass(&dl[L_IN2], DS(107), x, 0.75f);
    x = allpass(&dl[L_IN3], DS(379), x, 0.625f);
    x = allpass(&dl[L_IN4], DS(277), x, 0.625f);
    {   /* the modulation: ~0.9 Hz, sine and cosine for the two halves */
        float s = lfo_s + 0.000128f * lfo_c, c = lfo_c - 0.000128f * s;
        lfo_s = s;
        lfo_c = c;
    }
    a = allpass_mod(&dl[L_APL], (float)DS(672) + (float)EXC * lfo_s, x + pl_decay * fb_l, -0.7f);
    push(&dl[L_D1L], a);
    b = tap(&dl[L_D1L], DS(4453));
    pl_damp_l += 0.62f * (b - pl_damp_l);
    b = allpass(&dl[L_AP2L], DS(1800), pl_damp_l * pl_decay, pl_dd2);
    push(&dl[L_D2L], b);
    a = allpass_mod(&dl[L_APR], (float)DS(908) + (float)EXC * lfo_c, x + pl_decay * fb_r, -0.7f);
    push(&dl[L_D1R], a);
    b = tap(&dl[L_D1R], DS(4217));
    pl_damp_r += 0.62f * (b - pl_damp_r);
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

/* ---- the sound */
/* A sound at once: the strings still ringing take its tone, the chord section its wave, and the
 * engine its ring, attack and second layer. */
static void apply_sound(int v)
{
    int i;
    if (v < 0)
        v = 0;
    if (v >= OM_NSOUND)
        v = OM_NSOUND - 1;
    S = &OM_SOUND[v];
    sus_rate = sus_base * S->decay;
    atk_k = S->attack > 0.0f ? 1.0f / (S->attack * OM_SR) : 1.0f;
    if (atk_k > 1.0f)
        atk_k = 1.0f;
    detune_fac = S->detune != 0.0f ? fm_exp2f(S->detune * (1.0f / 1200.0f)) : 1.0f;
    for (i = 0; i < OM_NSTR; i++)
        if (str[i].on)
            str_note(&str[i], str[i].note);         /* the new filter, and the detune */
    retune();                                        /* the chord's wave, and the shimmer's rate */
}

/* The chord section's own sound (or, with Follow, the plate's). Its chord wave is heard through a
 * filter set by the sound's bright; the section has no ring or second layer of its own. */
static void apply_chord_sound(int v)
{
    CS = (unsigned)v >= 1u && (unsigned)v <= (unsigned)OM_NSOUND ? &OM_SOUND[v - 1] : 0;
}

/* ---- parameters */
static void apply(int p, int v)
{
    const om_param_t *pi = &PARAMS[p];
    int i;
    if (v < pi->lo)
        v = pi->lo;
    if (v > pi->hi)
        v = pi->hi;
    par[p] = (int16_t)v;
    switch (p) {
    case P_VOICE1: v1 = (float)v * 0.01f; break;
    case P_VOICE2: v2 = (float)v * 0.01f; break;
    case P_SUSTAIN:
        sus_base = (1.0f / OM_SR) / (0.366f + 2.734f * (float)v * 0.01f);
        sus_rate = sus_base * S->decay;              /* the sound's ring, over the sustain's */
        break;
    case P_CHORD: cvol = (float)v * 0.01f; break;
    case P_RHYVOL: rvol = (float)v * 0.01f; break;
    case P_REVERB: rsend = (float)v * 0.01f * (float)v * 0.01f; break;
    case P_CREV: csend = (float)v * 0.01f * (float)v * 0.01f; break;
    case P_SPACE:                                 /* the plate's decay: a small room to a long hall */
        pl_decay = 0.35f + 0.55f * (float)v * 0.01f;
        pl_dd2 = fm_clampf(pl_decay + 0.15f, 0.25f, 0.5f);
        break;
    case P_TEMPO: case P_ARPRATE: tempo_set(); break;
    case P_ARPON:
        arp_on = (uint8_t)(v != 0);
        arp_hold();
        if (!arp_on && (gate || seq_hold))
            chord_cmd('T');                       /* the chord again, in place of the arp's notes */
        break;
    case P_RHYTHM:
        rh_next = v;
        if (!om_playing)
            rhythm_take(v);
        break;
    case P_TUNE:
        tunefac = fm_exp2f((float)v * (1.0f / 1200.0f));
        retune();
        break;
    case P_TRANSPOSE: case P_OCTAVE: retune(); break;
    case P_WIDTH:
        for (i = 0; i < OM_NSTR; i++) {           /* low strings left, high right */
            float p0 = ((float)i / 15.0f * 2.0f - 1.0f) * (float)v * 0.01f, a = (p0 + 1.0f) * (FM_PI / 4.0f);
            pan_l[i] = fm_cosf(a);
            pan_r[i] = fm_sinf(a);
        }
        break;
    case P_MIDI:
        if (!v)
            om_midi_out(0xB0, 123, 0);            /* all notes off, as it goes quiet */
        break;
    default: break;
    }
}

static void quiet(void)
{
    int i;
    for (i = 0; i < OM_NSTR; i++)
        str[i].on = 0;
    for (i = 0; i < OM_NCHORD; i++)
        chv[i].st = E_OFF;
    bsv.st = E_OFF;
    arv.st = E_OFF;
    arp_run = 0;
    for (i = 0; i < OM_NDRUM; i++)
        drum[i].on = 0;
    for (i = 0; i < 3; i++)
        om_midi_out(0xB0 | (uint32_t)i, 123, 0);
}

static void clear_(void *p, int n)                 /* (no libc in the firmware build) */
{
    unsigned char *b = (unsigned char *)p;
    while (n--)
        *b++ = 0;
}

void om_init(void)
{
    int i;
    for (i = 0; i < 360; i++) {
        float s = fm_sinf((float)(i + 125) * (FM_PI / 180.0f));
        sin3[i] = s == 0.0f ? 0.0f : (s > 0.0f ? 1.0f : -1.0f) * fm_powf(fm_fabsf(s), 0.6f);
    }
    plate_init();
    q_r = q_w = 0;
    shim_ph = 0.0f;
    /* boot starts from silence: no voice is left mid-ring by whatever ran before */
    for (i = 0; i < OM_NSTR; i++) {
        clear_(&str[i], (int)sizeof str[i]);
        om_str_level[i] = 0.0f;
        om_str_note[i] = 0;
    }
    for (i = 0; i < OM_NCHORD; i++)
        clear_(&chv[i], (int)sizeof chv[i]);
    clear_(&bsv, (int)sizeof bsv);
    clear_(&arv, (int)sizeof arv);
    arp_on = arp_run = arp_i = 0;
    arp_left = arp_gate = 0.0f;
    seq_hold = 0;
    for (i = 0; i < OM_NDRUM; i++)
        clear_(&drum[i], (int)sizeof drum[i]);
    om_chord_level = om_bass_level = 0.0f;
    om_drum_hit = om_playing = om_step = om_ext = 0;
    step = pulse = 0;
    om_steps = 32;
    for (i = 0; i < OM_NSEQ; i++)
        seq_take[i] = OM_SEQ_NONE;
    seq_len = seq_rec = seq_pos = seq_on = 0;
    seq_count = 16;
    seq_publish();
    root = 0;
    type = CH_MAJ;
    follow = 0;
    gate = 0;                                       /* boot starts with no chord held */
    S = &OM_SOUND[SND_HARP];
    CS = 0;                                         /* the chord follows the plate's sound (Follow) */
    sus_base = (1.0f / OM_SR) / 0.366f;             /* P_SUSTAIN sets it for real, below */
    for (i = 0; i < P_NPARAMS; i++)
        apply(i, PARAMS[i].def);
    apply_sound(SND_HARP);                          /* the harp's ring, attack and waves */
    retune();
}

/* the rhythm's clock: a step every 6 pulses. From its own tempo (pulse_left) or from MIDI clock in */
static void clock_pulse(void)
{
    if (pulse == 0)
        do_step();
    if (!om_ext)
        midi(0xF8, 0, 0);
    if (++pulse >= 6)
        pulse = 0;
}

static void play_start(int from_top)
{
    if (from_top) {
        rh = rh_next;
        om_steps = om_rhythm(rh)->len;
        step = 0;
        pulse = 0;
        seq_pos = 0;
        seq_at = 0;
        om_seq_pos = 0;
    }
    pulse_left = 0.0f;
    om_playing = 1;
    if (!om_ext)
        midi(from_top ? 0xFA : 0xFB, 0, 0);
}

static void play_stop(void)
{
    om_playing = 0;
    seq_rec = 0;                                 /* a take ends with the rhythm */
    if (!om_ext)
        midi(0xFC, 0, 0);
    seq_hold = 0;
    if (!gate) {                                 /* a chord held on the buttons keeps sounding */
        chord_cmd('R');
        bass_cmd('R', 'R');
    }
    arp_hold();
    seq_publish();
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
        case C_CHORD:
            root = a % 12;
            type = b < CH_NTYPES ? b : 0;
            retune();
            if (seq_rec && om_playing) {         /* REC: the chord lands on the nearest step */
                int at = seq_at;
                if (pulse >= 3 && at > 0)        /* in the step's second half: the one that has just gone */
                    at--;
                seq_take[at] = (uint8_t)(root * CH_NTYPES + type);
                if (at + 1 > seq_len)
                    seq_len = (uint8_t)(at + 1);
                seq_publish();
            }
            break;
        case C_GATE:
            gate = a;
            seq_hold = 0;                         /* the pad's chord, not the sequence's */
            if (!(om_playing && par[P_ABC])) {    /* by hand: the chord sounds while the pad is down */
                if (!arp_on)
                    chord_cmd(a ? 'T' : 'R');     /* (with the arp, its notes take the chord's place) */
                bass_off = 0;
                bass_set(OM_BASS_ROUND);
                bass_cmd(a ? 'T' : 'R', 'R');
            } else if (!a) {
                chord_cmd('R');
                bass_cmd('R', 'R');
            }
            arp_hold();                            /* the pad's chord, or the sequence's again */
            break;
        case C_STRUM:
            if (a < OM_NSTR)
                strum(a);
            break;
        case C_PLAY:
            if (a && !om_playing)
                play_start(1);
            else if (!a && om_playing)
                play_stop();
            break;
        case C_STRINGS:
            follow = (uint8_t)(a != 0);
            break;
        case C_SOUND:
            apply_sound(a);
            break;
        case C_CSOUND:
            apply_chord_sound(a);
            break;
        case C_SEQPLAY:
            seq_on = (uint8_t)(a != 0);
            if (seq_on) {
                seq_pos = 0;
                om_seq_pos = 0;
            } else if (seq_hold) {                /* off mid-chord: its chord and bass let go */
                seq_hold = 0;
                if (!gate) {
                    chord_cmd('R');
                    bass_cmd('R', 'R');
                }
            }
            arp_hold();
            seq_publish();
            break;
        case C_SEQCOUNT:
            seq_count = (uint8_t)(a < 1 ? 1 : a > OM_NSEQ ? OM_NSEQ : a);
            if (seq_pos >= seq_count)
                seq_pos = 0;
            if (seq_len > seq_count)                  /* a shorter sequence keeps what fits */
                seq_len = seq_count;
            seq_publish();
            break;
        case C_SEQREC:
            if (a) {                                  /* from the top, the rhythm running: what is
                                                       * already there stays until a chord replaces it */
                seq_rec = 1;
                seq_on = 1;
                play_start(1);
            } else {
                seq_rec = 0;
            }
            seq_publish();
            break;
        case C_SEQPUT:
            if (a >= 0 && a < OM_NSEQ) {
                seq_take[a] = b < 0 ? OM_SEQ_NONE
                                    : (uint8_t)((b / CH_NTYPES) % 12 * CH_NTYPES + b % CH_NTYPES);
                if (b >= 0 && a + 1 > seq_len)
                    seq_len = (uint8_t)(a + 1);
                seq_publish();
            }
            break;
        case C_SEQCLR:
            {
                int i;
                for (i = 0; i < OM_NSEQ; i++)
                    seq_take[i] = OM_SEQ_NONE;
            }
            seq_len = 0;
            if (seq_hold) {                       /* nothing left to hold: let the sound go */
                seq_hold = 0;
                if (!gate) {
                    chord_cmd('R');
                    bass_cmd('R', 'R');
                }
                arp_hold();
            }
            seq_publish();
            break;
        case C_SEQLOAD:
            {
                int i;
                for (i = 0; i < OM_NSEQ; i++)
                    seq_take[i] = seq_in[i];
            }
            seq_len = seq_in_len;
            seq_count = seq_in_count;
            seq_on = seq_in_on;
            seq_pos = 0;
            seq_publish();
            break;
        case C_CLOCK:
            om_ext = 1;                             /* a clock message: someone else leads */
            ext_age = 0;
            if (a == OM_CLK_TICK) {
                if (om_playing)
                    clock_pulse();
            } else if (a == OM_CLK_START) {
                play_start(1);
            } else if (a == OM_CLK_CONTINUE) {
                if (!om_playing)
                    play_start(0);
            } else if (om_playing) {
                play_stop();
            }
            break;
        case C_PANIC:
            quiet();
            break;
        }
    }
}

/* ------------------------------------------------------------- render --- */
#define BLK 256
static float mixl[BLK], mixr[BLK], send[BLK];

static void render_strings(uint32_t n)
{
    const om_sound_t *s = S;
    const int det = s->detune != 0.0f;
    const float ak = atk_k;
    const float g1 = v1 * (1.0f - 0.5f * v2) * 1.2f,
                g2 = v2 * (1.0f - 0.5f * v1) * 0.85f * 1.2f;
    int i;
    for (i = 0; i < OM_NSTR; i++) {
        str_t *v = &str[i];
        float pos = v->pos, pos2 = v->pos2, a = v->a, y1 = v->y1, y2 = v->y2, e = v->v, g = v->g, c = v->c,
              m = v->m;
        const float *w1 = s->w1[v->lev], *w2 = s->w2[v->lev], *w3 = s->w3[v->lev];
        const float inc = v->inc, inc2 = v->inc2, gl = pan_l[i], gr = pan_r[i];
        uint32_t j;
        if (!v->on) {
            om_str_level[i] = 0.0f;
            continue;
        }
        for (j = 0; j < n; j++) {
            float x1, x2, o;
            if (!(j & 15u)) {                       /* every 16 samples: the filter and the shimmer */
                float c96 = (0.15f + 0.85f * e) * v->k;
                int ph = (int)shim_ph + v->shim_off;
                c = 1.0f - fm_exp2f(2.1768707f * fm_log2f(1.0f - c96));   /* 96 kHz coefficient at 44.1 */
                m = (0.61f + 0.61f * sin3[ph % 360]) * v->modamt * s->shim;
            }
            x1 = wave(w1, pos);
            if (m != 0.0f)                          /* the shimmer, or a detuned second layer */
                x1 += wave(w2, det ? pos2 : pos) * m;
            x2 = wave(w3, pos);
            y1 += c * (x1 - y1);
            y2 += c * (x2 - y2);
            g += 0.05f * (e - g);
            if (a < 1.0f) {                         /* the sound's attack */
                a += (1.0f - a) * ak;
                if (a > 1.0f)
                    a = 1.0f;
            }
            o = (y1 * g1 + y2 * g2) * g * a;
            mixl[j] += o * gl;
            mixr[j] += o * gr;
            send[j] += o * rsend;
            pos = adv(pos, inc);
            if (det)
                pos2 = adv(pos2, inc2);
            e -= sus_rate * (0.34f + 8.5f * e * e * e);
            if (e <= 0.0f) {
                e = 0.0f;
                if (g < 1e-4f) {
                    v->on = 0;
                    midi(0x80, v->note, 0);
                    break;
                }
            }
        }
        v->pos = pos;
        v->pos2 = det ? pos2 : pos;
        v->a = a;
        v->y1 = fm_flush(y1);
        v->y2 = fm_flush(y2);
        v->v = e;
        v->g = g;
        v->c = c;
        v->m = m;
        om_str_level[i] = v->on ? e : 0.0f;
    }
    shim_ph += shim_rate * (float)n;
    while (shim_ph >= 360.0f)
        shim_ph -= 360.0f;
}

static float env_step(cv_t *v, int bass)
{
    switch (v->st) {
    case E_DEC:
        v->v -= (1.0f / OM_SR) / 0.333f;
        if (v->v <= 0.95f) {
            v->v = 0.95f;
            v->st = E_SUS;
        }
        break;
    case E_BDEC:
        v->v -= (1.0f / OM_SR) / (1.222f * bass_dec);
        if (v->v <= 0.95f) {
            v->v = 0.95f;
            v->st = E_REL;
        }
        break;
    case E_REL:
        v->v -= bass ? (1.0f / OM_SR) / (0.333f * bass_dec) * (0.5f + v->v) : (1.0f / OM_SR) / 0.18f;
        break;
    case E_CUT:
        v->v -= (1.0f / OM_SR) / 0.004f;
        break;
    default:
        break;
    }
    if (v->v <= 0.0f) {
        v->v = 0.0f;
        if (v->g < 1e-4f) {
            v->st = E_OFF;
            midi(bass ? 0x82 : 0x81, v->note, 0);
        }
    }
    return v->v;
}

static void render_chord(uint32_t n)
{
    int i;
    uint32_t j;
    const om_sound_t *cs = CS ? CS : S;            /* the chord section's sound */
    const float *cw = cs->cw;
    const float gc = 0.4f * cvol * 0.7071f, gb = cvol * 0.7071f;
    /* the sound's brightness is its filter here too: the chord register is low, so the cutoff is
     * about 3 kHz wide open and under 800 Hz for the Moog. Without it every rich wave sounds alike. */
    float cf = 0.08f + 0.22f * (cs->bright - 0.4f);
    float lvl = 0.0f;
    if (cf < 0.05f)
        cf = 0.05f;
    if (cf > 0.45f)
        cf = 0.45f;
    for (i = 0; i < OM_NCHORD; i++) {
        cv_t *v = &chv[i];
        if (v->st == E_OFF)
            continue;
        for (j = 0; j < n && v->st != E_OFF; j++) {
            float e = env_step(v, 0), o;
            v->g += 0.05f * (e - v->g);
            v->z += cf * (wave(cw, v->pos) - v->z);
            o = v->z * v->g * gc;
            mixl[j] += o;
            mixr[j] += o;
            send[j] += o * csend;
            v->pos = adv(v->pos, v->inc);
        }
        lvl = fm_maxf(lvl, v->v);
    }
    om_chord_level = lvl;
    if (bsv.st != E_OFF) {
        const bass_voice_t *bv = &BASS_VOICE[bass_sty];
        cv_t *v = &bsv;
        for (j = 0; j < n && v->st != E_OFF; j++) {
            float e = env_step(v, 1), o;
            v->g += 0.05f * (e - v->g);
            o = wave(OM_WAVE_BASS_BASE, v->pos) + wave(OM_WAVE_BASS_MOD, v->pos) * bv->h2 * (1.0f - e * e);
            v->z += bv->cut * (o - v->z);          /* the voice's filter: a dub is dark, a slap open */
            o = v->z * v->g * gb * bv->lvl;
            mixl[j] += o;
            mixr[j] += o;
            send[j] += o * csend * 0.5f;               /* a little: a wet bass muddies */
            v->pos = adv(v->pos, v->inc);
        }
    }
    om_bass_level = bsv.st != E_OFF ? bsv.v : 0.0f;
}

/* the arpeggiator's one note: the chord's sound and filter, its own length */
static void render_arp(uint32_t n)
{
    const om_sound_t *cs = CS ? CS : S;
    const float *cw = cs->cw;
    const float gc = 0.4f * cvol * 0.7071f;
    float cf = 0.08f + 0.22f * (cs->bright - 0.4f);
    cv_t *v = &arv;
    uint32_t j;
    if (v->st == E_OFF) {
        om_arp_level = 0.0f;
        return;
    }
    if (cf < 0.05f)
        cf = 0.05f;
    if (cf > 0.45f)
        cf = 0.45f;
    for (j = 0; j < n && v->st != E_OFF; j++) {
        float e, o;
        if (arp_gate > 0.0f && (arp_gate -= 1.0f) <= 0.0f && v->st == E_SUS)
            v->st = E_CUT;                        /* the note's length is up */
        e = env_step(v, 0);
        v->g += 0.05f * (e - v->g);
        v->z += cf * (wave(cw, v->pos) - v->z);
        o = v->z * v->g * gc;
        mixl[j] += o;
        mixr[j] += o;
        send[j] += o * csend;
        v->pos = adv(v->pos, v->inc);
    }
    om_arp_level = v->st != E_OFF ? v->v : 0.0f;
}

static void render_drums(uint32_t n)
{
    int i;
    uint32_t j;
    const float g = rvol * (1.0f / 32768.0f) * 0.7071f;
    for (i = 0; i < OM_NDRUM; i++) {
        drum_t *d = &drum[i];
        const int16_t *w = OM_DRUM[i];
        uint32_t len = OM_DRUM_LEN[i];
        if (!d->on)
            continue;
        for (j = 0; j < n; j++) {
            float o;
            if (d->pos >= len) {
                d->on = 0;
                break;
            }
            o = (float)w[d->pos++] * g;
            mixl[j] += o;
            mixr[j] += o;
        }
    }
}

static void render_chunk(int32_t *out, uint32_t n, float gain)
{
    uint32_t j;
    for (j = 0; j < n; j++)
        mixl[j] = mixr[j] = send[j] = 0.0f;
    render_strings(n);
    render_chord(n);
    render_arp(n);
    render_drums(n);
    for (j = 0; j < n; j++) {
        float wl, wr, l, r;
        reverb(send[j] * 0.5f, &wl, &wr);
        l = (mixl[j] + wl) * 0.42f * gain;
        r = (mixr[j] + wr) * 0.42f * gain;
        out[2 * j] = (int32_t)(fm_tanhf(l) * 8300000.0f);
        out[2 * j + 1] = (int32_t)(fm_tanhf(r) * 8300000.0f);
    }
}

void om_render(int32_t *out, uint32_t n, uint32_t gain_q12)
{
    const float gain = (float)gain_q12 * (1.0f / 4096.0f) * 2.0f;
    drain();
    if (om_ext && ++ext_age > 100u)                /* ~0.6 s without a tick: back to its own tempo */
        om_ext = 0;
    while (n) {
        uint32_t k = n > BLK ? BLK : n;
        if (om_playing && !om_ext) {
            if (pulse_left <= 0.0f) {
                clock_pulse();
                pulse_left += step_len * (1.0f / 6.0f);
            }
            if ((float)k > pulse_left)
                k = (uint32_t)pulse_left + 1u;
            if (k > n)
                k = n;
            pulse_left -= (float)k;
        }
        if (arp_run) {                           /* its own clock: the tempo, and the rate */
            if (arp_left <= 0.0f) {
                arp_note();
                arp_left += arp_period;
            }
            if ((float)k > arp_left)
                k = (uint32_t)arp_left + 1u;
            if (k > n)
                k = n;
            arp_left -= (float)k;
        }
        render_chunk(out, k, gain);
        out += 2 * k;
        n -= k;
    }
}
