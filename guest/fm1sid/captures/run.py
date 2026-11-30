# Lance les scénarios (scenarios.py) sur le banc (harness), en parallèle ; captures PNG + manifest.json, doublons retirés.
import os, subprocess, sys, json, hashlib, re
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from scenarios import S
OUT = os.path.expanduser('~/src/choral/sidshots/png'); os.makedirs(OUT, exist_ok=True)
EXE = os.path.expanduser('~/src/fm1-sid/build/pp/harness')
def run(s):
    name, _, _, _, script = s
    p = f'/tmp/sid/s_{name}.txt'
    open(p, 'w').write('wait 1200\n' + script + f'shot /tmp/sid/{name}.ppm\n')
    r = subprocess.run([EXE, p], capture_output=True, text=True, timeout=600)
    if 'screenshot' not in r.stdout: print('ECHEC', name, r.stdout[-300:], r.stderr[-300:]); return
    Image.open(f'/tmp/sid/{name}.ppm').save(f'{OUT}/{name}.png', optimize=True)
os.makedirs('/tmp/sid', exist_ok=True)
with ThreadPoolExecutor(8) as ex: list(ex.map(run, S))
keep, seen = [], {}
for a, b, c, d, _ in S:
    f = f'{OUT}/{a}.png'
    if not os.path.exists(f): continue
    h = hashlib.sha1(Image.open(f).tobytes()).hexdigest()
    if h in seen: print('doublon', a, '=', seen[h]); os.remove(f); continue
    seen[h] = a; keep.append(dict(name=a, title=b, group=c, gesture=d))
json.dump(keep, open(OUT + '/../manifest.json', 'w'), ensure_ascii=False, indent=1); print(len(keep), 'captures')
