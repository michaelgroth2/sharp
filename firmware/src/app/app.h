/* SPDX-License-Identifier: GPL-3.0-only */
/* OMNI app: the project (everything that is saved) and the app's entry points. Included by the unity
 * build after gfx.c (drawing helpers in scope) and by the host simulator. */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "../dsp/omni.h"

#ifndef OM_VERSION                       /* a release build passes its own (tools/build.py --release) */
#define OM_VERSION "DEV"
#endif
#define PROJ_MAGIC 0x494E4D4Fu           /* "OMNI" */
#define PROJ_FORMAT 4u                   /* 4: the arpeggiator (0.6); 1..3 load too (the new fields
                                          * are at the end, so an older project's are zeros) */
#define NPADS 11                         /* the black keys: chord buttons */
#define NBANKS 4                         /* the setups SAVE keeps: four banks, one in use */
/* The parameters a project saves: omni.h P_* up to MIDI out. The arpeggiator's four come after them,
 * in bytes of their own at the end of the struct, so a project from an older version still loads. */
#define NPARAMS_SAVED (P_MIDI + 1)

typedef struct {
    uint32_t magic, format;
    int16_t par[NPARAMS_SAVED];          /* omni.h P_*, up to MIDI out */
    uint8_t pad_root[NPADS], pad_type[NPADS];
    uint8_t hold;                        /* CHORD HOLD: the chord keeps playing after its button is let go */
    uint8_t sync;                        /* SYNC START: the rhythm starts with the first chord */
    uint8_t leds;                        /* lights: 0 off, 1 keys and the buttons' glow, 2 keys only */
    uint8_t strings;                     /* on a chord change, strings still ringing: 0 Ring (keep their notes),
                                          * 1 Follow (go on at the new chord's) */
    uint8_t sound;                       /* the strum plate's sound (om_sound); the chord follows it unless
                                          * chord_sound says otherwise (a project from before it has 0 here: Harp) */
    uint8_t chord_sound;                 /* the chord section's own sound (om_chord_sound), or OM_CSOUND_FOLLOW:
                                          * the plate's */
    uint8_t seq_steps;                   /* the sequence's length: 1..OM_NSEQ steps */
    uint8_t seq_on;                      /* the sequence plays with the rhythm */
    uint8_t seq_len;                     /* the steps recorded (0: empty) */
    uint8_t rsv[7];                      /* room to grow: an older, shorter project loads (zeros here) */
    uint8_t seq[OM_NSEQ];                /* a step: root * CH_NTYPES + type, or OM_SEQ_NONE */
    uint8_t arp_on;                      /* the arpeggiator: on, pattern (omni.h), note length (%),
                                          * rate (1/4 ... 1/32). At the end of the project, so a
                                          * project from version 0.5 loads with zeros here */
    uint8_t arp_pat, arp_len, arp_rate;
} project_t;

extern project_t proj;

void project_defaults(void);
int project_load(void);                  /* 0 = loaded; else defaults are in place */
int project_save(int bank);              /* the live setup into bank (0..NBANKS-1): 0 = saved and verified */
int project_load_bank(int bank);         /* a bank into the live setup: 0 = loaded (the engine needs
                                          * project_apply afterwards) */
int project_bank(void);                  /* the bank the live setup came from */
void project_apply(void);                /* every value to the engine (boot, load) */

void ui_init(void);
void ui_frame(void);
void ui_input_only(void);
int ui_dirty(void);
void ui_say(const char *a, const char *b);
