#!/usr/bin/env python3
"""Cible playplus-1.3.0-own : l'invité PO12 (guest/po12, d'après ulnd/po-12), câblé par docs/correspondance/po12.json.

  * PO12.pgi seul dans /Guests : chargé depuis le menu d'allumage ;
  * l'écran (le LCD) dessiné, les bandes : BPM 80 ;
  * pad r1 c0 (= 1) : le son 1 ;
  * B9 (= BPM) : 120 ;
  * B7 (= PLAY) : le pattern de démonstration du site joue (du son) ; capture ;
  * B8 (= WRITE), pad r1 c2 (= 3) : le son 1 posé au pas 3 (vide dans le pattern de démonstration) ; ✱ (B1) tenu +
    B5 (= PLAY) : sauvé sur la carte, /Guests/PO12/patterns.json au format du site (16 patterns de 16 pas), le pas 3
    du pattern 1 avec le son 1 (et le pas 8 de la démonstration toujours là) ;
    /Guests/PO12/po12.txt (réglages) écrit.

usage: TARGET=playplus-1.3.0-own scripts/test.sh vdev_own_po12   (guest/po12/build_po12.py d'abord)"""
import json
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vdev'))
from device import CFW_RAM, ROOT, Checks, clean_card, open_device, snapshot_for, work_dir  # noqa: E402
from vdev_guest_sd import out_peak, sd_put  # noqa: E402
from vdev_own_loom import O  # noqa: E402
import hle  # noqa: E402


def texts(vp):
    return [a[2] for n, a in vp.eve.cmd_log if n == 'TEXT' and len(a) > 2]


def main():
    check = Checks()
    pgi = os.path.join(ROOT, 'guest', 'po12', 'po12.pgi')
    if not os.path.exists(pgi):
        print('pas de po12.pgi : python3 guest/po12/build_po12.py')
        return 1
    clean_card(sys.argv[1])
    snapshot_for(sys.argv[1])
    img = os.path.join(work_dir(), 'sd.img')
    env = dict(os.environ, MTOOLS_SKIP_CHECK='1')
    subprocess.run(['mmd', '-i', img, '::/Guests'], env=env, capture_output=True)
    subprocess.run(['mdeltree', '-i', img, '::/Guests/PO12'], env=env, capture_output=True)
    sd_put(img, '/Guests/PO12.pgi', open(pgi, 'rb').read())
    s = open_device(sys.argv[1])
    vp = s.vp
    hle.enable_audio(vp)
    d = os.path.join(work_dir(), 'shots')
    os.makedirs(d, exist_ok=True)
    st = 0
    for _ in range(60):
        st = vp.r32(CFW_RAM)
        m = st and vp.r32(st + 4) == 1 and vp.r32(st + O['menu'])
        if m and vp.r32(m) == 1:
            break
        s.run_ms(200)
    s.run_ms(800)
    s.turn(-40, after_ms=300)                             # le premier invité : PO12
    s.tap(6, after_ms=100)
    for _ in range(80):
        if vp.r32(st + O['pgi']) and vp.r32(st + O['ready']):
            break
        s.run_ms(200)
    check('PO12 chargé', vp.r32(st + O['ready']) == 1)
    vp.eve.max_log = 200000
    vp.eve.cmd_log.clear()
    s.run_ms(1200)
    t = texts(vp)
    check('bandes : BPM 80', 'BPM' in t and '80' in t, str(sorted(set(t)))[:200])
    s.vp.eve.screenshot(os.path.join(d, 'own_po12_1_lcd.png'), 2)

    vp.inputs.pad(1, 0, 0)                                # 1
    pk = 0
    for _ in range(10):
        s.run_ms(10)
        pk = max(pk, out_peak(vp))
    vp.inputs.pad(1, 0, 1)
    check('pad r1 c0 (= 1) : le son 1', pk > 300, str(pk))
    s.run_ms(800)

    vp.eve.cmd_log.clear()
    s.tap(9, after_ms=400)                                # BPM
    s.run_ms(300)
    check('B9 (= BPM) : 120', '120' in texts(vp), str(sorted(set(texts(vp))))[:200])

    s.tap(7, after_ms=100)                                # PLAY
    pk = 0
    for _ in range(80):
        s.run_ms(20)
        pk = max(pk, out_peak(vp))
    check('B7 (= PLAY) : le pattern de démonstration joue', pk > 300, str(pk))
    s.vp.eve.screenshot(os.path.join(d, 'own_po12_2_play.png'), 2)
    s.tap(7, after_ms=300)                                # arrêt

    s.tap(8, after_ms=300)                                # WRITE
    vp.inputs.pad(1, 2, 0); s.run_ms(80); vp.inputs.pad(1, 2, 1); s.run_ms(300)   # 3 : le son 1 au pas 3 (vide)
    s.vp.eve.screenshot(os.path.join(d, 'own_po12_3_write.png'), 2)
    vp.inputs.button(1, 0); s.run_ms(100)                 # ✱ tenu
    vp.inputs.button(5, 0); s.run_ms(80); vp.inputs.button(5, 1); s.run_ms(100)   # + PLAY : sauver
    vp.inputs.button(1, 1)
    s.run_ms(1500)
    r = subprocess.run(['mtype', '-i', img, '::/Guests/PO12/patterns.json'], capture_output=True, env=env)
    ok = False
    try:
        pj = json.loads(r.stdout)
        ok = len(pj) == 16 and all(len(p['notes']) == 16 for p in pj) and pj[0]['notes'][2] == [{'note': 1}] and pj[0]['notes'][7] == [{'note': 1}]
        detail = str(pj[0]['notes'])[:200]
    except Exception as e:  # noqa: BLE001
        detail = repr(e) + ' ' + repr(r.stdout[:200])
    check('✱ + PLAY : patterns.json au format du site, le son 1 au pas 3', ok, detail)
    r = subprocess.run(['mtype', '-i', img, '::/Guests/PO12/po12.txt'], capture_output=True, env=env)
    check('po12.txt (réglages) écrit, tempo 120', r.returncode == 0 and r.stdout.startswith(b'120 '), repr(r.stdout[:40]))
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
