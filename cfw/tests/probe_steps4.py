#!/usr/bin/env python3
"""Investigation (pas un test) : la page affichée (Shift + colonnes 16..19) et la pose d'un pas d'une autre page.

usage: TARGET=playplus-1.3.0-base NOBUILD=1 scripts/test.sh probe_steps4"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from device import Checks, open_device  # noqa: E402

APP = 0x20018c18
CTRL = APP + 0x38
SEL = CTRL + 0x2c
SPAN = 0x4700


def main():
    check = Checks()
    s = open_device(sys.argv[1])
    vp = s.vp
    r32 = vp.r32
    s.run_ms(500)

    def vt(o, k):
        return r32(r32(o) + k)

    def on(t, i):
        pv = r32(SEL + 0x5c)
        trk = vp.call_fn(vt(pv, 0), pv, t)
        st = vp.call_fn(vt(trk, 0), trk, i)
        return vp.call_fn(vt(st, 0xc), st) & 0xff

    snaps = []
    for col in (16, 17, 18, 19, 16):
        vp.inputs.button(10, 0)
        s.run_ms(100)
        s.pad(0, col, hold_ms=60, after_ms=100)
        vp.inputs.button(10, 1)
        s.run_ms(300)
        snaps.append(bytes(vp.mu.mem_read(APP, SPAN)))
    for o in range(0, SPAN, 4):
        v = [struct.unpack_from('<I', x, o)[0] for x in snaps]
        if v[:4] in ([0, 1, 2, 3], [1, 2, 3, 4]) or (v[0] == v[4] and len(set(v)) == 4):
            print('page ? +%#x (app) = %s' % (o, v))
    # la longueur de la piste 1 : 64 pas pour voir les pages (potard Track Length 10)
    pv = r32(SEL + 0x5c)
    trk = vp.call_fn(vt(pv, 0), pv, 0)
    print('longueur piste 1 :', vp.call_fn(vt(trk, 4), trk))
    s.knob(10, 48, after_ms=300)
    print('longueur après +48 :', vp.call_fn(vt(trk, 4), trk))
    vp.inputs.button(10, 0)                               # page 3
    s.run_ms(100)
    s.pad(0, 18, hold_ms=60, after_ms=100)
    vp.inputs.button(10, 1)
    s.run_ms(300)
    s.pad(0, 5, hold_ms=40, after_ms=300)                 # pas 6 de la page 3 = pas 38 ?
    print('après un tap (0,5) en page 3 : pas 37 (index) =', on(0, 37), ' pas 5 =', on(0, 5))
    check('investigation faite', True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
