#!/usr/bin/env python3
"""Capture le LCD de po-12 web (ulnd/po-12, MIT, © Jake Chvatal) segment par segment, pour l'invité PO12.

Le LCD du site est fait de dessins SVG dont chaque morceau passe d'une classe « hidden » (gris clair) à « visible »
(presque noir) : un afficheur à segments, comme un vrai LCD. On compile le site en local (bun, vite), on l'ouvre dans
Chrome sans fenêtre, on fige ses minuteries, on éteint tous les segments (l'image de fond), puis on allume chacun à son
tour : la différence avec le fond donne son masque. Le métronome (retourné par scaleX selon le temps) donne deux
masques. Sortie dans DEST : base.png, seg_NNNN.png (masque 8 bits), segments.json (bloc, cadre, attributs).
usage: capture.py DEST   (le dépôt dans ~/src/po-12, bun installé)"""
import asyncio
import json
import os
import subprocess
import sys
import time

REPO = os.path.expanduser('~/src/po-12')
DSF = 4
BLOCKS = ['metronomeModeContainer', 'timeBox', 'beatsContainer', 'playPauseIcons', 'sewingMachineBlock',
          'coolFigureBlock', 'patternIndicator', 'soundTumblerLineBox']

FREEZE = """
(() => { const st = window.setTimeout, si = window.setInterval, raf = window.requestAnimationFrame;
  window.__freeze = false;
  window.setTimeout = (f, d, ...a) => window.__freeze ? 0 : st(f, d, ...a);
  window.setInterval = (f, d, ...a) => window.__freeze ? 0 : si(f, d, ...a);
  window.requestAnimationFrame = f => window.__freeze ? 0 : raf(f); })();
"""

JS_SEGS = """(blocks) => {
  window.__freeze = true;
  for (let i = 1; i < 100000; i++) { clearTimeout(i); clearInterval(i); }
  const lcd = [...document.querySelectorAll('div')].find(d => /(^|\\s)_lcd_/.test(d.className));
  const L = lcd.getBoundingClientRect();
  // les classes « visible » / « hidden » de chaque module CSS (suffixe haché)
  const mods = {};
  for (const sh of document.styleSheets) { let rules; try { rules = sh.cssRules; } catch (e) { continue; }
    for (const r of rules) { const m = (r.selectorText || '').match(/\\._(visible|hidden)_([a-z0-9]+)_\\d+/g);
      if (m) for (const s of m) { const p = s.slice(1).split('_'); (mods[p[2]] = mods[p[2]] || {})[p[1]] = s.slice(1); } } }
  const segs = [];
  lcd.querySelectorAll('*').forEach(el => {
    const toks = [...el.classList];
    const beat = toks.some(t => /^_beat_/.test(t));   // (les 16 pas : celui en cours n'a pas de classe à reconnaître)
    const t = toks.find(t => /^_(visible|hidden)_[a-z0-9]+_\\d+$/.test(t)) || (toks.includes('undefined') || beat ? 'undefined' : null);
    if (!t) return;
    let mod = t === 'undefined' ? null : t.split('_')[2];
    if (!mod) { // (classes.active absent du module : « undefined » ; le module du LCD)
      mod = Object.keys(mods).find(k => (lcd.className || '').includes(k)); }
    let b = el, block = null;
    while (b && b !== lcd) { const c = (b.className && b.className.baseVal !== undefined) ? b.className.baseVal : (b.className || '');
      const hit = blocks.find(k => new RegExp('_' + k + '_').test(c)); if (hit) { block = hit; break; } b = b.parentElement; }
    const r = el.getBoundingClientRect();
    segs.push({el, mod, on0: !/^_hidden_/.test(t), block, x: r.x - L.x, y: r.y - L.y, w: r.width, h: r.height,
      show: el.getAttribute('data-anim-show'), hide: el.getAttribute('data-anim-hide'), spool: el.getAttribute('data-spool'),
      tag: el.tagName.toLowerCase(), text: (el.textContent || '').trim().slice(0, 12)});
  });
  window.__segs = segs; window.__mods = mods; window.__lcd = lcd;
  const bl = {}; for (const k of blocks) { const e = [...lcd.querySelectorAll('*')].find(x => {
      const c = (x.className && x.className.baseVal !== undefined) ? x.className.baseVal : (x.className || ''); return new RegExp('_' + k + '_').test(c); });
    if (e) { const r = e.getBoundingClientRect(); bl[k] = [r.x - L.x, r.y - L.y, r.width, r.height]; } }
  return {lcd: [L.x, L.y, L.width, L.height], blocks: bl, mods,
    segs: segs.map(({el, ...s}) => s)};
}"""

JS_SET = """(on) => { // on : liste des index allumés ; les autres éteints
  const S = window.__segs, M = window.__mods;
  S.forEach((s, i) => { const el = s.el, m = M[s.mod] || {};
    for (const t of [...el.classList]) if (/^_(visible|hidden)_/.test(t) || t === 'undefined') el.classList.remove(t);
    el.classList.add(on.includes(i) ? (m.visible || 'undefined') : (m.hidden)); });
}"""


async def main(dest):
    from playwright.async_api import async_playwright
    os.makedirs(dest, exist_ok=True)
    app = '/tmp/po12app'
    if not os.path.isdir(os.path.join(app, 'dist')):
        subprocess.run(['rm', '-rf', app]); subprocess.run(['cp', '-r', REPO, app], check=True)
        subprocess.run(['rm', '-rf', os.path.join(app, '.git')])
        # (la copie seulement) bobines A / B à 0 au départ : tous leurs niveaux en « hidden », donc vus comme segments
        # (allumés, ils portent classes.active, absent du module : pas de classe à reconnaître)
        f = os.path.join(app, 'src', 'components', 'PocketOperator', 'PocketOperator.tsx')
        t = open(f).read().replace('useState(4)', 'useState(0)')
        open(f, 'w').write(t)
        subprocess.run(['bun', 'install'], cwd=app, check=True, capture_output=True)
        subprocess.run(['bun', 'run', 'build'], cwd=app, check=True, capture_output=True)
    srv = subprocess.Popen(['npx', 'vite', 'preview', '--port', '4174', '--strictPort'], cwd=app,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(4)
    try:
        async with async_playwright() as p:
            b = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox', '--no-proxy-server'])
            pg = await b.new_page(viewport={'width': 1400, 'height': 1000}, device_scale_factor=DSF)
            await pg.add_init_script(FREEZE)
            await pg.goto('http://localhost:4174/', timeout=30000)
            await pg.wait_for_timeout(2500)
            await pg.add_style_tag(content='[class*=firstIntroCardBox]{display:none!important}'
                                   '[class*=_lcd_]{box-shadow:none!important}')
            await pg.wait_for_timeout(300)
            info = await pg.evaluate(JS_SEGS, BLOCKS)
            x, y, w, h = info['lcd']
            clip = {'x': x, 'y': y, 'width': w, 'height': h}
            met = "document.querySelector('[class*=_metronomeContainer_]')"
            await pg.evaluate(JS_SET, [])
            await pg.evaluate(met + ".style.visibility='hidden'")
            await pg.screenshot(path=os.path.join(dest, 'base.png'), clip=clip)
            n = len(info['segs'])
            for i in range(n):
                await pg.evaluate(JS_SET, [i])
                await pg.screenshot(path=os.path.join(dest, 'on_%04d.png' % i), clip=clip)
            await pg.evaluate(JS_SET, [])
            for k, sx in enumerate((-1, 1)):            # métronome : scaleX(-1) (temps pair), scaleX(1)
                await pg.evaluate(met + ".style.visibility='visible';" + met + ".style.transform='scaleX(%d)'" % sx)
                await pg.screenshot(path=os.path.join(dest, 'met_%d.png' % k), clip=clip)
            await b.close()
    finally:
        srv.terminate()
    json.dump(info, open(os.path.join(dest, 'segments.json'), 'w'), indent=1)
    print(n, 'segments', info['blocks'])


if __name__ == '__main__':
    asyncio.run(main(sys.argv[1]))
