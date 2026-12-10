/* SPDX-License-Identifier: GPL-3.0-only */
/* The instrument: an OM-84 style chord harp. Three sections, as on the Omnichord:
 *
 *   HARP    16 strings, one per white key. Each plays a tone of the current chord: the tones
 *           folded into an F#..F window, root / third / fifth, five windows up, a root on top
 *           (the OM-84 / OM-108 strumplate, extended down one octave to fill 16 keys).
 *           Two voices, as the OM-84's: VOICE 1 shimmers (its tremolo), VOICE 2 is plain.
  *   A sound (om_sound, dsp/om_sounds.h) may take the plate for another timbre: an organ,
 *           strings, bells, an electric piano, vibes, a synth, a moog, a saw, a square; the harp
 *           itself is sound 0.
 *   CHORD   the chord itself (3 notes, F#3..F4) and its bass (C2..B2), held while a chord pad
 *           is down, or played in time by the rhythm (AUTO BASS SYNC). The chord plays the sound's
 *           chord wave, so a held chord and the plate that strums it agree.
 *   RHYTHM  the OM-84's ten rhythms and this firmware's twenty-three more (dsp/om_rhythm_extra.h):
 *           bass drum, claves, hi-hat, cymbal, snare. REC records the chords you play into a
 *           sequence of up to 64 steps, and the rhythm plays them back in time. Its auto bass and
 *           chord line follow the sequence's chords. A chord held on the buttons stops the
 *           sequence's own chords until it is let go.
 *   ARP     the arpeggiator: a chord held (or held with CHORD HOLD) plays one note at a time, up,
 *           down, up and down, or at random, at a rate and with a note length of their own.
 *
 * The waves, envelopes and rhythm patterns follow Chordian (Jan125/pb.chordian, CC0), an OM-84
 * emulator; dsp/om_data.h and dsp/om_drums.h are generated from it (tools/import_chordian.py).
 *
 * Threads: om_render() runs in the audio interrupt. Everything else posts commands (om_cmd), which
 * the render drains at the start of a block; the state below marked (UI) is written by the render
 * and only read elsewhere. Float only, no libm: fastmath.h. */
#pragma once
#include <stdint.h>

#define OM_SR 44100.0f
#define OM_NSTR 16                     /* harp strings: the white keys */
#define OM_NCHORD 3                    /* the OM's chords are triads */

/* chord types: the OM-108's nine (all triads: a 7th drops its fifth, as on the Omnichord) */
enum { CH_MAJ, CH_MIN, CH_7, CH_MAJ7, CH_M7, CH_DIM, CH_AUG, CH_SUS4, CH_ADD9, CH_NTYPES };
extern const char *const OM_TYPE_NAME[CH_NTYPES];      /* "", "m", "7", "M7", "m7", "dim", "aug", "sus4", "add9" */
extern const char *const OM_NOTE_NAME[12];             /* "C", "C#"... */
extern const int8_t OM_TYPE_TONES[CH_NTYPES][3];

/* parameters: value ranges in om_param_info() */
enum {
    P_VOICE1, P_VOICE2, P_SUSTAIN, P_CHORD,          /* harp voice levels, harp sustain, chord + bass level */
    P_RHYTHM, P_TEMPO, P_RHYVOL, P_ABC,               /* rhythm, BPM, rhythm level, auto bass sync */
    P_REVERB, P_SPACE, P_TUNE, P_CREV,                /* the strings' reverb send, reverb size, tune (cents),
                                                       * the chord and bass's reverb send (the drums are dry) */
    P_TRANSPOSE, P_OCTAVE, P_WIDTH, P_MIDI,           /* semitones, harp octave, stereo width, MIDI out */
    P_ARPON, P_ARPPAT, P_ARPLEN, P_ARPRATE,           /* the arpeggiator: on, pattern, note length (%),
                                                       * rate (1/4, 1/8, 1/16, 1/32 notes) */
    P_NPARAMS
};
typedef struct {
    const char *name;
    int16_t lo, hi, def;
} om_param_t;
const om_param_t *om_param_info(int i);
void om_param_text(int i, int v, char *buf);   /* the value as the screen shows it (10 bytes) */

/* the bass voice a rhythm gives its accompaniment: the wave's overtones, its filter, its decay, its
 * octave and its level (omni.c, BASS_VOICE) */
enum { OM_BASS_ROUND, OM_BASS_PLUCK, OM_BASS_DUB, OM_BASS_SLAP, OM_BASS_SAW, OM_BASS_UPRIGHT,
       OM_BASS_SQUARE, OM_BASS_SUB, OM_BASS_NSTYLE };

/* the arpeggiator's patterns (P_ARPPAT): the chord's notes (the held one, or the sequence's), low to high */
enum { OM_ARP_UP, OM_ARP_DOWN, OM_ARP_UPDN, OM_ARP_RAND, OM_ARP_NPAT };

/* the rhythms (dsp/om_data.h, dsp/om_rhythm_extra.h): per step, bass and chord commands (T trigger,
 * R release, O one-shot,
 * N cut, '-' none), the bass note (R root, 3 third, 4 fourth, 5 fifth, 6 sixth, 8 the root an octave
 * up, L the root an octave down), the bass voice and the drums (bit: BD CL HH CY SD) */
typedef struct {
    const char *name;
    uint8_t len, alt, bass_style;
    const char *bass, *chord, *note;
    uint8_t drum[32];
} om_rhythm_t;
const om_rhythm_t *om_rhythm(int i);

/* commands (main loop -> render) */
void om_init(void);
void om_set(int param, int value);
void om_chord(int root, int type);             /* the chord the harp, chord and bass play from now on */
void om_gate(int on);                          /* a chord pad held (1) / released (0): the chord section */
void om_strum(int string);                     /* pluck string 0..15 */
void om_play(int on);                          /* the rhythm: start (from its first step) / stop */
void om_panic(void);                           /* everything quiet, now */
void om_strings(int follow);                   /* on a chord change, strings still ringing keep their notes (0,
                                                * Ring) or go on at the new chord's (1, Follow: the OM-84's legato) */
/* MIDI clock in (the main loop passes it on): OM_CLK_TICK (F8), START, CONTINUE, STOP. While ticks keep
 * coming (the last within ~0.6 s) they drive the rhythm, 6 a step, and its own tempo stands aside;
 * otherwise the rhythm sends clock (24 a quarter note) and start / stop, with MIDI out on. */
enum { OM_CLK_TICK, OM_CLK_START, OM_CLK_CONTINUE, OM_CLK_STOP };
void om_clock(int msg);

/* the render (audio ISR): n stereo frames, 24-bit in int32; gain Q12 (the MASTER pot) */
void om_render(int32_t *out_lr, uint32_t n, uint32_t gain_q12);

/* MIDI out, from the render: the app sends it (USB); status, data 1, data 2 */
void om_midi_out(uint32_t st, uint32_t d1, uint32_t d2);

/* the sequencer (REC): up to 64 steps, a chord on each. A step holds root * CH_NTYPES + type, or
 * OM_SEQ_NONE. The rhythm's clock plays it: a chord in step with the step, and it rings on until the
 * next chord, so a rest leaves it sounding. With Auto bass on, the rhythm's own chord and bass line
 * strike the take, exactly as they strike a chord held on the pad. */
#define OM_NSEQ 64
#define OM_SEQ_NONE 0xFF
void om_seq_load(const uint8_t *steps, int len, int count, int on);  /* a saved take (project_apply) */
void om_seq_play(int on);
void om_seq_steps(int n);              /* how many steps the sequence plays: 1..OM_NSEQ */
void om_seq_record(int on);            /* record from the top, the chords at the step they fall on; what is
                                        * already there stays until a new chord lands on it (overdub) */
void om_seq_clear(void);               /* every step a rest: the whole take, at once */
void om_seq_put(int step, int val);    /* one step by hand: root * CH_NTYPES + type, or -1 for a rest */
/* state for the screen (UI) */
extern volatile uint8_t om_seq_pos, om_seq_len, om_seq_count, om_seq_on, om_seq_rec;
extern volatile uint8_t om_seq_map[OM_NSEQ];   /* the take, as the screen draws it */

/* the sound (dsp/om_sounds.h): the harp's, or one of the timbres beside it. It shapes what the strum
 * plate and the chord section play: their waves, brightness, ring, shimmer and attack. */
#define OM_NSOUND 10
#define OM_NLEV 4                     /* band-limited tables per sound wave (the plate's top octaves) */
#define OM_CSOUND_FOLLOW 0            /* the chord section plays the plate's sound, as the OM-84's does */
#define OM_NCSOUND (OM_NSOUND + 1)    /* the chord sound's values: Follow, then the sounds */
void om_sound(int s);                /* the strum plate (and the chord, unless om_chord_sound) */
void om_chord_sound(int v);          /* the chord section and its bass alone: Follow, or a sound + 1 */
const char *om_sound_name(int s);

/* state for the screen (UI) */
extern volatile float om_str_level[OM_NSTR];   /* each string's envelope, 0..1 */
extern volatile uint8_t om_str_note[OM_NSTR];  /* the note each string plucks, for the chord now (MIDI) */
extern volatile float om_chord_level, om_bass_level;
extern volatile float om_arp_level;             /* the arpeggiator's note's envelope, 0..1 */
extern volatile uint8_t om_arp_note;           /* the note it plays now */
extern volatile uint8_t om_playing, om_step, om_steps;
extern volatile uint8_t om_drum_hit;           /* bits: drums hit since the UI last cleared it */
extern volatile uint8_t om_ext;                /* 1: following an external MIDI clock */
/* the notes a chord gives: harp strings (16, with transpose and octave), chord (3) and bass root */
void om_voicing(int root, int type, int transpose, int octave, uint8_t harp[OM_NSTR], uint8_t chord[OM_NCHORD],
                uint8_t *bass);
