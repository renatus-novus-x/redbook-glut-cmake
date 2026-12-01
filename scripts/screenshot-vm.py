#!/usr/bin/env python3
"""Launch every built sample under Xvfb :98, grab one frame with ffmpeg
x11grab, auto-crop to the non-black region, and record the outcome."""
import os, subprocess, sys, time, signal
from PIL import Image

BUILD = sys.argv[1] if len(sys.argv) > 1 else 'build'
OUT = sys.argv[2] if len(sys.argv) > 2 else 'docs/screenshots/ubuntu'
os.makedirs(OUT, exist_ok=True)
samples = [l.strip() for l in open('samples.txt') if l.strip()]
env = dict(os.environ, DISPLAY=':98')
results = []
for name in samples:
    raw = f'/tmp/rb/shot-{name}.png'
    proc = subprocess.Popen([os.path.join(BUILD, name)], env=env,
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(1.6)
    alive = proc.poll() is None
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'x11grab',
                    '-video_size', '1024x768', '-i', ':98', '-frames:v', '1', raw],
                   env=env, check=False)
    if alive:
        proc.terminate()
        try: proc.wait(timeout=3)
        except subprocess.TimeoutExpired: proc.kill()
    else:
        proc.wait()
    status = 'no-process' if not alive else 'blank'
    if os.path.exists(raw):
        im = Image.open(raw).convert('RGB')
        bbox = im.point(lambda p: 255 if p > 8 else 0).getbbox()
        if bbox and (bbox[2]-bbox[0]) >= 80 and (bbox[3]-bbox[1]) >= 80 and alive:
            pad = 6
            box = (max(0, bbox[0]-pad), max(0, bbox[1]-pad),
                   min(im.width, bbox[2]+pad), min(im.height, bbox[3]+pad))
            im.crop(box).save(os.path.join(OUT, name + '.png'))
            status = 'ok'
    results.append((name, status))
    print(name, status, flush=True)
with open(os.path.join(OUT, 'results.txt'), 'w') as f:
    for n, s in results:
        f.write(f'{n} {s}\n')
print('ok:', sum(1 for _, s in results if s == 'ok'), '/', len(results))
