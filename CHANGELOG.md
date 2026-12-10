# Changelog

What changed in each version of Sunharp. The version numbers are the firmware's: the package
`sharp-X.Y.fwsc` and the tag `vX.Y` carry the same one.

## 1.3

Sunharp 1.3 keeps the chord in the header, without its note names.

### Changed

- **The chord in the header shows only its name and type.** The three note names are gone, so the
  header stays clear and there is less to overlap.
- The chord is now shown in the header on every page, including the Seq page.

## 1.2

Sunharp 1.2 frees more room for the sequence.

### Changed

- **The chord now lives in the header.** On every page the chord being played (its big name, its type
  and its notes) sits in the header's second line, on the left, beside the rhythm and the tempo.
  This frees the whole main area for the instrument below it.
- **The sequence page no longer shows the chord line.** The freed space goes to the steps, so a take
  of up to 64 steps stays readable.
- The rhythm grid, the strum plate and the chord buttons follow the new, taller main area.

## 1.1

Sunharp 1.1 gives the screen more room.

### Changed

- **The tempo and the rhythm have a line of their own.** The header is 52 px high: the page name
  and its tags sit on the first line, the rhythm's name on the second, with the tempo in the big
  face beside it. Both are easier to read from a metre away.
- **The strum plate is shorter.** The harp is 32 px high instead of 54, so the section below it has
  more space.
- **The knob values are larger.** The four values sit in the big face (32 px), and their bars are
  48 px wide instead of 44. The knob band is 76 px high.
- The rhythm grid and the sequence page follow the new heights.

## 1.0

Sunharp 1.0 is a firmware of its own. It has its own name, files and version line, and it keeps the
code base of FoMni-1, from which it began.

### Added

- **A sequence page.** REC records the chords you play into a take of up to 64 steps, and the Seq
  page shows the whole take: a cell per step with its chord, the step playing now, and a cursor you
  turn with **Step** (KNOB 3). A black key writes its chord to the cursor's step, **Clear** or
  **OCT−** deletes one step, and **OCT+** empties the take. The take and its length are saved with
  the project.
- **Ten sounds** for the strum plate: Harp, Organ, Strings, Bells, E-Piano, Vibes, Synth, Moog, Saw
  Wave and Square. The Voice page picks one, and **Chord sound** gives the chord section a sound of
  its own. The new waves come in band-limited tables, so they keep their timbre up to C10.
- **An arpeggiator,** with a page of its own: Arp (Off or On), Pattern (Up, Down, Up-Dn, Random),
  Length (5 to 100% of the note) and Rate (1/4, 1/8, 1/16 or 1/32). It plays the chord you hold on
  the pad, or the sequence's chords, and it follows a chord change and a transposition.
- **Twenty-three more accompaniments** (33 in all), written as 32-step patterns in 4/4, each with
  its own bass line and bass voice.
- **Four banks** for your setups: SAVE picks a bank with KNOB 4, and SAVE again keeps the chords and
  settings in it. Hold SAVE for half a second to load that bank instead.

### Changed

- The firmware is called **Sunharp**, and the package is `sharp-X.Y.fwsc`. The pages and the links
  point at this repository.
- Version 1.0, without the beta name.
- The README has the logo, pictures of the new pages, a table of the features, a section about
  problems, and the origin of the code (see [LICENSING.md](LICENSING.md)).
- The build of 1.0 sits in `release/`: the installable package, the app, the ELF and the
  disassembly.

### Built on

FoMni-1 by Charles Vestal, Felucca by Leo Kuroshita (Hügelton Instruments), and Chordian's OM-84
data by Jan125. GPL-3.0-only. See [LICENSING.md](LICENSING.md).
