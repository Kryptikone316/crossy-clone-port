#!/usr/bin/env python3
"""'Slow Crossing' - an original bossa nova loop for the Crossy Clone port (our own melody, chords and arrangement).
32 bars, AABA, C major with a bridge in Eb, 126 bpm, straight eighths. Writes a MIDI file; render with render_loop.py.
Deterministic (seeded humanisation). Parts: flute melody, nylon guitar clave comping, acoustic bass, soft electric piano,
cross-stick / hi-hat / shaker / kick; a vibraphone doubles the melody in the second A and the closing A."""
import random, sys, mido

TPB = 480; STEP = TPB // 4; BAR = TPB * 4
BPM = 126
rnd = random.Random(20261215)

NOTE = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
def n(name):  # 'C#5', 'Bb4'
    v = NOTE[name[0]]; i = 1
    while name[i] in '#b': v += 1 if name[i] == '#' else -1; i += 1
    return v + 12 * (int(name[i:]) + 1)

# name: (voicing for guitar/keys, bass root, bass fifth)
CH = {
    'Fmaj9': ([53, 57, 60, 64, 67], 41, 48), 'Em7': ([52, 55, 59, 62], 40, 47), 'A7b9': ([57, 61, 64, 67, 70], 45, 52),
    'Dm9': ([50, 53, 57, 60, 64], 38, 45), 'G13': ([55, 59, 65, 69, 64][:4], 43, 50), 'Cmaj9': ([48, 52, 55, 59, 62], 36, 43),
    'Am9': ([57, 60, 64, 67, 71], 45, 52), 'G7sus': ([55, 60, 62, 65], 43, 50), 'G7': ([55, 59, 62, 65], 43, 50),
    'Ebmaj9': ([51, 55, 58, 62, 65], 39, 46), 'Ab9': ([56, 60, 63, 66, 70], 44, 51), 'Bbmaj9': ([58, 62, 65, 69, 72], 46, 41),
    'Eb9': ([51, 55, 58, 61, 65], 39, 46), 'D9': ([50, 54, 57, 60, 64], 38, 45),
}
A1 = [('Fmaj9',), ('Em7', 'A7b9'), ('Dm9',), ('G13',), ('Cmaj9',), ('Am9',), ('Dm9',), ('G7sus', 'G7')]
A2 = [('Fmaj9',), ('Em7', 'A7b9'), ('Dm9',), ('G13',), ('Em7',), ('A7b9',), ('Dm9', 'G13'), ('Cmaj9',)]
B  = [('Ebmaj9',), ('Ab9',), ('Dm9', 'G7'), ('Cmaj9',), ('Bbmaj9',), ('Eb9',), ('Am9', 'D9'), ('Dm9', 'G7sus')]
FORM = [('A1', A1), ('A2', A2), ('B', B), ('A3', A1)]

# melody: per bar a list of (start in eighths 0-7, length in eighths, pitch)
M_A1 = [
    [(0,3,'A4'),(3,1,'C5'),(4,2,'E5'),(6,2,'D5')],
    [(0,2,'E5'),(2,1,'D5'),(3,1,'C5'),(4,3,'A4'),(7,1,'C#5')],
    [(0,4,'D5'),(4,1,'E5'),(5,1,'F5'),(6,2,'A5')],
    [(0,3,'G5'),(3,1,'F5'),(4,2,'E5'),(6,2,'D5')],
    [(0,2,'E5'),(2,2,'G5'),(4,2,'E5'),(6,1,'D5'),(7,1,'C5')],
    [(0,3,'C5'),(3,1,'E5'),(4,2,'G5'),(6,2,'E5')],
    [(0,2,'F5'),(2,2,'E5'),(4,2,'D5'),(6,2,'A4')],
    [(0,3,'G4'),(3,1,'C5'),(4,3,'B4'),(7,1,'D5')],
]
M_A2 = [
    [(0,3,'C5'),(3,1,'E5'),(4,2,'A5'),(6,2,'G5')],
    [(0,2,'G5'),(2,1,'F5'),(3,1,'E5'),(4,3,'C#5'),(7,1,'E5')],
    [(0,3,'F5'),(3,1,'A5'),(4,2,'F5'),(6,2,'D5')],
    [(0,3,'B4'),(3,1,'D5'),(4,2,'F5'),(6,2,'E5')],
    [(0,3,'G5'),(3,1,'E5'),(4,4,'B4')],
    [(0,2,'C#5'),(2,2,'E5'),(4,3,'G5'),(7,1,'E5')],
    [(0,3,'F5'),(3,1,'E5'),(4,2,'D5'),(6,2,'B4')],
    [(0,4,'E5'),(4,4,'C5')],
]
M_B = [
    [(0,3,'G5'),(3,1,'F5'),(4,2,'Eb5'),(6,2,'Bb4')],
    [(0,2,'Eb5'),(2,2,'F5'),(4,3,'Eb5'),(7,1,'C5')],
    [(0,2,'D5'),(2,2,'F5'),(4,2,'B4'),(6,2,'D5')],
    [(0,4,'E5'),(4,2,'D5'),(6,2,'C5')],
    [(0,3,'D5'),(3,1,'F5'),(4,2,'A5'),(6,2,'F5')],
    [(0,2,'G5'),(2,2,'Bb5'),(4,3,'G5'),(7,1,'C5')],
    [(0,2,'E5'),(2,2,'G5'),(4,2,'F#5'),(6,2,'C5')],
    [(0,3,'A5'),(3,1,'G5'),(4,2,'F5'),(6,2,'D5')],
]
MEL = {'A1': M_A1, 'A2': M_A2, 'B': M_B, 'A3': M_A1}
DOUBLE = {'A2', 'B', 'A3'}   # sections where the vibraphone doubles the flute

ev = []  # (tick, order, msg)
def add(ch, note, t, dur, vel, jitter=True):
    t = max(0, t + (rnd.randint(-4, 4) if jitter else 0))
    vel = max(1, min(127, vel + (rnd.randint(-4, 4) if jitter else 0)))
    ev.append((t, 1, mido.Message('note_on', channel=ch, note=note, velocity=vel, time=0)))
    ev.append((t + max(10, dur), 0, mido.Message('note_off', channel=ch, note=note, velocity=0, time=0)))

PROG = {0: 73, 1: 24, 2: 32, 3: 4, 4: 11}   # flute, nylon guitar, acoustic bass, electric piano, vibraphone
VOL = {0: 92, 1: 78, 2: 96, 3: 54, 4: 60, 9: 78}
PAN = {0: 70, 1: 50, 2: 64, 3: 82, 4: 58, 9: 64}
for ch, pr in PROG.items(): ev.append((0, -2, mido.Message('program_change', channel=ch, program=pr, time=0)))
for ch, v in VOL.items(): ev.append((0, -2, mido.Message('control_change', channel=ch, control=7, value=v, time=0)))
for ch, v in PAN.items(): ev.append((0, -2, mido.Message('control_change', channel=ch, control=10, value=v, time=0)))

GUITAR = [0, 3, 6, 10, 13]                    # 3-3-4-3-3 bossa comping, in sixteenths
CLAVE = [(0, 3, 6), (2, 4)]                   # cross-stick: bossa clave over two bars (in eighths)
bar_no = 0
for sec, bars in FORM:
    for bi, chords in enumerate(bars):
        t0 = bar_no * BAR
        half = BAR // 2
        seq = [(chords[0], 0, BAR if len(chords) == 1 else half)]
        if len(chords) == 2: seq.append((chords[1], half, half))
        nxt_name = None
        nb = bars[bi + 1][0] if bi + 1 < len(bars) else (FORM[(FORM.index((sec, bars)) + 1) % len(FORM)][1][0][0])
        nxt_root = CH[nb][1]
        for name, off, length in seq:
            voic, root, fifth = CH[name]
            # guitar: short stabs on the clave, thumb on top
            for s in GUITAR:
                st = s * STEP
                if st >= off and st < off + length:
                    for k, p in enumerate(voic[1:]):
                        add(1, p, t0 + st + k * 6, STEP * 2, 70 if s in (0, 6) else 58)
            # electric piano: one soft chord a bar (two if the chord changes), upper voices
            add(3, voic[-1], t0 + off, length - STEP, 40)
            add(3, voic[-3], t0 + off, length - STEP, 36)
            # bass: root, fifth, root, approach to the next bar
            for s, p, ln, v in ((0, root, 6, 94), (6, fifth, 3, 78), (8, root, 5, 86)):
                st = s * STEP
                if st >= off and st < off + length: add(2, p, t0 + st, ln * STEP, v)
        # approach tone into the next chord
        app = nxt_root + (1 if nxt_root < CH[seq[-1][0]][1] else -1)
        add(2, app if app != nxt_root else nxt_root - 1, t0 + 14 * STEP, 2 * STEP - 20, 70)
        # melody
        for st8, ln8, pn in MEL[sec][bi]:
            add(0, n(pn), t0 + st8 * TPB // 2, ln8 * TPB // 2 - 24, 86 if st8 == 0 else 78)
            if sec in DOUBLE: add(4, n(pn), t0 + st8 * TPB // 2 + 8, ln8 * TPB // 2 - 40, 62)
        # drums
        for s in range(16):
            st = t0 + s * STEP
            if s % 2 == 0: add(9, 42, st, 60, 52 if s % 4 == 0 else 38)               # closed hi-hat on eighths
            add(9, 70, st, 40, 34 if s % 2 == 0 else 24)                              # shaker on sixteenths
        for s in (0, 6, 8, 14): add(9, 36, t0 + s * STEP, 80, 62 if s in (0, 8) else 48)   # kick
        for e in CLAVE[bar_no % 2]: add(9, 37, t0 + e * TPB // 2, 60, 74)             # cross-stick
        bar_no += 1

ev.sort(key=lambda e: (e[0], e[1]))
tr = mido.MidiTrack(); tr.append(mido.MetaMessage('set_tempo', tempo=mido.bpm2tempo(BPM), time=0))
tr.append(mido.MetaMessage('track_name', name='Slow Crossing', time=0))
last = 0
for t, _, m in ev:
    m.time = t - last; last = t; tr.append(m)
mid = mido.MidiFile(ticks_per_beat=TPB); mid.tracks.append(tr)
out = sys.argv[1] if len(sys.argv) > 1 else 'slow_crossing.mid'
mid.save(out)
print(out, bar_no, 'bars', round(bar_no * 4 * 60 / BPM, 1), 's')
