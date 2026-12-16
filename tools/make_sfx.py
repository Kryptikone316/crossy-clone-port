"""Sound effects, synthesised from scratch (numpy, no samples): 48 kHz mono 16-bit. Original, CC0-style: nothing to credit."""
import numpy as np
SR = 48000
def t(sec): return np.arange(int(sec * SR)) / SR
def env(n, a=0.003, r=None, p=3.0):
    x = np.arange(n) / SR; e = np.exp(-p * x / (n / SR)) if r is None else np.exp(-x / r)
    e[:int(a * SR)] *= np.linspace(0, 1, int(a * SR)); return e
def lowpass(x, c):   # one-pole
    y = np.zeros_like(x); a = 1 - np.exp(-2 * np.pi * c / SR); s = 0.0
    for i in range(len(x)): s += a * (x[i] - s); y[i] = s
    return y
def highpass(x, c): return x - lowpass(x, c)
def fin(x, peak=0.8):
    x = x / max(1e-9, np.abs(x).max()) * peak; return (x * 32767).astype('<i2')
def noise(n, seed): return np.random.default_rng(seed).standard_normal(n)

def click(f0, f1, dur=0.05):
    tt = t(dur); f = np.linspace(f0, f1, len(tt)); return fin(np.sin(2 * np.pi * np.cumsum(f) / SR) * env(len(tt), 0.001, p=5) + 0.05 * noise(len(tt), 1) * env(len(tt), p=9), 0.6)
def step_grass(seed, cut):
    n = int(0.11 * SR); return fin(lowpass(noise(n, seed), cut) * env(n, 0.004, p=6) + 0.3 * np.sin(2 * np.pi * 110 * t(0.11)) * env(n, p=9), 0.55)
def step_road():
    n = int(0.07 * SR); return fin(highpass(noise(n, 5), 900) * env(n, 0.001, p=8) + 0.7 * np.sin(2 * np.pi * 170 * t(0.07)) * env(n, 0.001, p=10), 0.6)
def honk(f=(420, 530), dur=0.34):
    tt = t(dur); w = sum(np.sign(np.sin(2 * np.pi * q * tt)) + 0.4 * np.sin(2 * np.pi * 2 * q * tt) for q in f)
    return fin(lowpass(w, 1800) * np.minimum(1, np.minimum(tt / 0.01, (dur - tt) / 0.06)), 0.55)
def crash():
    n = int(0.9 * SR); tt = t(0.9); nz = noise(n, 9)
    body = lowpass(nz, 3500) * env(n, 0.001, r=0.18) * 1.0
    thud = np.sin(2 * np.pi * (70 - 30 * tt / 0.9) * tt) * env(n, 0.002, r=0.25) * 1.4
    clang = sum(np.sin(2 * np.pi * q * tt + k) * a for k, (q, a) in enumerate(((820, 0.5), (1370, 0.35), (2210, 0.25), (3180, 0.12)))) * env(n, 0.001, r=0.22) * 0.5
    return fin(body + thud + clang, 0.85)
def siren(dur=2.6):
    tt = t(dur); ph = np.cumsum(np.where((tt // 0.65) % 2 == 0, 760, 1010) + 14 * np.sin(2 * np.pi * 6 * tt)) / SR
    w = np.sin(2 * np.pi * ph) + 0.35 * np.sin(4 * np.pi * ph) + 0.15 * np.sin(6 * np.pi * ph)
    return fin(w * np.minimum(1, np.minimum(tt / 0.05, (dur - tt) / 0.5)), 0.5)
def hop():
    tt = t(0.09); f = np.linspace(380, 640, len(tt)); return fin(np.sin(2 * np.pi * np.cumsum(f) / SR) * env(len(tt), 0.002, p=4), 0.35)

SOUNDS = {'click': click(1500, 1000), 'move': click(1000, 800, 0.035), 'step_grass1': step_grass(1, 1400), 'step_grass2': step_grass(2, 1000),
          'step_road': step_road(), 'honk': honk(), 'honk2': honk((350, 440), 0.5), 'crash': crash(), 'siren': siren(), 'hop': hop()}
