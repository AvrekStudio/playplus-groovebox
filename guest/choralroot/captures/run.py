import os, subprocess, sys, json
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(__file__))
from scenarios import S
OUT = os.path.expanduser('~/src/choral/shots/png'); os.makedirs(OUT, exist_ok=True)
EMU = os.path.expanduser('~/src/choral/linemu/emu'); ROOT = os.path.expanduser('~/src/choral/ChoralRootFM1')
env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
only = sys.argv[1:]
def run(s):
    name, _, _, _, script = s
    if only and name not in only: return
    pre = 'wait 1500\n' if script is None else 'wait 4000\nbtn C4 100\nwait 1200\n' + script
    p = f'/tmp/cr/s_{name}.txt'
    open(p, 'w').write(pre + f'shot {OUT}/{name}.png\n')
    r = subprocess.run([EMU, '--headless', '--no-midi', '--script', p], cwd=ROOT, env=env, capture_output=True, text=True, timeout=300)
    if 'screenshot' not in r.stdout: print('ECHEC', name, r.stdout[-300:])
with ThreadPoolExecutor(8) as ex: list(ex.map(run, S))
json.dump([dict(name=a, title=b, group=c, gesture=d) for a, b, c, d, _ in S], open(OUT + '/../manifest.json', 'w'), ensure_ascii=False, indent=1)
# doublons : une capture identique à la précédente de sa série (même nom sans le dernier numéro) est retirée
import hashlib, re
m = json.load(open(OUT + '/../manifest.json')); keep = []; last = {}
for e in m:
    f = '%s/%s.png' % (OUT, e['name'])
    if not os.path.exists(f): continue
    h = hashlib.sha1(open(f, 'rb').read()).hexdigest(); ser = re.sub(r'_\d+$', '', e['name'])
    if last.get(ser) == h or h in [x.get('h') for x in keep if re.sub(r'_\d+$', '', x['name']) == ser]:
        os.remove(f); continue
    last[ser] = h; e['h'] = h; keep.append(e)
for e in keep: e.pop('h')
json.dump(keep, open(OUT + '/../manifest.json', 'w'), ensure_ascii=False, indent=1); print(len(keep), 'captures')
