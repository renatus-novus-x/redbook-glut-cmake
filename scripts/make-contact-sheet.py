#!/usr/bin/env python3
"""Tile per-sample screenshots into one contact sheet with name labels."""
import os, sys
from PIL import Image, ImageDraw
src = sys.argv[1]           # directory with <sample>.png + results.txt
out = sys.argv[2]           # output png
samples = [l.strip() for l in open('samples.txt') if l.strip()]
status = {}
rp = os.path.join(src, 'results.txt')
if os.path.exists(rp):
    for line in open(rp):
        p = line.split()
        if len(p) == 2: status[p[0]] = p[1]
cols, tw, th, label = 7, 220, 170, 18
rows = (len(samples) + cols - 1) // cols
sheet = Image.new('RGB', (cols * tw, rows * (th + label)), (24, 24, 24))
d = ImageDraw.Draw(sheet)
for i, name in enumerate(samples):
    x, y = (i % cols) * tw, (i // cols) * (th + label)
    p = os.path.join(src, name + '.png')
    if os.path.exists(p) and status.get(name, 'ok') == 'ok':
        im = Image.open(p).convert('RGB')
        im.thumbnail((tw - 8, th - 8))
        sheet.paste(im, (x + (tw - im.width) // 2, y + (th - im.height) // 2))
        tag = name
    else:
        tag = f"{name} [{status.get(name, 'missing')}]"
    d.text((x + 6, y + th + 3), tag, fill=(230, 230, 230))
sheet.save(out)
print('wrote', out, sheet.size)
