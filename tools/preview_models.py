import sys; sys.path.insert(0, '.')
import art_models as M
from PIL import Image
items = []
for k in ('grass', 'grass_flower', 'grass_pebble', 'road', 'road_plain'): items.append(M.tile(k)[0])
for k in ('car_blue', 'car_orange', 'taxi', 'police', 'truck', 'ambulance'):
    for d in (1, -1): items.append(M.vehicle(k, d)[0])
for k in ('chicken', 'duck', 'cat'):
    for f in 'FBLR': items.append(M.character(k, f)[0])
for s in ('red', 'green'): items.append(M.light(s)[0])
for m in ('gold', 'silver', 'bronze'): items.append(M.cup(m)[0])
W = 1000; x = y = 8; rowh = 0; sheet = Image.new('RGBA', (W, 700), (0, 162, 232, 255))
for im in items:
    if x + im.width > W: x = 8; y += rowh + 8; rowh = 0
    sheet.alpha_composite(im, (x, y)); x += im.width + 8; rowh = max(rowh, im.height)
sheet.crop((0, 0, W, y + rowh + 8)).save('/tmp/claude-1000/-home-kryptik/f280a4ba-3d61-4e1d-a0f1-b5dae9d019e2/scratchpad/models.png')
print(len(items), 'sprites')
