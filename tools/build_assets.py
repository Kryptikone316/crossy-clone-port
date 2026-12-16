#!/usr/bin/env python3
"""Builds crossy.pak (sprites + sounds) and contact sheets. usage: build_assets.py <out.pak> [sheet dir]"""
import struct, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
import art_models as M
import make_sfx

out = sys.argv[1]; sheetdir = sys.argv[2] if len(sys.argv) > 2 else None
entries = []   # (kind, name, a, b, c, d, bytes)
def sprite(name, res):
    im, (ax, ay) = res
    a = np.asarray(im).astype(np.uint32)
    argb = (a[..., 3] << 24) | (a[..., 0] << 16) | (a[..., 1] << 8) | a[..., 2]
    entries.append((0, name, im.width, im.height, ax, ay, argb.astype('<u4').tobytes()))
    return im

preview = []
for i, k in enumerate(('grass', 'grass_flower', 'grass_pebble')): preview.append(sprite('t_grass%d' % i, M.tile(k)))
preview.append(sprite('t_road', M.tile('road'))); preview.append(sprite('t_roadplain', M.tile('road_plain')))
for k in ('car_blue', 'car_orange', 'taxi', 'truck', 'ambulance'):
    for d, s in ((1, 'p'), (-1, 'm')): preview.append(sprite('v_%s_%s' % (k, s), M.vehicle(k, d)))
for k in ('chicken', 'duck', 'cat', 'pigeon', 'squirrel', 'bulldog', 'crow', 'rabbit', 'goat'):
    for f in 'FBLR': preview.append(sprite('c_%s_%s' % (k, f), M.character(k, f, 1.4)))
    preview.append(sprite('m_' + k, M.character(k, 'B', 4.0, (640, 700))))
for s in ('red', 'green'): preview.append(sprite('l_' + s, M.light(s)))
for m in ('gold', 'silver', 'bronze'): preview.append(sprite('cup_' + m, M.cup(m)))
PAL = {'w': ((255, 255, 255), (120, 130, 150)), 'y': ((255, 230, 40), (200, 120, 20)), 'b': ((200, 235, 255), (30, 100, 160)), 'k': ((30, 45, 80), (120, 160, 200)), 'r': ((255, 90, 80), (140, 30, 30))}
for s in (2, 3, 5):
    for cc, (face, side) in PAL.items():
        for ch in M.G: sprite('f%d%s_%02x' % (s, cc, ord(ch)), M.glyph(ch, s, face, side))
for name, pcm in make_sfx.SOUNDS.items(): entries.append((1, name, len(pcm), make_sfx.SR, 0, 0, pcm.tobytes()))

head = bytearray(b'CRPK' + struct.pack('<II', 1, len(entries))); body = bytearray(); table = bytearray()
for kind, name, a, b, c, d, data in entries:
    nb = name.encode(); table += struct.pack('<BB', kind, len(nb)) + nb + struct.pack('<IIiiII', a, b, c, d, len(body), len(data)); body += data
tab_len = len(table); hdr_len = len(head) + 4
# data offsets are relative to the start of the data block, which follows the table
open(out, 'wb').write(bytes(head) + struct.pack('<I', tab_len) + bytes(table) + bytes(body))
print(out, len(entries), 'entries', (hdr_len + tab_len + len(body)) // 1024, 'KB')
if sheetdir:
    os.makedirs(sheetdir, exist_ok=True)
    W = 1000; x = y = 8; rowh = 0; sheet = Image.new('RGBA', (W, 1000), (0, 162, 232, 255))
    for im in preview:
        if x + im.width > W: x = 8; y += rowh + 8; rowh = 0
        sheet.alpha_composite(im, (x, y)); x += im.width + 8; rowh = max(rowh, im.height)
    sheet.crop((0, 0, W, y + rowh + 8)).save(sheetdir + '/sprites.png')
    # font sheet
    fs = Image.new('RGBA', (900, 260), (0, 162, 232, 255)); x = 8
    for ch in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:-!?/+<>()%=#*':
        im, _ = M.glyph(ch, 3, *PAL['w']); fs.alpha_composite(im, (x % 880, 8 + 40 * (x // 880))); x += 18
    fs2 = Image.new('RGBA', (900, 60), (0, 162, 232, 255)); x = 8
    for ch in 'CROSSY ROAD':
        if ch != ' ': im, _ = M.glyph(ch, 5, *PAL['w']); fs2.alpha_composite(im, (x, 10))
        x += 33
    fs.alpha_composite(fs2, (0, 100)); fs.save(sheetdir + '/font.png')
