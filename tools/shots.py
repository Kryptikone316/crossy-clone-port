#!/usr/bin/env python3
"""Run a test binary headless with a pad script and make a contact sheet of the chosen frames.
usage: shots.py <binary> <outdir> <maxframes> <shot frames, comma list> <keys> [seed] [cols]   (env CROSSY_* passes through; for qemu: QEMU=... SYSROOT=...)"""
import os, subprocess, sys, glob
from PIL import Image
binary, out, maxf, frames, keys = sys.argv[1:6]
seed = sys.argv[6] if len(sys.argv) > 6 else "5"
cols = int(sys.argv[7]) if len(sys.argv) > 7 else 2
os.makedirs(out, exist_ok=True)
for f in glob.glob(out + "/*.ppm"): os.remove(f)
env = dict(os.environ, CROSSY_SEED=seed, CROSSY_MAXFRAMES=maxf, CROSSY_SHOT_DIR=out, CROSSY_SHOT_FRAMES=frames, CROSSY_KEYS=keys)
cmd = [binary]
if os.environ.get("QEMU"): cmd = [os.environ["QEMU"], "-L", os.environ["SYSROOT"], binary]
subprocess.run(cmd, env=env, stderr=subprocess.DEVNULL)
fs = sorted(glob.glob(out + "/*.ppm"))
ims = [Image.open(f) for f in fs]
w, h = ims[0].size
rows = (len(ims) + cols - 1) // cols
sheet = Image.new("RGB", (w * cols, h * rows))
for i, im in enumerate(ims): sheet.paste(im, ((i % cols) * w, (i // cols) * h))
sheet.save(out + "/sheet.png")
print(len(fs), "frames ->", out + "/sheet.png")
