# Sunharp for the M-VAVE FM-1

> **Sunharp 1.3 keeps the chord in the header, without its note names.** The chord now lives in
> the header on every page, the sequence page drops its chord line, and up to 64 steps stay readable.
> The tempo and the rhythm have a line of their own, the strum plate is shorter, and the knob
> values are larger.
>
> **Sunharp 1.0 is a firmware of its own.** It plays the chord harp with the OM-84's ten
> accompaniments, and adds **ten sounds** for the strum plate and the chord section, **twenty-three
> more accompaniments**, a **sequencer** that REC records chords into, up to 64 steps, which you can
> see and edit on its own page, an **arpeggiator** with a page of its own, and **four banks** for your
> setups. Build it with `./build.sh` (see [BUILDING.md](BUILDING.md)) and install it over USB with
> `python3 tools/fm1_install.py build/sharp.fwsc`.

Sunharp turns your M-VAVE FM-1 into a chord harp, inspired by the Suzuki Omnichord. The firmware is based on FoMni <https://github.com/charlesvestal/fm1-fomni>. The 16 white
keys are the strum plate: run a finger across them and they ring out the chord. The 11 black keys
are the chord buttons. Under the strings, an organ-like chord and a bass hold the harmony, and the
rhythms can play them in time (auto bass sync).

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/img/logo-light.png">
    <img src="docs/img/logo.png" alt="Sunharp, a chord harp for the M-VAVE FM-1" width="700">
  </picture>
</p>

<p align="center">
  <img src="docs/img/screen-strum.png" width="250" alt="The Play page: a C chord strummed">
  <img src="docs/img/screen-chord.png" width="250" alt="The Play page with A minor held">
  <img src="docs/img/screen-rhythm.png" width="250" alt="The Rhythm page">
</p>

## New in 1.3

- **The chord in the header shows only its name and type.** The three note names are gone, so the header stays clear.
- **The chord is shown in the header on every page**, including the Seq page.

## New in 1.2

- **The chord now lives in the header.** On every page the chord being played sits in the header's second line, on the left, freeing the main area below it.
- **The sequence page drops its chord line.** The freed space goes to the steps, so a take of up to 64 steps stays readable.

## New in 1.1

- **The tempo and the rhythm in a line of their own.** The header is 52 px high, with the rhythm's name and the tempo in the big face on the second line.
- **A shorter strum plate.** The harp is 32 px high, so the pages below it get more space.
- **Larger knob values.** The four values of a page use the big face, with wider bars.

## New in 1.0

- **A sequence page.** REC records the chords you play, up to 64 steps. You can see the take on its own page and edit it there.
- **Ten sounds for the plate.** The Voice page picks the sound of the strings, and the chord section can have a sound of its own.
- **An arpeggiator.** Its page plays a held chord one note at a time, with a pattern, a length and a rate.
- **Four banks.** SAVE keeps a whole setup in one of four banks, and you can load it again later.

<p align="center">
  <img src="docs/img/1.0/sequence.png" width="380" alt="The sequence page: a take of eight steps, a chord on each of the first four">
  <img src="docs/img/1.0/sounds.png" width="380" alt="The Voice page: the plate's sound">
</p>
<p align="center">
  <img src="docs/img/1.0/arp.png" width="380" alt="The Arp page: pattern, length and rate">
  <img src="docs/img/1.0/banks.png" width="380" alt="SAVE: the four banks">
</p>

## Install

- **In the browser, with the FM-1 plugged in** (Chrome or Edge): <https://sunharp-vz7gnk.freebuff.site/>
  The page has the steps in three lines, and the installer sits at `/install/`.
- **Download the firmware file** `sharp-1.3.fwsc`, with its SHA-256 sum: [Release 1.3](https://github.com/michaelgroth2/sharp/releases/tag/v1.3)
- **The rest of the build** (`.bin`, `.elf`, `.dis`): [release/](release/)

## At a glance

| Feature | What it does |
|---|---|
| Strum plate | 16 white keys. Each key plucks one string of the chord you hold. |
| Chord buttons | 11 black keys, five rows: F C G, Dm Am, Em G7 E7, D7 Bb and A7. ENV and LFO give the minor and the 7th. |
| Rhythms | 33 accompaniments: the OM-84's ten and twenty-three more. Each one brings its own bass. |
| Sounds | 10 sounds for the plate, from Harp to Square, and a sound of its own for the chord section. |
| Sequence | REC records chords into up to 64 steps. The Seq page shows and edits the take. |
| Arpeggiator | Plays a chord one note at a time: four patterns, a length and a rate. |
| Banks | Four saved setups. SAVE stores one, a long SAVE loads it. |
| MIDI | In over USB and the TRS jack, out over USB: strings, chord, bass and drums. |
| Screen reader | Speaks the page, the knobs and the chords over USB, with FM-1 Screen Reader. |

Install at your own risk, though it's hard to get stuck. The web installer can always put M-VAVE's
firmware back, and an FM-1 that keeps crashing starts in a safe mode.

## Playing

| | |
|---|---|
| White keys | The strum plate. Each key plucks one string of the chord. As on the Omnichord, each group of three keys is root, third and fifth, five groups up, folded into an F#–F window, with one more root on top. Strings that are still ringing keep their notes when you change chords. To have them move to the new chord's notes, as on the Omnichord, set Strings to Follow on the Voice page. |
| Black keys | The chord buttons, F C G, Dm Am, Em G7 E7, D7 Bb and A7 at first. Hold **ENV** for the minor, **LFO** for the 7th, or both for the m7, like the Omnichord's three rows. |
| PLAY | Starts and stops the rhythm. |
| REC | Records the chords you play into the sequence, up to 64 steps. REC again (or PLAY) ends the take, and the sequence plays it with the rhythm until you turn Seq off on the Seq page. |
| ARP | Turns on CHORD HOLD, so the chord keeps playing after you let go. Press the same chord button again to stop it. Hold ARP for half a second to open the Arp page. |
| OCT− / OCT+ | Move the strum plate down or up an octave. |
| SELECT | Sets the tempo. |
| ALGORITHM | Picks the rhythm, the OM-84's ten and twenty-three more. |
| PRESETS | Transposes, from −6 to +6. |
| KNOB 1–4 | Set the four values on the screen. The pages below list them. |
| SAVE | Opens the bank choice: KNOB 4 picks one of the four banks, and SAVE again keeps your chords and settings in it. Hold SAVE for half a second to load that bank instead. Until you save, a dot at the top of the screen shows there are changes, and switching off goes back to what you saved last. |

### The pages

Each page puts four values on KNOB 1–4. Press EDIT to step through the pages.

- The Play page (**HOME**) has Voice 1, Voice 2, Sustain and Chord level.
- The Rhythm page (**EDIT** once from Play) has Rhythm, Tempo, Drums level and Auto bass. With Auto bass on,
  the bass and chord play in time with the rhythm.
- The Sound page (**FX**) has Reverb, how much of the strings go to the reverb; Space, the plate's size; Width; and
  Chord rev, how much of the chord and bass go to the reverb. The drums stay dry.
- On the Chords page (**SEL**), you can change the chord on any black key. Press the key, then turn Root (KNOB 1)
  and Type (KNOB 2). KNOB 3 and 4 set Transpose and Octave.
- The Setup page (**GLO**) has Tune, MIDI out, Lights and Sync. With Lights on, the keys light up and the unlit
  buttons glow dimly so you can find them. With Keys, only the keys light. Off turns the lights off. Sync is the
  old SYNC START: with it on, PLAY waits for your first chord.
- The Voice page (the sixth page: **EDIT** steps on past Setup) has Sound, Chord sound, Strings and Sustain.
  Strings sets what ringing strings do when you change chords. With Ring, they keep their notes. With Follow,
  they move to the new chord's notes and keep ringing, as on the Omnichord.
- The Seq page (**SEQ**, the seventh) has Seq (Off or Play), Steps (1 to 64), Step and Clear. It shows the
  whole sequence: a step is a cell with its chord, the step playing now is bright, and the cursor has a dark
  frame. **Step** (KNOB 3) turns through the steps, and the header shows which one the cursor is on. A black
  key writes its chord to the cursor's step and moves on, so you can build or change a sequence without
  recording. **Clear** (KNOB 4) deletes the cursor's step, **OCT−** deletes it too, and **OCT+** deletes the
  whole take in one turn.
- The Arp page (the eighth: **EDIT** on past Seq, or hold **ARP**) has Arp (Off or On), Pattern (Up, Down,
  Up-Dn, Random), Length (5 to 100% of the note) and Rate (1/4, 1/8, 1/16 or 1/32 notes).

**Voice 1** is the Omnichord's shimmering harp, and **Voice 2** is its plain one. Mix them, and
set how long the strings ring with **Sustain**.

### Sounds

**Sound** (KNOB 1 on the Voice page) picks the timbre of the strum plate: the wave, brightness and
ring of the single notes you strum. The harp is sound 0 and plays exactly as before.

**Chord sound** (KNOB 2) picks the chord section's timbre on its own, so a held chord can differ from
the strings that strum it: an organ pad under bells, say. **Follow** (the default) gives the chord the
plate's sound, as the OM-84 does. The chord plays the sound's wave behind a filter set by its
brightness, so a dark Moog, an open Saw and a hollow Square stay apart on the chord keys too. Its ring
and bass stay as they are. Both sounds are saved with the project.

| Sound | What it is |
|---|---|
| Harp | The OM-84's own: the shimmering base with its mod wave, and the plain wave under Voice 2 (the default for both). |
| Organ | Drawbars: bright but level, a slow rotary shimmer, a long hold. |
| Strings | A detuned saw ensemble: darker, soft in (an attack), ringing on. |
| Bells | A struck bell: bright, a long ring. |
| E-Piano | A tine: the harp's brightness, a shorter ring. |
| Vibes | A bar: nearly a sine, a quick tremolo, a long ring. |
| Synth | A quarter pulse, wide open and slightly detuned: a lead that comes in at once. |
| Moog | A dark saw with few harmonics, behind a low filter: fat, round, quick in. |
| Saw Wave | A saw wide open: bright, level, the plainest synth wave. |
| Square | A square: hollow, the odd harmonics only. |

The waves are synthesised additively by `tools/gen_sounds.py`; the presets are in
`firmware/src/dsp/om_sounds.h`. Each of the new waves comes in four tables: the whole wave and
band-limited copies with at most 12, 6 and 3 harmonics. The plate reaches C10 (with OCT+ and
transpose), where a 24-harmonic saw would fold its 15th harmonic back to 300 Hz; the engine plays the
table whose highest harmonic stays under Nyquist, so the new sounds keep their timbre up there
instead of buzzing. The harp's own waves are Chordian's and are played exactly as before.

### Rhythms

ALGORITHM turns through 33 accompaniments: the OM-84's ten (Rock 1, Rock 2, Disco, Latin, Country,
March, Tango, Blues, Swing, Waltz), then Pop, Dance, Funk, HipHop, Reggae, Ska, Bossa, Samba, Ballad,
Techno, Motown, Rock 3, HardRock, Metal, House, Trance, NuDisco, Trap, DnB, Afrobeat, Jazz, Country2
and March 2. The extras are 32-step patterns in 4/4, written in `tools/gen_extra_rhythms.py` and
checked in as `firmware/src/dsp/om_rhythm_extra.h`; they use the same drums, and with Auto bass on
their bass and chord lines play the chord you hold. A new rhythm starts at its first step (on the bar
while the rhythm runs), so a saved project's rhythm number still means what it did. It takes over the
sound at once: a chord that is already sounding plays on in it, with the new rhythm's bass voice and
its own way of playing the chord, so you never hear the new drums under the old accompaniment.

Each rhythm has an auto bass of its own: the note on each bass step (the chord's root, third, fourth,
fifth or sixth, or the root an octave up or down) and one of eight bass voices. A voice sets the
wave, the filter, the decay and the octave: Round, Pluck, Dub (an octave down, long), Slap, Saw,
Upright (an octave down, short), Square and Sub (deep and slow). The ten OM-84 rhythms keep Chordian's
bass steps and get a line and a voice of their own; the extras carry theirs in the tools. So a reggae
sounds deep and slow, a disco slaps an octave, and a jazz bass walks.

### Sequence

REC starts recording from the first step, with the rhythm running. Play chords; each lands on the
step it is played on (nearest step, so a chord a little late still sits in time). REC again, or
PLAY, ends the take. REC does not erase the sequence: a new chord replaces the step it lands on, and
all other steps stay, so an accidental REC press cannot lose a take. To start from nothing, press
**OCT+** on the Seq page once: the whole take is a rest. **OCT−** deletes only the step under the
cursor (as does **Clear**, KNOB 4), and **Step** (KNOB 3) turns the cursor to the step you want.

The sequence plays with the rhythm: a chord on a step, and nothing on the steps you left empty. A
chord rings until the next chord of the take, so the chords hold long notes instead of short ones.
**Steps** (KNOB 2 on the Seq page) sets how long it is, from 1 to 64;
**Seq** (KNOB 1) turns its playback off and on. The take and its length are saved with the project.

With Auto bass on, the rhythm plays the take's chord and bass exactly as it plays a chord you hold on
the pad: the same chord hits, on the same steps (Ska's off-beats, for example), and the same bass
line, on the note the rhythm gives each of its steps. So the accompaniment over a take sounds like
the accompaniment over the pad in that rhythm.

A chord held on the black keys stops the sequence's own chords until you let go: the held chord keeps
sounding, and the sequence picks up again on the next step. So the two never fight over the gate.

### Arpeggiator

The Arp page plays a chord one note at a time: the one you hold on the pad, or the sequence's chord
while it plays. Switch **Arp** on (KNOB 1), pick a
**Pattern** (KNOB 2): Up, Down, Up-Dn (up and back without the top note twice) or Random; the
**Length** of each note as a part of its step (KNOB 3, 5 to 100%), and the **Rate** (KNOB 4): a
quarter, eighth, sixteenth or 32nd note of the tempo. The notes are the chord's, low to high, so the
arp follows a chord change and a transposition.

With Arp on, a held chord plays the arp's notes instead of the held chord; the bass still sounds.
With CHORD HOLD on, the arp keeps going after you let the chord button go. With the sequence, the
arp takes each chord of the take as it comes, so it plays along with the sequence. The arp notes go
out on MIDI channel 2, with the chord, and its settings are saved with the project.

### MIDI

MIDI comes in over USB and the TRS jack, and goes out over USB. The FM-1's jack is input only.

- Notes coming in on channel 1 pluck the nearest string.
- Play a chord on a keyboard on channel 2, and it becomes the chord, as if you'd pressed a black key.
- Notes on channel 3 work like the FM-1's own keys, from F3 to G5: a white key's note plucks its string, and a black
  key's note holds its chord button until the note ends. A foot controller can change the chords this way.
- When MIDI clock comes in, the rhythm follows it, along with start and stop. The screen shows EXT for the tempo.
- MIDI out is on by default, and you can turn it off on the Setup page. The strings go out on channel 1, the
  chord on 2, the bass on 3 and the drums on 10. When the rhythm runs on its own tempo, Sunharp also sends clock,
  start and stop.

The drums on channel 10:

| Sound | Note |
|---|---|
| Bass drum | 36 |
| Snare | 38 |
| Closed hat | 42 |
| Ride | 51 |
| Claves | 75 |

### Screen reader

Sunharp tells [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) what its screen shows, over
USB. You'll hear the page and its knobs, a knob's value as you turn it, the chord you play, play and stop, and
what each button did. Open the page in Chrome with the FM-1 plugged in. It speaks with its own voice, or hands
the text to your computer's screen reader.

## Building and testing

The toolchain is the same as X0X's (see [BUILDING.md](BUILDING.md)):

```
tests/run_tests.sh      # the instrument, the platform pieces, the app in a simulator
./build.sh              # build/sharp.fwsc
python3 tools/fm1_install.py build/sharp.fwsc    # install it over USB
```

`build/host/omni_host SCRIPT OUTDIR` runs the whole app on a computer from a script
(`tests/scenarios/*.omni`), with audio and screenshots coming out. `web/emu/build.sh` builds the
same code for the browser.

## If something goes wrong

- **The installer does not find the FM-1.** Use Chrome or Edge, and a USB cable that carries data. 
  Plug the FM-1 in again, and reload the page.
- **The FM-1 does not answer.** Hold **OCT−** and **OCT+** together for 5 seconds. The FM-1 then 
  starts in its update mode, and the installer can write it again.
- **Back to M-VAVE's firmware.** Use "Back to the stock firmware" in the installer, or M-UPGRADE 
  from [m-vave.com/download](https://www.m-vave.com/download).
- **A setting is gone after switching off.** A dot at the top of the screen means there are changes. 
  Press SAVE to keep them in the bank.
- **The build fails.** See [BUILDING.md](BUILDING.md), and run `tests/run_tests.sh` first.

## About this project

Sunharp is a fork of [FoMni-1](https://github.com/charlesvestal/fm1-fomni) by Charles Vestal. It keeps 
that code base and adds the sequence page, the sounds, the arpeggiator and the banks. Many thanks to 
Charles Vestal for FoMni-1 and X0X, to Leo Kuroshita (Hügelton Instruments) for Felucca, and to Jan125 
for Chordian's OM-84 data.

Sunharp is free software under **GPL-3.0-only**. If you give Sunharp, or a firmware built from it, to 
someone else, you must also give them the complete source code under the same licence. See 
[LICENSING.md](LICENSING.md) for every part and its origin.

## More

- [CHANGELOG.md](CHANGELOG.md): what changed in each version.
- [docs/KURZANLEITUNG.md](docs/KURZANLEITUNG.md): a short guide in German.

## Credits

The OM-84's rhythms, waves, drum sounds and envelope shapes come from
[Chordian](https://github.com/Jan125/pb.chordian), Jan125's OM-84 emulator (CC0). The seven extra
sound waves (`tools/gen_sounds.py`) and the twenty-three extra accompaniments
(`tools/gen_extra_rhythms.py`) were written for this firmware. The platform
(hardware layer, USB, update loader, storage, installer) is
[Felucca](https://github.com/hugelton/Felucca)'s by Leo Kuroshita (Hügelton Instruments), by way of
[X0X](https://github.com/charlesvestal/fm1-x0x). GPL-3.0-only; see [LICENSING.md](LICENSING.md).

Omnichord is a trademark of Suzuki. Sunharp isn't affiliated with or endorsed by Suzuki, M-VAVE or
Hügelton Instruments.
