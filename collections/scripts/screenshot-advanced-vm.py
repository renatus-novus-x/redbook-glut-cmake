#!/usr/bin/env python3
"""Launch every built SGI Advanced sample under Xvfb :98, grab one frame
with ffmpeg x11grab, auto-crop to the non-black region, and record the
outcome (status, exit code, first stderr line) per program.

Usage: screenshot-advanced-vm.py [build-dir] [out-dir]

Run-time data: progs/advanced programs run with cwd=build/run/advanced
(all glut-data files + Times-Italic.bw + vox.bin in one flat directory);
progs/advanced97 programs run with cwd=build/run/advanced97 (a data/
symlink to the advanced97 data directory plus the same files flat).
Programs that take an image file name on the command line are given the
canonical sample image, mirroring the upstream course usage.
"""
import os, subprocess, sys, time
from PIL import Image

BUILD = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else 'build-advanced')
OUT = os.path.abspath(sys.argv[2] if len(sys.argv) > 2
                      else 'collections/docs/screenshots/ubuntu')
LOGDIR = '/tmp/adv-shots/logs'
os.makedirs(OUT, exist_ok=True)
os.makedirs(LOGDIR, exist_ok=True)
os.makedirs('/tmp/adv-shots', exist_ok=True)

# Command-line arguments per target (image-driven samples).
ARGS = {
    'adv_genmipmap':    ['mandrill.rgb'],
    'adv_imgproc':      ['mandrill.rgb'],
    'adv_warp':         ['mandrill.rgb'],
    'adv_mipmap_lines': ['mandrill.rgb'],
    'adv_projtex':      ['mandrill.rgb'],
    'adv_textile':      ['mandrill.rgb'],
    'adv_textrim':      ['tree.rgb'],
    'adv_textext':      ['OpenGL'],
    'adv97_fire':       ['data/explosion0.rgba', 'data/mandrill256.rgb'],
    'adv97_projtex':    ['data/mandrill256.rgb'],
    'adv97_texmovie':   ['data/small%d.rgb' % i for i in range(6)],
    'adv97_textile':    ['data/mandrill256.rgb'],
}

targets = sorted(f for f in os.listdir(BUILD)
                 if (f.startswith('adv_') or f.startswith('adv97_'))
                 and not f.endswith('_egl')
                 and os.access(os.path.join(BUILD, f), os.X_OK)
                 and os.path.isfile(os.path.join(BUILD, f)))
print('targets:', len(targets), flush=True)

env = dict(os.environ, DISPLAY=':98')
results = []
for name in targets:
    raw = f'/tmp/adv-shots/shot-{name}.png'
    if os.path.exists(raw):
        os.unlink(raw)
    cwd = os.path.join(BUILD, 'run',
                       'advanced97' if name.startswith('adv97_') else 'advanced')
    logf = open(os.path.join(LOGDIR, name + '.log'), 'wb')
    proc = subprocess.Popen([os.path.join(BUILD, name)] + ARGS.get(name, []),
                            cwd=cwd, env=env, stdout=logf, stderr=logf)
    time.sleep(3.0)
    alive = proc.poll() is None
    if alive:
        subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'x11grab',
                        '-video_size', '1024x768', '-i', ':98',
                        '-frames:v', '1', raw], env=env, check=False)
        proc.terminate()
        try:
            proc.wait(timeout=3)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()
    else:
        proc.wait()
    logf.close()
    note = ''
    with open(os.path.join(LOGDIR, name + '.log'), errors='replace') as f:
        for line in f:
            line = line.strip()
            if line:
                note = line[:160]
                break
    if not alive:
        status = f'exit(rc={proc.returncode})'
    else:
        status = 'blank'
        if os.path.exists(raw):
            im = Image.open(raw).convert('RGB')
            bbox = im.point(lambda p: 255 if p > 8 else 0).getbbox()
            if bbox and (bbox[2] - bbox[0]) >= 80 and (bbox[3] - bbox[1]) >= 80:
                pad = 6
                box = (max(0, bbox[0] - pad), max(0, bbox[1] - pad),
                       min(im.width, bbox[2] + pad), min(im.height, bbox[3] + pad))
                im.crop(box).save(os.path.join(OUT, name + '.png'))
                status = 'ok'
    results.append((name, status, note))
    print(name, status, '|', note, flush=True)

with open(os.path.join(OUT, 'results.txt'), 'w') as f:
    for n, s, note in results:
        f.write(f'{n}\t{s}\t{note}\n')
print('ok:', sum(1 for _, s, _ in results if s == 'ok'), '/', len(results))
