# Sunharp: Kurzanleitung

Sunharp macht aus dem M-VAVE FM-1 eine Akkordharfe, wie die Suzuki Omnichord. Du hältst einen
Akkord auf den schwarzen Tasten und streichst über die weißen Tasten. Dann klingen die Saiten.

Die ausführliche Anleitung ist auf Englisch in der [README](../README.md).

## Installieren

1. Das FM-1 mit einem USB-Kabel am Computer anschließen. Das Kabel muss Daten übertragen.
2. Chrome oder Edge öffnen und die Installer-Seite aufrufen.
3. Auf „Install“ drücken und warten, bis das FM-1 neu startet.

„Back to the stock firmware“ im Installer stellt die Firmware von M-VAVE wieder her.

## Die wichtigsten Tasten

| Taste | Was sie macht |
|---|---|
| Weiße Tasten | Die Saiten. Jede Taste zupft eine Saite des Akkords. |
| Schwarze Tasten | Die Akkorde: F C G, Dm Am, Em G7 E7, D7 Bb, A7. **ENV** gibt den Moll-Akkord, **LFO** den 7er. |
| PLAY | Startet und stoppt den Rhythmus. |
| REC | Nimmt die Akkorde in den Sequenzer auf, bis 64 Schritte. Noch einmal REC beendet die Aufnahme. |
| ARP | Hält den Akkord fest. Halb gedrückt halten öffnet die Arp-Seite. |
| OCT− / OCT+ | Verschiebt die Saiten eine Oktave nach unten oder oben. |
| SELECT | Stellt das Tempo ein. |
| ALGORITHM | Wählt den Rhythmus. Es gibt 33. |
| PRESETS | Transponiert, von −6 bis +6. |
| KNOB 1–4 | Stellen die vier Werte auf dem Bildschirm ein. |
| SAVE | Öffnet die Bank-Auswahl. KNOB 4 wählt eine der vier Bänke, SAVE noch einmal speichert. Halb gedrückt halten lädt die Bank. |

Ein Punkt oben auf dem Bildschirm heißt: Es gibt Änderungen, die noch nicht gespeichert sind.

## Die Seiten

EDIT schaltet durch die Seiten. Jede Seite hat vier Werte auf KNOB 1–4.

| Seite | Werte |
|---|---|
| Play (HOME) | Voice 1, Voice 2, Sustain, Chord level |
| Rhythm (EDIT) | Rhythm, Tempo, Drums, Auto bass |
| Sound (FX) | Reverb, Space, Width, Chord rev |
| Chords (SEL) | Root, Type, Transpose, Octave |
| Setup (GLO) | Tune, MIDI out, Lights, Sync |
| Voice | Sound, Chord sound, Strings, Sustain |
| Seq (SEQ) | Seq, Steps, Step, Clear |
| Arp | Arp, Pattern, Length, Rate |

## Sequenzer

1. Rhythmus wählen und mit PLAY starten.
2. REC drücken und die Akkorde spielen.
3. Noch einmal REC drücken. Die Aufnahme spielt jetzt mit dem Rhythmus.

Auf der Seq-Seite siehst du alle Schritte. **Step** (KNOB 3) stellt den Cursor auf einen Schritt.
Eine schwarze Taste schreibt ihren Akkord dorthin. **Clear** (KNOB 4) oder **OCT−** löscht den
Schritt unter dem Cursor. **OCT+** löscht die ganze Aufnahme.

## Klänge

Auf der Voice-Seite wählt **Sound** (KNOB 1) den Klang der Saiten: Harp, Organ, Strings, Bells,
E-Piano, Vibes, Synth, Moog, Saw Wave oder Square. **Chord sound** (KNOB 2) gibt dem Akkord einen
eigenen Klang. „Follow“ nimmt den Klang der Saiten.

## Arpeggiator

Die Arp-Seite spielt den gehaltenen Akkord Note für Note. **Arp** schaltet ihn ein, **Pattern**
wählt das Muster, **Length** die Länge jeder Note und **Rate** das Tempo der Noten.

## Probleme

- **Der Installer findet das FM-1 nicht:** Chrome oder Edge nehmen, ein Datenkabel verwenden und
  die Seite neu laden.
- **Das FM-1 antwortet nicht:** OCT− und OCT+ zusammen 5 Sekunden halten. Dann startet es im
  Update-Modus, und der Installer kann es neu beschreiben.
- **Eine Einstellung ist nach dem Ausschalten weg:** SAVE drücken, bevor du das Gerät ausschaltest.
- **Zurück zur Firmware von M-VAVE:** „Back to the stock firmware“ im Installer, oder M-UPGRADE von
  [m-vave.com/download](https://www.m-vave.com/download).

## Lizenz

Sunharp ist freie Software unter GPL-3.0-only. Es baut auf FoMni-1 von Charles Vestal, Felucca von
Leo Kuroshita (Hügelton Instruments) und Chordians OM-84-Daten von Jan125 auf. Einzelheiten stehen
in [LICENSING.md](../LICENSING.md).
