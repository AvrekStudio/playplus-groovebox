#!/usr/bin/env python3
"""Cible playplus-1.3.0-own : le réglage « Toucher potards » du menu Avrek OS (own.c, 0.9.0).

Carte sans invité. Au menu d'allumage, la dernière entrée « Toucher potards : actif » ; un clic la passe à « coupe »
et écrit « 1000 » dans /avrek.txt (2e caractère : DIRT, 0.10.0 ; 3e : debug, 0.10.1). Main rendue au Play+ d'origine : sa table de contrôles, sauf le toucher
(stock_touch) ; un toucher de potard n'arrive plus à Polyend (fw_in_track, 0x600d9d6c, jamais appelé), tourner un
potard marche toujours (fw_in_knob appelé). Sans ce réglage (au retour : actif), le toucher arrive.

usage: TARGET=playplus-1.3.0-own scripts/test.sh vdev_own_touch"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vdev'))
from device import Checks, clean_card, open_device, work_dir  # noqa: E402

CFW_RAM = 0x20002700
LISTENER = 0x20018c34
FW_IN_TRACK = 0x600d9d6c
FW_IN_KNOB = 0x600d9d3c


def texts(vp):
    return [a[2] for n, a in vp.eve.cmd_log if n == 'TEXT' and len(a) > 2]


def main():
    check = Checks()
    clean_card(sys.argv[1])
    s = open_device(sys.argv[1])
    vp = s.vp
    vp.eve.max_log = 200000
    for _ in range(50):
        if vp.r32(CFW_RAM) and vp.r32(vp.r32(CFW_RAM) + 4) == 1:
            break
        s.run_ms(200)
    s.run_ms(1500)
    st = vp.r32(CFW_RAM)
    menu = vp.r32(st + 300)
    n = vp.r32(menu)
    cur = lambda: vp.r32(menu + 4)                        # noqa: E731
    vp.eve.cmd_log.clear()
    s.turn(6, after_ms=400)                               # tout en bas (« DMA », 0.10.4), puis « Toucher potards »
    s.turn(-3, after_ms=400)
    check('avant-dernière entrée : « Toucher potards : actif »', cur() == n + 3 and 'Toucher potards : actif' in texts(vp),
          '%d %s' % (cur(), sorted(set(texts(vp)))[:12]))
    vp.eve.cmd_log.clear()
    s.tap(6, after_ms=600)                                # clic
    s.run_ms(300)
    check('un clic : « Toucher potards : coupe »', 'Toucher potards : coupe' in texts(vp), str(sorted(set(texts(vp)))[:12]))
    import subprocess
    r = subprocess.run(['mtype', '-i', os.path.join(work_dir(), 'sd.img'), '::/avrek.txt'], capture_output=True,
                       env=dict(os.environ, MTOOLS_SKIP_CHECK='1'))
    txt = r.stdout if r.returncode == 0 else None
    check('/avrek.txt = « 1000 » (toucher coupé, DIRT d’origine, debug affiché, DMA non)', txt == b'1000', repr(txt))
    calls = {'t': 0, 'k': 0}
    vp.hook_addr(FW_IN_TRACK, lambda vp: calls.__setitem__('t', calls['t'] + 1))
    vp.hook_addr(FW_IN_KNOB, lambda vp: calls.__setitem__('k', calls['k'] + 1))
    s.turn(-2, after_ms=300)                              # « Play+ d'origine »
    s.tap(6, after_ms=1500)
    s.run_ms(1500)
    m = {}
    for line in open(os.path.join(work_dir(), 'link.map')):
        p = line.split()
        if len(p) == 2:
            m[p[1]] = int(p[0], 16)
    check('Play+ d’origine : notre table (toucher filtré) devant les contrôles', vp.r32(st + 4) == 0 and
          vp.r32(LISTENER) == m.get('stock_vt'), '%#x %s' % (vp.r32(LISTENER), hex(m.get('stock_vt', 0))))
    vp.inputs.touch(3, 0)
    s.run_ms(200)
    vp.inputs.touch(3, 1)
    s.run_ms(200)
    s.knob(3, 1, after_ms=300)
    check('toucher coupé : rien n’arrive à Polyend ; tourner, si', calls['t'] == 0 and calls['k'] >= 1, str(calls))
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
