/* SPDX-License-Identifier: GPL-3.0-only */
/* The instrument (dsp/omni.c) on its own: the strum plate's voicing against the OM-108 owner's
 * manual (p.49), the chord and bass registers, envelopes that end, the rhythm's timing, and an output
 * that stays finite and inside full scale with everything playing at once. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "omni.h"

static int bad, midi_n, str_on = -1, str_off = -1;   /* the strings' (channel 1) last note on and off */
static int bass_on = -1;                                /* the bass's (channel 3) last note on */
static int chord_hits, bass_hits;                       /* how many chord notes and bass notes started */
static uint8_t str_offs[128];                           /* the strings' notes turned off */
void om_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    if (st == 0x90 && d2)
        str_on = (int)d1;
    else if (st == 0x80)
        str_offs[str_off = (int)d1 & 127] = 1;
    else if (st == 0x91 && d2)
        chord_hits++;
    else if (st == 0x92 && d2) {
        bass_on = (int)d1 & 127;
        bass_hits++;
    }
    midi_n++;
}

static void check(const char *what, int ok)
{
    printf("%-58s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}

static int32_t buf[2 * 256];
static float peak;
static int finite_ok = 1;
static void run(int blocks)
{
    int b, i;
    for (b = 0; b < blocks; b++) {
        om_render(buf, 256, 4096);
        for (i = 0; i < 512; i++) {
            float x = (float)buf[i] / 8388608.0f;
            if (!(x == x))
                finite_ok = 0;
            if (fabsf(x) > peak)
                peak = fabsf(x);
        }
    }
}

/* the next frames, kept (for comparing two settings sample by sample) */
static void render_into(int32_t *dst, int frames)
{
    int done = 0;
    while (done < frames) {
        int k = frames - done > 256 ? 256 : frames - done, i;
        om_render(buf, (uint32_t)k, 4096);
        for (i = 0; i < 2 * k; i++) {
            float x = (float)buf[i] / 8388608.0f;
            if (!(x == x))
                finite_ok = 0;
            if (fabsf(x) > peak)
                peak = fabsf(x);
            dst[2 * done + i] = buf[i];
        }
        done += k;
    }
}

/* run until the rhythm reaches a step, and stop a block into it, so its commands have played */
static void run_to_step(int target)
{
    int i, last = om_step;
    for (i = 0; i < 4 * OM_NSEQ * 40; i++) {
        run(1);
        if (om_step == target && last != target)
            break;
        last = om_step;
    }
    run(1);
}

/* the chord section alone (no plate, no drums), its own sound or the plate's: its energy over 16384
 * frames (a phase cannot line two settings up, a level can) */
static double chord_rms(int cs)
{
    static int32_t a[2 * 16384];
    double s = 0.0;
    int i;
    om_init();
    om_set(P_MIDI, 0);
    om_set(P_VOICE1, 0);
    om_set(P_VOICE2, 0);
    om_set(P_REVERB, 0);
    om_set(P_CREV, 0);
    om_set(P_CHORD, 25);                         /* (low: the soft clip would make the level depend on phase) */
    om_sound(2);                                 /* Strings */
    om_chord_sound(cs);
    om_chord(0, CH_MAJ);
    om_gate(1);
    render_into(a, 16384);
    for (i = 0; i < 2 * 16384; i++)
        s += (double)a[i] * (double)a[i];
    return s / (2.0 * 16384.0);                          /* a level: the same sound is the same level */
}

int main(void)
{
    uint8_t h[OM_NSTR], c[OM_NCHORD], bass;
    /* the manual's C major, zones 1..13: C4 E4 G3 | C5 E5 G4 | C6 E6 G5 | C7 E7 G6 | C8. OMNI's 16 keys
     * add a group below (octave 0), so the manual's zones are OMNI's strings 3..15 */
    static const uint8_t C_OM[13] = {60, 64, 55, 72, 76, 67, 84, 88, 79, 96, 100, 91, 108};
    om_voicing(0, CH_MAJ, 0, 0, h, c, &bass);
    check("C major: strings 3..15 are the OM-108's 13 zones", !memcmp(h + 3, C_OM, 13));
    check("C major: strings 0..2 are the group below (C3 E3 G2)", h[0] == 48 && h[1] == 52 && h[2] == 43);
    check("C major: chord C4 E4 G3 (the F#3..F4 window), bass C2", c[0] == 60 && c[1] == 64 && c[2] == 55 && bass == 36);
    om_voicing(7, CH_MAJ, 0, 0, h, c, &bass);
    check("G major: zone 1 is G3 B3 D4 (manual), bass G2", c[0] == 55 && c[1] == 59 && c[2] == 62 && bass == 43);
    om_voicing(0, CH_7, 0, 0, h, c, &bass);
    check("C7 is a triad without its fifth: C E Bb", c[0] == 60 && c[1] == 64 && c[2] == 58);
    om_voicing(0, CH_MAJ, 2, 1, h, c, &bass);
    check("transpose +2, octave +1: D, a group up", h[0] == 62 && c[0] == 62 && bass == 38);
    {
        int i, ok = 1;
        for (i = 0; i < 12 && ok; i++) {
            int t;
            for (t = 0; t < CH_NTYPES; t++) {
                int k;
                om_voicing(i, t, 0, 0, h, c, &bass);
                for (k = 0; k < OM_NSTR; k++)
                    ok &= h[k] >= 42 && h[k] <= 113;
                for (k = 0; k < OM_NCHORD; k++)
                    ok &= c[k] >= 54 && c[k] <= 65;
                ok &= bass >= 36 && bass <= 47;
            }
        }
        check("every chord: strings F#2..F8, chord F#3..F4, bass C2..B2", ok);
    }

    om_init();
    om_chord(0, CH_MAJ);
    om_strum(0);
    run(2);
    check("a pluck sounds", om_str_level[0] > 0.5f);
    run(44100 / 256 * 8);
    check("a pluck ends (sustain 50: within 8 s)", om_str_level[0] == 0.0f);
    om_set(P_SUSTAIN, 0);
    om_strum(5);
    run(44100 / 256);
    check("sustain 0: gone within 1 s", om_str_level[5] == 0.0f);

    om_gate(1);
    run(10);
    check("a chord button held: the chord and its bass sound", om_chord_level > 0.9f && om_bass_level > 0.9f);
    om_gate(0);
    run(44100 / 256);
    check("let go: both end within 1 s", om_chord_level == 0.0f && om_bass_level == 0.0f);

    {   /* the rhythm: Rock 1 at 120 BPM is a 16th every 5512.5 samples; 32 steps in 4 s */
        int n = 0, last = -1, b;
        om_set(P_TEMPO, 120);
        om_set(P_RHYTHM, 0);
        om_play(1);
        for (b = 0; b < 4 * 44100 / 256; b++) {
            run(1);
            if (om_step != last) {
                n++;
                last = om_step;
            }
        }
        check("Rock 1 at 120: 32 steps (+-1) in 4 s", n >= 31 && n <= 33);
        om_play(0);
        run(2);
        check("stop", !om_playing);
    }
    {   /* the sounds: each one plays the plate and the chord section, and stays inside full scale */
        int s;
        char what[72];
        for (s = 0; s < OM_NSOUND; s++) {
            om_init();
            om_sound(s);
            om_set(P_MIDI, 0);
            om_chord(0, CH_MAJ);
            om_strum(4);
            om_gate(1);
            run(20);
            snprintf(what, sizeof what, "sound %d (%s): the plate and the chord sound", s, om_sound_name(s));
            check(what, om_str_level[4] > 0.3f && om_chord_level > 0.5f);
            peak = 0.0f;
            run(44100 / 256 / 2);
            check("  and the output is finite, below full scale", finite_ok && peak > 0.02f && peak < 1.0f);
            om_gate(0);
            run(2);
        }
        check("every sound has a name (the harp first)", om_sound_name(0)[0] && !strcmp(om_sound_name(0), "Harp"));
        check("a sound past the list is the harp", !strcmp(om_sound_name(99), "Harp"));
    }
    {   /* the chord section's own sound (om_chord_sound): Follow is the plate's, a sound changes it */
        double f = chord_rms(OM_CSOUND_FOLLOW), s = chord_rms(2 + 1), o = chord_rms(1 + 1), p = chord_rms(99);
        check("a chord sounds", f > 1e3);
        check("the chord follows the plate's sound (Follow = that sound)", fabs(s - f) < 0.01 * f);
        check("a chord sound of its own: the chord changes", fabs(o - f) > 0.05 * f);
        check("a chord sound past the list is Follow", fabs(p - f) < 0.01 * f);
    }
    {   /* the rhythms: the OM-84's ten, then the extras; each one a name and 32 playable steps, and an
         * auto bass line of its own (the voice it plays with, and its note at each bass trigger) */
        int i, k, n = om_param_info(P_RHYTHM)->hi + 1, ok = n == 33, voices = 0, uniq = 0;
        char sig[33][36];
        for (i = 0; i < n; i++) {
            const om_rhythm_t *r = om_rhythm(i);
            int len = r->len, p = 0,
                good = r->name[0] != 0 && len > 0 && len <= 32 && strlen(r->bass) == (size_t)len &&
                       strlen(r->chord) == (size_t)len && strlen(r->note) == (size_t)len &&
                       r->bass_style < OM_BASS_NSTYLE;
            for (k = 0; k < len && good; k++)
                good = strchr("-TRON", r->bass[k]) != 0 && strchr("-TRON", r->chord[k]) != 0 &&
                       strchr("R34568L", r->note[k]) != 0 && r->drum[k] < 32;
            if (!good)
                printf("  (rhythm %d: \"%s\" is not playable)\n", i, r->name);
            ok &= good;
            voices |= 1 << r->bass_style;
            sig[i][p++] = (char)('0' + r->bass_style);
            for (k = 0; k < len; k++)
                if (r->bass[k] == 'T' || r->bass[k] == 'O')
                    sig[i][p++] = r->note[k];
            sig[i][p] = 0;
        }
        for (i = 0; i < n; i++) {
            int j, same = 0;
            for (j = 0; j < i; j++)
                if (!strcmp(sig[i], sig[j])) {
                    printf("  (\"%s\" and \"%s\" share an auto bass line)\n", om_rhythm(j)->name, om_rhythm(i)->name);
                    same = 1;
                }
            uniq += !same;
        }
        check("ten OM-84 rhythms and twenty-three more, each playable", ok);
        check("every rhythm has an auto bass of its own", uniq == n);
        check("the auto bass plays all eight voices", voices == (1 << OM_BASS_NSTYLE) - 1);
        check("the extras keep the OM-84's numbers (10 is Pop)", !strcmp(om_rhythm(10)->name, "Pop"));
        check("a rhythm past the list is the first", !strcmp(om_rhythm(99)->name, om_rhythm(0)->name));
    }
    {   /* the auto bass sounds while the pad is held, in the rhythm's own voice: the dub an octave down */
        int i, idx = -1;
        for (i = 0; i < 33; i++)
            if (!strcmp(om_rhythm(i)->name, "Reggae"))
                idx = i;
        om_init();
        om_set(P_RHYTHM, idx);
        om_set(P_TEMPO, 120);
        om_chord(0, CH_MAJ);
        bass_on = -1;
        om_gate(1);
        om_play(1);
        run(20);
        check("the auto bass sounds with the pad held", om_bass_level > 0.2f);
        check("Reggae's dub bass is an octave below the root (C2 - 12 = C1)", bass_on == 24);
        om_gate(0);
        om_play(0);
        run(2);
    }
    {   /* an extra rhythm plays in time: the last one at 120 BPM, 32 steps in 4 s */
        int n = 0, last = -1, b, idx = om_param_info(P_RHYTHM)->hi;
        om_init();
        om_set(P_TEMPO, 120);
        om_set(P_RHYTHM, idx);
        om_play(1);
        for (b = 0; b < 4 * 44100 / 256; b++) {
            run(1);
            if (om_step != last) {
                n++;
                last = om_step;
            }
        }
        check("the last rhythm at 120: 32 steps (+-1) in 4 s", n >= 31 && n <= 33);
        om_play(0);
        run(2);
        check("stop", !om_playing);
    }
    {   /* the sequencer: a take's chords play in step, at the rhythm's clock */
        static const uint8_t take[4] = {(uint8_t)(0 * CH_NTYPES + CH_MAJ), (uint8_t)(5 * CH_NTYPES + CH_MAJ), OM_SEQ_NONE,
                                        OM_SEQ_NONE};
        om_init();
        om_set(P_MIDI, 0);
        om_set(P_TEMPO, 120);
        om_seq_load(take, 4, 4, 1);
        om_play(1);
        run(1);
        check("sequencer: step 0 plays the take's C", om_str_note[0] == 48);
        run(30);                                       /* ~1.4 steps: step 1, the F */
        check("sequencer: step 1 plays F, with the rhythm", om_str_note[0] == 53);
        om_play(0);
        run(2);
        om_seq_steps(2);
        run(1);
        check("sequencer: a shorter sequence keeps its steps", om_seq_count == 2 && om_seq_len <= 2);
    }
    {   /* REC: the chords played land on the steps they were played on, and the take plays back */
        om_init();
        om_set(P_MIDI, 0);
        om_set(P_TEMPO, 120);
        om_seq_steps(4);
        om_seq_record(1);                              /* from the top, the rhythm running */
        run(1);
        check("REC: the rhythm runs", om_playing && om_seq_rec);
        om_chord(0, CH_MAJ);                           /* step 0 */
        run(1);
        run(25);                                       /* past step 1 */
        om_chord(5, CH_MAJ);                           /* step 2 */
        run(1);
        om_seq_record(0);
        run(2);
        check("REC: two steps in the take", om_seq_len == 2);
        check("REC: step 0 is C, step 1 the F", om_seq_map[0] == 0 * CH_NTYPES + CH_MAJ &&
                                                om_seq_map[1] == 5 * CH_NTYPES + CH_MAJ);
        om_play(0);
        run(2);
        om_play(1);                                    /* from the top again */
        run(1);
        check("the take plays back: C at step 0", om_str_note[0] == 48);
        run(30);                                       /* ~1.4 steps: step 1, the F */
        check("the take plays back: F at step 1", om_str_note[0] == 53);
    }
    {   /* the take is not lost by accident: REC overdubs, and one step can be written or cleared */
        static const uint8_t take[4] = {(uint8_t)(0 * CH_NTYPES + CH_MAJ), (uint8_t)(5 * CH_NTYPES + CH_MAJ), OM_SEQ_NONE,
                                        OM_SEQ_NONE};
        om_init();
        om_set(P_MIDI, 0);
        om_set(P_TEMPO, 120);
        om_seq_load(take, 2, 4, 0);
        om_seq_record(1);
        run(1);
        check("REC overdubs: the old steps are still there",
              om_seq_len == 2 && om_seq_map[0] == 0 * CH_NTYPES + CH_MAJ &&
                  om_seq_map[1] == 5 * CH_NTYPES + CH_MAJ);
        om_seq_record(0);
        run(2);
        om_seq_put(0, -1);
        run(1);
        check("a step cleared by hand", om_seq_map[0] == OM_SEQ_NONE);
        om_seq_put(0, 2 * CH_NTYPES + CH_MIN);
        run(1);
        check("a chord written to one step", om_seq_map[0] == 2 * CH_NTYPES + CH_MIN);
    }
    {   /* a held chord has the gate: the sequence keeps its hands off, then plays on */
        static const uint8_t take[4] = {(uint8_t)(0 * CH_NTYPES + CH_MAJ), (uint8_t)(5 * CH_NTYPES + CH_MAJ),
                                        (uint8_t)(0 * CH_NTYPES + CH_MAJ), (uint8_t)(5 * CH_NTYPES + CH_MAJ)};
        om_init();
        om_set(P_MIDI, 0);
        om_set(P_TEMPO, 120);
        om_seq_load(take, 4, 4, 1);
        om_play(1);
        run(1);
        om_chord(7, CH_MAJ);                           /* G */
        om_gate(1);
        run(1);
        run(40);                                       /* more than a step */
        check("a held chord: the sequence does not change it", om_str_note[0] == 43);
        om_gate(0);
        run(40);                                       /* the next step takes over again */
        check("released: the sequence plays again", om_str_note[0] != 43);
    }
    {   /* the arpeggiator: the chord you hold, one note at a time, in its pattern and length */
        om_init();
        om_set(P_TEMPO, 120);
        om_set(P_ARPRATE, 2);                  /* a 16th: 5512 samples */
        om_set(P_ARPLEN, 20);                  /* a fifth of it */
        om_set(P_ARPON, 1);
        om_chord(0, CH_MAJ);
        om_gate(1);
        run(2);
        check("the arp plays the chord's lowest note at once", om_arp_level > 0.5f && om_arp_note == 55);
        check("  and the held chord does not sound under it", om_chord_level == 0.0f);
        run(22);
        check("the arp goes up (C4)", om_arp_note == 60 && om_arp_level > 0.5f);
        run(22);
        check("and on up (E4)", om_arp_note == 64);
        run(22);
        check("then starts again at the lowest", om_arp_note == 55);
        om_gate(0);
        run(1);
        om_gate(1);
        run(2);
        check("a short note sounds", om_arp_level > 0.5f);
        run(8);
        check("a 20% note has ended before the next one", om_arp_level == 0.0f);
        om_set(P_ARPLEN, 100);
        om_gate(0);
        run(1);
        om_gate(1);
        run(8);
        check("a 100% note holds until the next", om_arp_level > 0.5f);
        om_set(P_ARPPAT, OM_ARP_UPDN);
        om_gate(0);
        run(1);
        om_gate(1);
        run(2);
        run(22);
        run(22);
        run(22);
        check("Up-Dn: low, middle, high, middle", om_arp_note == 60);
        om_set(P_ARPPAT, OM_ARP_DOWN);
        om_gate(0);
        run(1);
        om_gate(1);
        run(2);
        check("Down: the highest note first", om_arp_note == 64);
        om_gate(0);
        run(40);                               /* its last note fades out */
        om_set(P_ARPON, 0);
        om_gate(1);
        run(4);
        check("arp off: no arp note, the held chord again", om_arp_level == 0.0f && om_chord_level > 0.5f);
        om_gate(0);
        run(2);
    }
    {   /* the sequence's chords: the rhythm's auto bass follows them (the note for its step) */
        uint8_t take[4];
        int i, c, f;
        for (i = 0; i < 2; i++) {
            int root = i ? 5 : 0, k;
            for (k = 0; k < 4; k++)
                take[k] = (uint8_t)(root * CH_NTYPES + CH_MAJ);
            om_init();
            om_set(P_MIDI, 1);
            om_set(P_TEMPO, 120);
            bass_on = -1;
            om_seq_load(take, 4, 4, 1);
            om_play(1);
            run(1);
            if (i)
                f = bass_on;
            else
                c = bass_on;
            om_play(0);
            run(2);
        }
        check("the sequence's bass plays the take's chord", c >= 0 && f >= 0 && (f - c + 120) % 12 == 5);
        om_seq_clear();
        run(1);
        check("clear all: every step is a rest", om_seq_map[0] == OM_SEQ_NONE && om_seq_map[1] == OM_SEQ_NONE &&
                                              om_seq_map[3] == OM_SEQ_NONE);
    }
    {   /* the sequence's chord rings on until the next one; the rhythm's chord steps strike it */
        uint8_t take[16];
        int i;
        for (i = 0; i < 16; i++)
            take[i] = i == 0 ? (uint8_t)(0 * CH_NTYPES + CH_MAJ)
                             : i == 8 ? (uint8_t)(5 * CH_NTYPES + CH_MAJ) : OM_SEQ_NONE;
        om_init();
        om_set(P_MIDI, 1);
        om_set(P_TEMPO, 120);
        om_seq_load(take, 16, 16, 1);
        om_play(1);
        run(2);                                /* step 0: Rock 1 has no chord on the beat */
        check("the take's chord is set, and waits for the rhythm's step", om_chord_level == 0.0f &&
                                                                           om_str_note[0] == 48);
        check("  its bass starts on the chord's root", bass_on == 36);
        run_to_step(4);                        /* Rock 1's first chord step */
        check("the rhythm's chord step strikes it", om_chord_level > 0.5f);
        run_to_step(8);                        /* the take's F, on a rest of the rhythm */
        check("the next chord takes over, and waits for a strike", om_str_note[0] == 53 && om_chord_level < 0.5f);
        run_to_step(12);                       /* Rock 1's next chord step */
        check("  and the rhythm strikes that one too", om_chord_level > 0.5f);
        om_play(0);
        run(40);
        check("stop: the sequence's chord lets go", om_chord_level < 0.1f);
    }
    {   /* the arp plays the sequence's chords, not only a chord held on the pad */
        static const uint8_t take[4] = {(uint8_t)(0 * CH_NTYPES + CH_MAJ), OM_SEQ_NONE,
                                        (uint8_t)(5 * CH_NTYPES + CH_MAJ), OM_SEQ_NONE};
        int n;
        om_init();
        om_set(P_MIDI, 0);
        om_set(P_TEMPO, 120);
        om_set(P_ARPRATE, 2);
        om_set(P_ARPLEN, 100);
        om_set(P_ARPON, 1);
        om_seq_load(take, 4, 4, 1);
        om_play(1);
        run(2);
        check("the arp plays the sequence's chord", om_arp_level > 0.5f && om_arp_note == 55);
        check("  and the chord itself stays quiet under it", om_chord_level == 0.0f);
        run(60);                               /* over a rest, and on to step 2: the F chord */
        check("the arp goes on over a rest", om_arp_level > 0.5f);
        n = om_arp_note;
        check("the arp takes the next chord", n == 60 || n == 65 || n == 69);
        om_play(0);
        run(40);
        check("stop: the arp ends with the sequence", om_arp_level == 0.0f);
    }
    {   /* the take's accompaniment is the rhythm's own line: it gets the same chord hits and the same
         * bass hits as a held pad, on the same steps (Rock 1 on the beat, Ska off the beat) */
        static const char *const NAME[2] = {"Rock 1", "Ska"};
        int n, i;
        for (n = 0; n < 2; n++) {
            uint8_t take[32];
            const om_rhythm_t *r = 0;
            int idx = 0, pad_c = 0, pad_b = 0, take_c = 0, take_b = 0, want_c = 0, want_b = 0;
            for (i = 0; i <= om_param_info(P_RHYTHM)->hi; i++)
                if (!strcmp(om_rhythm(i)->name, NAME[n])) {
                    idx = i;
                    r = om_rhythm(i);
                }
            if (!r)
                continue;
            for (i = 0; i < 32; i++) {
                take[i] = i ? OM_SEQ_NONE : (uint8_t)(0 * CH_NTYPES + CH_MAJ);
                want_b += r->bass[i] == 'T' || r->bass[i] == 'O';
                want_c += r->chord[i] == 'T' || r->chord[i] == 'O';
            }
            for (i = 0; i < 2; i++) {          /* the pad first, then the take */
                int last = -1, steps = 0;
                om_init();
                om_set(P_MIDI, 1);
                om_set(P_TEMPO, 120);
                om_set(P_RHYTHM, idx);
                if (i)
                    om_seq_load(take, 32, 32, 1);
                om_play(1);
                if (!i)
                    om_gate(1);                /* (the pad, held) */
                chord_hits = bass_hits = 0;
                while (steps < 32) {           /* one bar of the rhythm */
                    run(1);
                    if (om_step != last) {
                        last = om_step;
                        steps++;
                    }
                }
                if (i) {
                    take_c = chord_hits / OM_NCHORD;
                    take_b = bass_hits;
                } else {
                    pad_c = chord_hits / OM_NCHORD;
                    pad_b = bass_hits;
                }
                om_gate(0);
                om_play(0);
                run(2);
            }
            printf("  (%s: %d chord and %d bass hits as a pad, %d and %d as a take)\n", NAME[n], pad_c, pad_b, take_c,
                   take_b);
            check(n ? "Ska: the take's chord hits where the pad's do"
                    : "Rock 1: the take's chord hits where the pad's do",
                  take_c == pad_c && pad_c == want_c && want_c > 0);
            check("  and the bass line is the pad's", take_b == pad_b && pad_b == want_b && want_b > 0);
        }
    }
    {   /* a new rhythm while the take plays: the chord and the bass come again in the new rhythm's voice */
        uint8_t take[32];
        int i, reggae = 0, heard = 0;
        for (i = 0; i < 32; i++)
            take[i] = i ? OM_SEQ_NONE : (uint8_t)(0 * CH_NTYPES + CH_MAJ);
        for (i = 0; i <= om_param_info(P_RHYTHM)->hi; i++)
            if (!strcmp(om_rhythm(i)->name, "Reggae"))
                reggae = i;
        om_init();
        om_set(P_MIDI, 1);
        om_set(P_TEMPO, 120);
        om_seq_load(take, 32, 32, 1);
        om_play(1);
        run(2);
        check("Rock 1: the take's chord sounds on its bass", om_bass_level > 0.5f && bass_on == 36);
        om_set(P_RHYTHM, reggae);              /* (it starts on the bar) */
        for (i = 0; i < 700; i++) {            /* a bar of Rock 1, then Reggae's dub bass: an octave down */
            run(1);
            if (bass_on == 24)
                heard = 1;
        }
        check("a new rhythm: the bass comes again in its voice", heard && om_bass_level > 0.5f);
        check("  and the chord plays on in it", om_chord_level > 0.5f);
        om_play(0);
        run(40);
    }
    {   /* everything at once, levels up: finite and inside full scale */
        int i, s;
        om_set(P_VOICE1, 100);
        om_set(P_VOICE2, 100);
        om_set(P_CHORD, 100);
        om_set(P_RHYVOL, 100);
        om_set(P_REVERB, 100);
        om_set(P_SPACE, 100);
        om_set(P_SUSTAIN, 100);
        om_gate(1);
        om_play(1);
        peak = 0.0f;
        for (i = 0; i < 8; i++)
            for (s = 0; s < OM_NSTR; s++) {
                om_strum(s);
                run(1);
            }
        run(44100 / 256 * 3);
        check("all at full: finite output", finite_ok);
        check("all at full: below full scale (the soft clip)", peak < 1.0f && peak > 0.3f);
        printf("  (peak %.2f)\n", (double)peak);
    }
    {   /* the plate: a tail that ends at the longest Space, and stays finite at full send */
        int b, i;
        double e0 = 0.0, e = 0.0;
        om_play(0);
        om_gate(0);
        run(1);                                        /* (om_init empties the queue) */
        om_init();
        om_set(P_REVERB, 100);
        om_set(P_SPACE, 100);
        om_set(P_SUSTAIN, 0);
        om_strum(8);
        for (b = 0; b < 44100 * 20 / 256; b++) {
            om_render(buf, 256, 4096);
            e = 0.0;
            for (i = 0; i < 512; i++)
                e += (double)buf[i] * (double)buf[i];
            if (b == 60)
                e0 = e;
        }
        check("plate at Space 100: the tail is 60 dB down within 20 s", e < e0 * 1e-6);
    }
    {   /* a chord change while a string rings, Strings at Ring (the default): it keeps its note; the next
         * pluck plays the new chord's */
        float e;
        om_init();
        om_set(P_SUSTAIN, 100);
        om_chord(0, CH_MAJ);
        om_voicing(0, CH_MAJ, 0, 0, h, c, &bass);
        om_strum(3);
        run(20);
        check("Ring, C: string 3 rings at C4", om_str_level[3] > 0.3f && str_on == h[3]);
        e = om_str_level[3];
        str_on = str_off = -1;
        om_chord(5, CH_MAJ);
        om_voicing(5, CH_MAJ, 0, 0, h, c, &bass);
        run(1);
        check("Ring, to F: string 3 keeps C4 (no note off, no note on)", str_off == -1 && str_on == -1);
        check("Ring, to F: the string goes on ringing", om_str_level[3] > 0.0f && om_str_level[3] <= e);
        check("Ring, to F: om_str_note is F's note, for the next pluck", om_str_note[3] == h[3] && h[3] != 60);
        memset(str_offs, 0, sizeof str_offs);
        om_strum(3);
        run(1);
        check("Ring, F: plucked again, it plays F's note (off C4)", str_offs[60] && str_on == h[3]);
    }
    {   /* a chord change while a string rings, Strings at Follow: it goes on at the new chord's note (the
         * OM-84's legato) */
        float e;
        om_init();
        om_strings(1);
        om_set(P_SUSTAIN, 100);
        om_chord(0, CH_MAJ);
        om_voicing(0, CH_MAJ, 0, 0, h, c, &bass);
        om_strum(3);
        run(20);
        check("Follow, C: string 3 rings at C4", om_str_level[3] > 0.3f && str_on == h[3]);
        e = om_str_level[3];
        om_chord(5, CH_MAJ);
        om_voicing(5, CH_MAJ, 0, 0, h, c, &bass);
        run(1);
        check("Follow, to F: string 3 now plays F's note (off C4, on F4)", str_off == 60 && str_on == h[3] && h[3] != 60);
        check("Follow, to F: the string goes on ringing, not plucked again", om_str_level[3] > 0.0f && om_str_level[3] <= e);
        check("Follow, to F: om_str_note follows", om_str_note[3] == h[3]);
        om_set(P_SUSTAIN, 0);
        run(44100 / 256);
        str_on = -1;
        om_chord(7, CH_MAJ);
        run(1);
        check("Follow: a string that has ended stays quiet on a chord change", str_on == -1 && om_str_level[3] == 0.0f);
    }
    check("MIDI out sent notes", midi_n > 100);
    om_set(P_MIDI, 0);
    run(1);
    midi_n = 0;
    om_strum(3);
    run(2);
    check("MIDI out off: nothing sent", midi_n == 0);
    printf("%s\n", bad ? "OMNI TEST FAILED" : "omni test passed");
    return bad != 0;
}
