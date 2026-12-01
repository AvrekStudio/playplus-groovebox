#!/usr/bin/env python3
"""Cible playplus-1.3.0-own (0.10.1) : le menu d'allumage au-delà de 16 invités, et le réglage « Valeurs de debug ».

  * 24 .pgi sur la carte (23 factices « AA00.pgi »… copiés avant le vrai) : les 24 listés (MENU_MAX 40), par ordre
    alphabétique (le vrai, « ZZ… » ici, en dernier) ; avant 0.10.1, les invités au-delà de 16 manquaient ;
  * la dernière entrée « Valeurs de debug : affichees » ; un clic : « masquees », /avrek.txt = « 001 » ;
  * l'invité chargé (son .pgi : $DBG_PGI, sinon guest/fm1sid/fm1sid.pgi, renommé ZZFM1SID.pgi) : (0.10.2) ses bandes
    sont vides, aucun texte (ni les noms des potards, ni CPU, PIC, CALC, MAP).

usage: TARGET=playplus-1.3.0-own scripts/test.sh vdev_own_debug"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vdev'))
from device import CFW_RAM, ROOT, Checks, clean_card, cstr, open_device, snapshot_for, work_dir  # noqa: E402
from vdev_guest_sd import sd_put  # noqa: E402
from vdev_own_loom import O  # noqa: E402


def texts(vp):
    return [a[2] for n, a in vp.eve.cmd_log if n == 'TEXT' and len(a) > 2]


def main():
    check = Checks()
    pgi = os.environ.get('DBG_PGI') or os.path.join(ROOT, 'guest', 'fm1sid', 'fm1sid.pgi')
    if not os.path.exists(pgi):
        print('pas de .pgi (%s) : guest/felucca_build.py fm1sid' % pgi)
        return 1
    clean_card(sys.argv[1])
    snapshot_for(sys.argv[1])
    img = os.path.join(work_dir(), 'sd.img')
    env = dict(os.environ, MTOOLS_SKIP_CHECK='1')
    subprocess.run(['mmd', '-i', img, '::/Guests'], env=env, capture_output=True)
    subprocess.run(['mdel', '-i', img, '::/avrek.txt'], env=env, capture_output=True)
    for k in range(23):
        sd_put(img, '/Guests/AA%02d.pgi' % k, b'x')
    sd_put(img, '/Guests/ZZFM1SID.pgi', open(pgi, 'rb').read())
    s = open_device(sys.argv[1])
    vp = s.vp
    st, m = 0, 0
    for _ in range(60):
        st = vp.r32(CFW_RAM)
        m = st and vp.r32(st + 4) == 1 and vp.r32(st + O['menu'])
        if m and vp.r32(m) == 1:
            break
        s.run_ms(200)
    s.run_ms(1000)
    n = vp.r32(m) if m else 0
    names = [cstr(vp, m + 8 + 24 * i) for i in range(n)] if m else []
    check('24 invités listés (plus de 16)', n == 24, str(n))
    check('par ordre alphabétique, le vrai en dernier', names == sorted(names, key=str.lower) and names[-1:] == ['ZZFM1SID.pgi'],
          str(names[:3] + names[-2:]))
    vp.eve.cmd_log.clear()
    s.turn(40, after_ms=400)                              # tout en bas : (0.10.4) « DMA ecran »
    check('dernière entrée : « DMA ecran : non »', any(t.startswith('DMA ecran : non') for t in texts(vp)),
          str(sorted(set(texts(vp)))[:12]))
    vp.eve.cmd_log.clear()
    s.tap(6, after_ms=600)
    s.run_ms(300)
    check('un clic : « DMA ecran : oui »', 'DMA ecran : oui' in texts(vp), str(sorted(set(texts(vp)))[:12]))
    s.turn(-1, after_ms=400)                              # « Valeurs de debug »
    vp.eve.cmd_log.clear()
    s.tap(6, after_ms=600)
    s.run_ms(300)
    check('un clic : « masquees »', 'Valeurs de debug : masquees' in texts(vp), str(sorted(set(texts(vp)))[:12]))
    r = subprocess.run(['mtype', '-i', img, '::/avrek.txt'], capture_output=True, env=env)
    check('/avrek.txt = « 0011 » (debug masqué, DMA oui)', r.returncode == 0 and r.stdout == b'0011', repr(r.stdout))
    s.turn(-6, after_ms=400)                              # le dernier invité (n-1) : 6 lignes plus haut
    s.tap(6, after_ms=100)
    for _ in range(80):
        if vp.r32(st + O['pgi']) and vp.r32(st + O['ready']):
            break
        s.run_ms(200)
    check('invité chargé', vp.r32(st + O['ready']) == 1)
    check('(0.10.4) DMA de l\'écran actif par le réglage (dma_off 0, sans /Guests/dma.on)', vp.r32(st + 0x548) == 0,
          str(vp.r32(st + 0x548)))
    vp.eve.cmd_log.clear()
    vp.eve.max_log = 200000
    s.run_ms(1500)
    t = set(texts(vp))
    check('bandes vides : aucun texte (ni potards, ni CPU, PIC, CALC, MAP)', not t, str(sorted(t))[:200])
    d = os.path.join(work_dir(), 'shots')
    os.makedirs(d, exist_ok=True)
    s.vp.eve.screenshot(os.path.join(d, 'own_debug_masque.png'), 2)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
