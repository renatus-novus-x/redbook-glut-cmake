#!/usr/bin/env python3
"""Tile per-sample screenshots of one OS directory into a contact sheet
with name labels. Reads <dir>/results.txt (tab-separated name, status,
note) for the program list and statuses.

Usage: make-contact-sheet-advanced.py <screenshot-dir> <output.png>
"""
import os, sys
from PIL import Image, ImageDraw

src, out = sys.argv[1], sys.argv[2]
entries = []
for line in open(os.path.join(src, 'results.txt')):
    line = line.rstrip('\n')
    p = line.split('\t')
    if len(p) >= 2 and p[0].startswith('adv'):
        entries.append((p[0], p[1]))
    elif ': ' in line and line.split(': ', 1)[0].startswith('adv'):
        name, rest = line.split(': ', 1)
        entries.append((name, 'ok' if rest.startswith('OK') else rest.split(' -')[0].lower()))
cols, tw, th, label = 8, 220, 170, 18
rows = (len(entries) + cols - 1) // cols
sheet = Image.new('RGB', (cols * tw, rows * (th + label)), (24, 24, 24))
d = ImageDraw.Draw(sheet)
for i, (name, status) in enumerate(entries):
    x, y = (i % cols) * tw, (i // cols) * (th + label)
    p = os.path.join(src, name + '.png')
    if status == 'ok' and os.path.exists(p):
        im = Image.open(p).convert('RGB')
        im.thumbnail((tw - 8, th - 8))
        sheet.paste(im, (x + (tw - im.width) // 2, y + (th - im.height) // 2))
        tag = name
    else:
        tag = f'{name} [{status}]'
    d.text((x + 6, y + th + 3), tag, fill=(230, 230, 230))
sheet.save(out)
print('wrote', out, sheet.size)
