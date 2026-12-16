#!/usr/bin/env python3
"""Two more original loops for the Crossy Clone port, same family as 'Slow Crossing' (compose_bossa.py):
  marimba    'Wooden Steps'      F major, 116 bpm: marimba melody over an interlocking marimba ostinato, wood percussion
  caribbean  'Island Crosswalk'  G major, 108 bpm: steel-pan melody, offbeat guitar chops, bongos/congas/cowbell, tumbao bass
Each is 32 bars (AABA, bridge on the subdominant/relative), own melody and chords, deterministic. usage: compose_styles.py <style> out.mid"""
import random, sys, mido
TPB = 480; ST = TPB // 4; BAR = TPB * 4
NOTE = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
def n(name):
    v = NOTE[name[0]]; i = 1
    while name[i] in '#b': v += 1 if name[i] == '#' else -1; i += 1
    return v + 12 * (int(name[i:]) + 1)

# melody entries are (start in sixteenths 0-15, length in sixteenths, pitch)
def e8(*items):   # helper: eighth-note grid entries (start8, len8, pitch) -> sixteenths
    return [(a * 2, b * 2, p) for a, b, p in items]

# ------------------------------------------------------------------ marimba: Wooden Steps (F major)
MCH = {  # name: (ostinato tones low..high, bass root, bass fifth, pad notes)
    'F': ([53, 60, 65, 69], 41, 48, [57, 60, 65]), 'Dm7': ([50, 57, 60, 65], 38, 45, [57, 60, 65]),
    'Bb': ([58, 62, 65, 70], 34, 41, [58, 62, 65]), 'C7': ([48, 55, 58, 64], 36, 43, [55, 58, 64]),
    'Am7': ([57, 60, 64, 67], 45, 40, [57, 60, 64]), 'Bbmaj7': ([58, 62, 65, 69], 34, 41, [62, 65, 69]),
    'C7sus': ([48, 55, 58, 65], 36, 43, [55, 58, 65]), 'Gm7': ([55, 58, 62, 65], 43, 50, [58, 62, 65]),
    'Bbm6': ([58, 61, 65, 67], 34, 41, [61, 65, 67]), 'F/C': ([48, 57, 60, 65], 36, 41, [57, 60, 65]),
}
M_A1 = ['F', 'Dm7', 'Bb', 'C7', 'F', 'Am7', 'Bbmaj7', ('C7sus', 'C7')]
M_B = ['Gm7', 'C7', 'Am7', 'Dm7', 'Bb', 'Bbm6', 'F/C', 'C7']
M_MEL_A1 = [
    e8((0,1,'C5'),(1,1,'A4'),(2,2,'C5'),(4,1,'F5'),(5,1,'E5'),(6,2,'C5')),
    e8((0,1,'D5'),(1,1,'F5'),(2,2,'A5'),(4,2,'G5'),(6,2,'F5')),
    e8((0,2,'D5'),(2,1,'F5'),(3,1,'D5'),(4,2,'Bb4'),(6,2,'D5')),
    e8((0,1,'E5'),(1,1,'G5'),(2,2,'E5'),(4,2,'C5'),(6,1,'D5'),(7,1,'E5')),
    e8((0,2,'F5'),(2,1,'A5'),(3,1,'G5'),(4,2,'F5'),(6,2,'C5')),
    e8((0,1,'A4'),(1,1,'C5'),(2,2,'E5'),(4,2,'D5'),(6,2,'C5')),
    e8((0,2,'D5'),(2,2,'F5'),(4,2,'A5'),(6,2,'F5')),
    e8((0,2,'G5'),(2,2,'F5'),(4,2,'E5'),(6,2,'C5')),
]
M_MEL_A2 = [
    e8((0,1,'F5'),(1,1,'C5'),(2,2,'A5'),(4,1,'G5'),(5,1,'F5'),(6,2,'E5')),
    e8((0,1,'F5'),(1,1,'A5'),(2,2,'D6'),(4,2,'C6'),(6,2,'A5')),
    e8((0,2,'F5'),(2,1,'D5'),(3,1,'F5'),(4,2,'D5'),(6,2,'F5')),
    e8((0,1,'G5'),(1,1,'E5'),(2,2,'G5'),(4,2,'E5'),(6,1,'F5'),(7,1,'G5')),
    e8((0,2,'A5'),(2,1,'C6'),(3,1,'A5'),(4,2,'F5'),(6,2,'A5')),
    e8((0,1,'E5'),(1,1,'G5'),(2,2,'C6'),(4,2,'A5'),(6,2,'G5')),
    e8((0,2,'F5'),(2,2,'A5'),(4,2,'D6'),(6,2,'C6')),
    e8((0,2,'Bb5'),(2,2,'G5'),(4,2,'E5'),(6,2,'G5')),
]
M_MEL_B = [
    e8((0,2,'G5'),(2,1,'F5'),(3,1,'D5'),(4,2,'Bb4'),(6,2,'D5')),
    e8((0,2,'E5'),(2,2,'G5'),(4,2,'Bb5'),(6,2,'G5')),
    e8((0,2,'A5'),(2,1,'G5'),(3,1,'E5'),(4,2,'C5'),(6,2,'E5')),
    e8((0,2,'F5'),(2,2,'A5'),(4,2,'D5'),(6,2,'F5')),
    e8((0,2,'D5'),(2,2,'F5'),(4,2,'Bb4'),(6,2,'F5')),
    e8((0,2,'Db5'),(2,2,'F5'),(4,2,'G5'),(6,2,'F5')),
    e8((0,2,'C5'),(2,2,'A4'),(4,2,'F5'),(6,2,'E5')),
    e8((0,4,'G5'),(4,2,'E5'),(6,2,'C5')),
]

# ------------------------------------------------------------------ caribbean: Island Crosswalk (G major)
CCH = {  # name: (guitar chop voicing, bass root, bass fifth)
    'G': ([55, 59, 62, 67], 43, 38), 'C': ([52, 55, 60, 64], 36, 43), 'D7': ([50, 54, 57, 60], 38, 45),
    'Em': ([52, 55, 59, 64], 40, 47), 'Am': ([52, 57, 60, 64], 45, 40),
}
C_A1 = ['G', 'C', 'G', 'D7', 'G', 'Em', 'C', 'D7']
C_B = ['C', 'C', 'G', 'G', 'Am', 'D7', 'G', 'D7']
C_MEL_A1 = [
    [(0,3,'B4'),(3,3,'D5'),(6,2,'G5'),(8,3,'F#5'),(11,3,'D5'),(14,2,'B4')],
    [(0,3,'C5'),(3,3,'E5'),(6,2,'G5'),(8,4,'E5'),(12,2,'C5'),(14,2,'E5')],
    [(0,3,'D5'),(3,3,'G5'),(6,2,'B5'),(8,3,'A5'),(11,3,'G5'),(14,2,'D5')],
    [(0,4,'A4'),(4,2,'C5'),(6,2,'D5'),(8,4,'F#5'),(12,2,'A5'),(14,2,'F#5')],
    [(0,3,'G5'),(3,3,'B5'),(6,2,'G5'),(8,3,'D5'),(11,3,'B4'),(14,2,'D5')],
    [(0,3,'E5'),(3,3,'G5'),(6,2,'B5'),(8,4,'G5'),(12,4,'E5')],
    [(0,3,'C6'),(3,3,'G5'),(6,2,'E5'),(8,3,'G5'),(11,3,'E5'),(14,2,'C5')],
    [(0,2,'D5'),(2,2,'F#5'),(4,2,'A5'),(6,2,'C6'),(8,4,'A5'),(12,4,'F#5')],
]
C_MEL_A2 = C_MEL_A1[:7] + [[(0,2,'D5'),(2,2,'F#5'),(4,2,'A5'),(6,2,'C6'),(8,8,'B5')]]
C_MEL_B = [
    [(0,4,'E5'),(4,2,'G5'),(6,2,'C6'),(8,3,'B5'),(11,3,'G5'),(14,2,'E5')],
    [(0,3,'G5'),(3,3,'E5'),(6,2,'C5'),(8,4,'E5'),(12,4,'G5')],
    [(0,3,'D5'),(3,3,'G5'),(6,2,'B5'),(8,3,'A5'),(11,3,'G5'),(14,2,'B5')],
    [(0,4,'D6'),(4,4,'B5'),(8,4,'G5'),(12,4,'D5')],
    [(0,3,'E5'),(3,3,'A5'),(6,2,'C6'),(8,3,'B5'),(11,3,'A5'),(14,2,'E5')],
    [(0,3,'F#5'),(3,3,'A5'),(6,2,'D6'),(8,4,'C6'),(12,4,'A5')],
    [(0,3,'B5'),(3,3,'G5'),(6,2,'D5'),(8,3,'G5'),(11,3,'B5'),(14,2,'D6')],
    [(0,4,'C6'),(4,4,'A5'),(8,4,'F#5'),(12,4,'D5')],
]

def build(style, out):
    rnd = random.Random({'marimba': 20261216, 'caribbean': 20261217}[style])
    ev = []
    def add(ch, note, t, dur, vel):
        t = max(0, t + rnd.randint(-4, 4)); vel = max(1, min(127, vel + rnd.randint(-4, 4)))
        ev.append((t, 1, mido.Message('note_on', channel=ch, note=note, velocity=vel, time=0)))
        ev.append((t + max(10, dur), 0, mido.Message('note_off', channel=ch, note=note, velocity=0, time=0)))
    if style == 'marimba':
        BPM, name = 116, 'Wooden Steps'
        PROG = {0: 12, 1: 12, 2: 32, 3: 89, 4: 11}; VOL = {0: 96, 1: 70, 2: 94, 3: 44, 4: 56, 9: 80}; PAN = {0: 72, 1: 46, 2: 64, 3: 84, 4: 56, 9: 64}
        FORM = [('A1', M_A1, M_MEL_A1), ('A2', M_A1[:7] + ['C7'], M_MEL_A2), ('B', M_B, M_MEL_B), ('A3', M_A1, M_MEL_A1)]
    else:
        BPM, name = 108, 'Island Crosswalk'
        PROG = {0: 114, 1: 25, 2: 32, 3: 114, 4: 16}; VOL = {0: 96, 1: 74, 2: 96, 3: 56, 4: 40, 9: 82}; PAN = {0: 66, 1: 40, 2: 64, 3: 86, 4: 76, 9: 64}
        FORM = [('A1', C_A1, C_MEL_A1), ('A2', C_A1, C_MEL_A2), ('B', C_B, C_MEL_B), ('A3', C_A1, C_MEL_A2)]
    for ch, pr in PROG.items(): ev.append((0, -2, mido.Message('program_change', channel=ch, program=pr, time=0)))
    for ch, v in VOL.items(): ev.append((0, -2, mido.Message('control_change', channel=ch, control=7, value=v, time=0)))
    for ch, v in PAN.items(): ev.append((0, -2, mido.Message('control_change', channel=ch, control=10, value=v, time=0)))
    bar_no = 0
    for sec, bars, mel in FORM:
        for bi, ch in enumerate(bars):
            t0 = bar_no * BAR
            chords = ch if isinstance(ch, tuple) else (ch,)
            seq = [(chords[0], 0, BAR if len(chords) == 1 else BAR // 2)] + ([(chords[1], BAR // 2, BAR // 2)] if len(chords) == 2 else [])
            for cname, off, length in seq:
                if style == 'marimba':
                    tones, root, fifth, pad = MCH[cname]
                    for k, s in enumerate((0, 3, 6, 8, 11, 14)):         # interlocking marimba ostinato
                        if s * ST >= off and s * ST < off + length:
                            add(1, tones[(0, 2, 1, 3, 1, 2)[k]] - (12 if k == 0 else 0), t0 + s * ST, ST * 2, 76 if s in (0, 8) else 62)
                    for p in pad: add(3, p, t0 + off, length - ST, 34)
                    for s, p, ln, v in ((0, root, 5, 92), (6, fifth, 2, 76), (8, root, 3, 84), (12, fifth, 3, 74)):
                        if s * ST >= off and s * ST < off + length: add(2, p, t0 + s * ST, ln * ST, v)
                else:
                    voic, root, fifth = CCH[cname]
                    for s in (2, 6, 10, 14):                              # offbeat guitar chops
                        if s * ST >= off and s * ST < off + length:
                            for k, p in enumerate(voic): add(1, p, t0 + s * ST + k * 5, ST, 68 if s in (6, 14) else 58)
                    for p in voic[1:3]: add(4, p + 12, t0 + off, length - ST, 30)   # soft held organ-ish pad (GM 16)
                    for s, p, ln, v in ((0, root, 5, 94), (6, fifth, 2, 80), (8, root, 3, 84), (12, fifth, 2, 72), (14, root + 12 if False else fifth, 2, 70)):
                        if s * ST >= off and s * ST < off + length: add(2, p, t0 + s * ST, ln * ST, v)
            for st, ln, pn in mel[bi]:
                add(0, n(pn), t0 + st * ST, ln * ST - 20, 88 if st == 0 else 78)
                if (style == 'marimba' and sec in ('A2', 'B', 'A3')) or (style == 'caribbean' and sec in ('B',)):
                    add(3 if style == 'caribbean' else 4, n(pn) - (12 if style == 'caribbean' else 0), t0 + st * ST + 6, ln * ST - 40, 60)
            for s in range(16):
                st = t0 + s * ST
                if style == 'marimba':
                    add(9, 70, st, 40, 36 if s % 2 == 0 else 24)                          # shaker
                    if s in (0, 6, 8, 14): add(9, 76 if s != 6 else 77, st, 50, 70)       # wood blocks
                    if s in (4, 12): add(9, 75, st, 40, 60)                               # claves
                else:
                    add(9, 70, st, 40, 38 if s % 2 == 0 else 26)                          # maracas
                    if s % 4 == 0: add(9, 61 if s % 8 == 0 else 60, st, 60, 62)           # bongos (martillo-ish)
                    if s % 4 == 2: add(9, 60, st, 60, 54)
            if style == 'marimba':
                for s in (0, 8): add(9, 36, t0 + s * ST, 80, 58)
                for s in (4, 12): add(9, 37, t0 + s * ST, 60, 52)
            else:
                for s in (0, 4, 8, 12): add(9, 36, t0 + s * ST, 80, 54 if s % 8 else 64)  # kick on every beat
                for s in (4, 12): add(9, 37, t0 + s * ST, 60, 66)                         # side stick backbeat
                for s, p, v in ((0, 64, 56), (6, 63, 72), (8, 62, 58), (10, 63, 66), (14, 62, 60)): add(9, p, t0 + s * ST, 70, v)   # congas
                for s in (0, 8): add(9, 56, t0 + s * ST, 80, 50)                          # cowbell
            bar_no += 1
    ev.sort(key=lambda e: (e[0], e[1]))
    tr = mido.MidiTrack(); tr.append(mido.MetaMessage('set_tempo', tempo=mido.bpm2tempo(BPM), time=0)); tr.append(mido.MetaMessage('track_name', name=name, time=0))
    last = 0
    for t, _, m in ev: m.time = t - last; last = t; tr.append(m)
    mid = mido.MidiFile(ticks_per_beat=TPB); mid.tracks.append(tr); mid.save(out)
    print(out, bar_no, 'bars', round(bar_no * 4 * 60 / BPM, 1), 's')

if __name__ == '__main__': build(sys.argv[1], sys.argv[2])
