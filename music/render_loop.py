#!/usr/bin/env python3
"""Render slow_crossing.mid through FluidR3_GM (MIT) to a seamless loop: the reverb/release tail that runs past the end is
folded back onto the start, so the file loops with no gap. 48 kHz stereo 16-bit WAV. usage: render_loop.py in.mid out.wav [reverb]"""
import sys, wave, numpy as np, mido, tinysoundfont
sys.path.insert(0, '/home/kryptik/handhelds/sf3000-work/tubularix-music')
from render_wav import SF, SR, reverb
mid_path, out, rev = sys.argv[1], sys.argv[2], float(sys.argv[3]) if len(sys.argv) > 3 else 0.22
syn = tinysoundfont.Synth(gain=-3, samplerate=SR); sf = syn.sfload(SF)
m = mido.MidiFile(mid_path); chunks = []; carry = 0.0; sel = set(); progs = {}
def gen(sec):
    global carry
    carry += sec * SR; k = int(carry); carry -= k
    if k > 0: chunks.append(np.frombuffer(syn.generate(k), dtype=np.float32).copy())
loop_sec = 0.0
for msg in m:
    gen(msg.time); loop_sec += msg.time
    if msg.type == 'program_change': progs[msg.channel] = msg.program
    if msg.type == 'note_on' and msg.velocity > 0:
        if msg.channel not in sel:
            syn.program_select(msg.channel, sf, 128 if msg.channel == 9 else 0, progs.get(msg.channel, 0)); sel.add(msg.channel)
        syn.noteon(msg.channel, msg.note, msg.velocity)
    elif msg.type in ('note_off', 'note_on'): syn.noteoff(msg.channel, msg.note)
    elif msg.type == 'control_change': syn.control_change(msg.channel, msg.control, msg.value)
# the loop is a whole number of bars: 32 bars at the file's tempo
tempo = [x.tempo for x in m.tracks[0] if x.type == 'set_tempo'][0]
L = int(round(32 * 4 * tempo / 1e6 * SR))
gen(6.0)
a = np.concatenate(chunks).reshape(-1, 2).astype(np.float64)
a = reverb(a, rev)                      # adds its own tail
tail = a[L:]; a = a[:L].copy()
a[:len(tail)] += tail[:L]
pk = np.abs(a).max()
pcm = (np.clip(a / pk * 0.9, -1, 1) * 32767).astype('<i2')
with wave.open(out, 'wb') as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes(pcm.tobytes())
print(f'{out}: {len(pcm)/SR:.2f}s loop, raw peak {pk:.2f}')
