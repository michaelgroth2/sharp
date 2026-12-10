#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sunharp's extra accompaniments: twenty-three rhythms beside the OM-84's ten, in the same 32-step
sixteenth-note grid (two bars of 4/4) the engine's do_step() plays. Written here as step lists so the
patterns can be read and changed, and checked in as firmware/src/dsp/om_rhythm_extra.h:

    tools/gen_extra_rhythms.py firmware/src/dsp/om_rhythm_extra.h

Per step: the chord command (T trigger, R release, O one-shot, '-' nothing), the drums (bit: OM_BD,
OM_CLICK, OM_HH, OM_RIDE, OM_SD) and the auto bass line: each note's step, its note (R root, 3 third,
4 fourth, 5 fifth, 6 sixth, 8 the root an octave up, L the root an octave down) and the voice it plays
with (omni.h, OM_BASS_*; the voice sets the wave, the filter, the decay and the octave). A bass note
is a 'T' (holds until the next note) or an 'O' (decays on its own) as the voice needs. The names are
eight characters at most (the screen's rhythm field).
"""
import sys
from pathlib import Path

N = 32
DRUM_BIT = {"BD": 1, "CL": 2, "HH": 4, "RIDE": 8, "SD": 16}
VOICE = {"ROUND": 0, "PLUCK": 1, "DUB": 2, "SLAP": 3, "SAW": 4, "UPRIGHT": 5, "SQUARE": 6, "SUB": 7}
HOLDS = (0, 2, 6, 7)                    # voices whose note holds (ROUND, DUB, SQUARE, SUB)

RHYTHMS = []


def add(name, drums, chord, voice, bass):
    """drums: {drum: [steps]}; chord: {step: command}; bass: [(step, note), ...]"""
    assert len(name) <= 8, name
    v = VOICE[voice]
    RHYTHMS.append(dict(name=name, voice=v, drums=drums, chord=chord, bass=dict(bass)))


def at(*steps, ch="T"):
    return {s: ch for s in steps}


# --- pop: kick on 1 and 3-and, snare on 2 and 4, eighth-note hats, off-beat chord stabs, an eighth bass
add("Pop",
    {"BD": [0, 6, 16, 22], "SD": [8, 24], "HH": list(range(0, N, 2))},
    at(4, 12, 20, 28, ch="O"),
    "PLUCK",
    [(0, "R"), (4, "5"), (8, "R"), (12, "8"), (14, "5"), (16, "R"), (20, "5"), (24, "R"), (28, "5"), (30, "8")])

# --- dance: four on the floor, clap on the backbeat, a pumping octave bass with the chords
add("Dance",
    {"BD": [0, 4, 8, 12, 16, 20, 24, 28], "CL": [4, 12, 20, 28], "HH": list(range(2, N, 4))},
    at(2, 10, 18, 26, ch="O"),
    "SAW",
    [(0, "R"), (2, "R"), (4, "5"), (6, "R"), (8, "R"), (10, "5"), (12, "8"), (14, "5"), (16, "R"), (18, "R"),
     (20, "5"), (22, "R"), (24, "R"), (26, "5"), (28, "8"), (30, "5")])

# --- funk: syncopated kick, ghost snares, sixteenth hats, a slapped bass with the third and octave
add("Funk",
    {"BD": [0, 3, 10, 16, 19, 26], "SD": [7, 8, 23, 24], "CL": [5, 13, 21, 29],
     "HH": list(range(0, N, 2))},
    at(4, 12, 20, 28, ch="O"),
    "SLAP",
    [(0, "R"), (3, "8"), (6, "5"), (8, "R"), (10, "3"), (14, "5"), (16, "R"), (19, "8"), (22, "5"), (24, "R"),
     (26, "3"), (30, "5")])

# --- hip hop: sparse and slow, quarter-note hats, a long deep bass under the chord
add("HipHop",
    {"BD": [0, 10, 16, 26], "SD": [8, 24], "HH": list(range(0, N, 4))},
    at(0, 16, ch="O"),
    "SUB",
    [(0, "R"), (10, "R"), (16, "5"), (24, "8")])

# --- reggae: the one-drop (kick and snare together on 3), off-beat skanks, a deep long bass
add("Reggae",
    {"BD": [8, 24], "SD": [8, 24], "HH": list(range(2, N, 4))},
    at(2, 6, 10, 14, 18, 22, 26, 30, ch="O"),
    "DUB",
    [(0, "R"), (8, "R"), (16, "5"), (24, "R")])

# --- ska: fast off-beat chords over a walking bass
add("Ska",
    {"BD": [0, 4, 8, 12, 16, 20, 24, 28], "SD": [8, 24], "HH": list(range(2, N, 4))},
    at(2, 6, 10, 14, 18, 22, 26, 30, ch="O"),
    "UPRIGHT",
    [(0, "R"), (4, "5"), (8, "R"), (10, "6"), (12, "5"), (16, "R"), (20, "5"), (24, "R"), (26, "6"), (28, "5"),
     (30, "4")])

# --- bossa: a soft clave, brushes, a lazy bass that walks down the chord
add("Bossa",
    {"BD": [0, 6, 16, 22], "CL": [3, 7, 11, 15, 19, 23, 27, 31], "SD": [12, 28],
     "HH": list(range(0, N, 4))},
    at(4, 12, 20, 28, ch="O"),
    "UPRIGHT",
    [(0, "R"), (6, "5"), (8, "8"), (12, "6"), (16, "R"), (22, "5"), (24, "8"), (28, "6")])

# --- samba: surdo, agogo and a bass on the pulse
add("Samba",
    {"BD": [0, 3, 8, 11, 16, 19, 24, 27], "CL": [1, 5, 9, 13, 17, 21, 25, 29], "SD": [4, 12, 20, 28],
     "HH": list(range(0, N, 2))},
    at(0, 8, 16, 24, ch="O"),
    "UPRIGHT",
    [(0, "R"), (4, "5"), (8, "R"), (12, "6"), (16, "R"), (20, "5"), (24, "R"), (28, "5")])

# --- ballad: slow, a chord arpeggio every beat, the bass long under it
add("Ballad",
    {"BD": [0, 16], "SD": [8, 24], "HH": [4, 12, 20, 28]},
    at(0, 4, 8, 12, 16, 20, 24, 28, ch="O"),
    "ROUND",
    [(0, "R"), (8, "5"), (16, "6"), (24, "5")])

# --- techno: driving four on the floor, off-beat hats and claps, a short saw bass
add("Techno",
    {"BD": [0, 4, 8, 12, 16, 20, 24, 28], "HH": list(range(2, N, 4)), "CL": [4, 12, 20, 28]},
    at(0, 8, 16, 24, ch="O"),
    "SAW",
    [(0, "R"), (4, "R"), (8, "5"), (12, "R"), (16, "R"), (20, "R"), (24, "5"), (28, "8")])

# --- motown: tambourine back-beat, a walking bass, chord pushes
add("Motown",
    {"BD": [0, 6, 10, 16, 22, 26], "SD": [8, 24], "CL": list(range(2, N, 4)),
     "HH": list(range(0, N, 4))},
    at(2, 10, 18, 26, ch="O"),
    "PLUCK",
    [(0, "R"), (8, "R"), (10, "5"), (16, "R"), (20, "4"), (24, "R"), (26, "5")])

# --- rock: kick on 1 and 3, snare on 2 and 4, eighth hats, a steady fifth and octave bass
add("Rock 3",
    {"BD": [0, 8, 16, 20], "SD": [8, 24], "HH": list(range(0, N, 2))},
    at(4, 12, 20, 28, ch="O"),
    "SQUARE",
    [(0, "R"), (8, "5"), (16, "R"), (20, "8"), (24, "R"), (28, "5")])

# --- hard rock: a driving double kick, eighth hats, the bass on the kick
add("HardRock",
    {"BD": [0, 3, 6, 16, 19, 22], "SD": [8, 24], "HH": list(range(0, N, 2))},
    at(0, 8, 16, 24, ch="O"),
    "SQUARE",
    [(0, "R"), (6, "5"), (8, "R"), (16, "R"), (22, "5"), (24, "8")])

# --- metal: sixteenth double kick, a snare back-beat, a ride, a saw bass in eighths
add("Metal",
    {"BD": [0, 2, 4, 6, 10, 12, 14, 16, 18, 20, 22, 26, 28, 30], "SD": [8, 24], "RIDE": [0, 16]},
    at(0, 8, 16, 24, ch="O"),
    "SAW",
    [(0, "R"), (2, "R"), (4, "R"), (6, "5"), (8, "R"), (12, "R"), (16, "R"), (18, "R"), (20, "R"), (22, "5"),
     (24, "R"), (28, "8")])

# --- house: four on the floor, claps on the backbeat, the bass off the beat
add("House",
    {"BD": [0, 4, 8, 12, 16, 20, 24, 28], "CL": [4, 12, 20, 28], "HH": list(range(2, N, 4))},
    at(6, 14, 22, 30, ch="O"),
    "PLUCK",
    [(2, "R"), (6, "R"), (10, "5"), (14, "R"), (18, "R"), (22, "R"), (26, "5"), (30, "R")])

# --- trance: four on the floor, sixteenth hats, a saw bass on every beat
add("Trance",
    {"BD": [0, 4, 8, 12, 16, 20, 24, 28], "HH": list(range(0, N, 2)), "CL": [4, 12, 20, 28]},
    at(2, 6, 10, 14, 18, 22, 26, 30, ch="O"),
    "SAW",
    [(0, "R"), (4, "R"), (8, "5"), (12, "R"), (16, "R"), (20, "R"), (24, "5"), (28, "R")])

# --- disco: four on the floor, snare on the backbeat, a slapped octave bass
add("NuDisco",
    {"BD": [0, 4, 8, 12, 16, 20, 24, 28], "SD": [8, 24], "HH": list(range(2, N, 4)),
     "CL": [12, 28]},
    at(2, 6, 10, 14, 18, 22, 26, 30, ch="O"),
    "SLAP",
    [(0, "R"), (4, "5"), (8, "R"), (12, "8"), (16, "R"), (20, "5"), (24, "R"), (28, "8")])

# --- trap: sparse kick, a snare on the backbeat, fast hats, a long sub bass
add("Trap",
    {"BD": [0, 6, 10, 16, 19, 26], "SD": [8, 24],
     "HH": [0, 1, 2, 3, 4, 7, 8, 10, 11, 12, 14, 16, 17, 18, 20, 22, 23, 24, 26, 27, 28, 30]},
    at(0, 16, ch="O"),
    "SUB",
    [(0, "R"), (8, "R"), (16, "5"), (24, "R")])

# --- drum and bass: the broken beat, sixteenth hats, a busy saw bass
add("DnB",
    {"BD": [0, 10, 16, 22], "SD": [8, 24], "HH": list(range(0, N, 2)), "RIDE": [0, 16]},
    at(4, 12, 20, 28, ch="O"),
    "SAW",
    [(0, "R"), (3, "R"), (6, "5"), (10, "8"), (16, "R"), (19, "R"), (22, "5"), (26, "R")])

# --- afrobeat: a rolling kick, claves, eighth hats, a bass that answers the kick
add("Afrobeat",
    {"BD": [0, 6, 10, 16, 22, 28], "SD": [8, 24], "CL": [3, 7, 11, 15, 19, 23, 27, 31],
     "HH": list(range(0, N, 2))},
    at(4, 12, 20, 28, ch="O"),
    "PLUCK",
    [(0, "R"), (6, "5"), (10, "R"), (16, "R"), (19, "5"), (22, "4"), (28, "R")])

# --- jazz: a ride swing, brushes on 2 and 4, a walking bass
add("Jazz",
    {"BD": [0, 10, 16, 26], "SD": [12, 28], "RIDE": list(range(0, N, 4)), "HH": [4, 20]},
    at(4, 12, 20, 28, ch="O"),
    "UPRIGHT",
    [(0, "R"), (4, "5"), (8, "8"), (12, "6"), (16, "R"), (20, "5"), (24, "4"), (28, "3")])

# --- country: the train beat, a root-fifth bass with a pickup
add("Country2",
    {"BD": [0, 8, 16, 24], "SD": [4, 12, 20, 28], "HH": list(range(2, N, 4))},
    at(4, 12, 20, 28, ch="O"),
    "PLUCK",
    [(0, "R"), (8, "5"), (16, "R"), (24, "5"), (30, "5")])

# --- march: bass drum on 1 and 3, a snare on every beat, the bass with the drum
add("March 2",
    {"BD": [0, 8, 16, 24], "SD": [4, 12, 20, 28], "CL": [0, 16]},
    at(0, 8, 16, 24, ch="O"),
    "SQUARE",
    [(0, "R"), (8, "5"), (16, "R"), (24, "5")])


def line(default, steps, length=N):
    s = [default] * length
    for i, c in steps.items():
        assert 0 <= i < length, i
        s[i] = c
    return "".join(s)


def main(path):
    out = [
        "/* SPDX-License-Identifier: GPL-3.0-only */",
        "/* Sunharp's extra accompaniments (see dsp/omni.c, RHYTHM). Written as step lists in",
        " * tools/gen_extra_rhythms.py and checked in; do not edit by hand. 32 sixteenths, two bars of 4/4;",
        " * per step the bass and chord commands (T R O N -), the bass note (R 3 4 5 6 8 L), the bass voice",
        " * (omni.h, OM_BASS_*) and the drums (bit: OM_BD, OM_CLICK, OM_HH, OM_RIDE, OM_SD, in om_data.h). */",
        "#pragma once",
        "#include \"omni.h\"",
        "",
        f"#define OM_NRHYTHM_EXTRA {len(RHYTHMS)}",
        "static const om_rhythm_t OM_RHYTHM_EXTRA[OM_NRHYTHM_EXTRA] = {",
    ]
    for r in RHYTHMS:
        drum = [0] * N
        rows = []
        for name, steps in r["drums"].items():
            bit = DRUM_BIT[name]
            for s in steps:
                assert 0 <= s < N
                drum[s] |= bit
            rows.append(name + " " + "".join("#" if s in steps else "." for s in range(N)))
        bass = {s: ("T" if r["voice"] in HOLDS else "O") for s in r["bass"]}
        out.append("    /* " + r["name"] + " */")
        for row in rows:
            out.append("    /*   " + row + " */")
        out.append("    /*   BA " + line("-", bass) + " */")
        out.append("    /*   NO " + line("R", r["bass"]) + " */")
        out.append(f'    {{"{r["name"]}", {N}, 0, {r["voice"]},')
        out.append(f'     "{line("-", bass)}",')
        out.append(f'     "{line("-", r["chord"])}",')
        out.append(f'     "{line("R", r["bass"])}",')
        out.append("     {" + ", ".join(str(v) for v in drum) + "}},")
    out.append("};")
    Path(path).write_text("\n".join(out) + "\n", encoding="ascii")
    print(f"rhythms: {len(RHYTHMS)} extra -> {path}")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    main(sys.argv[1])
