#!/usr/bin/env python3
"""Investigation (pas un test) : à quelle piste Polyend applique Track Length (potard 11, index 10).

usage: TARGET=playplus-1.3.0-base NOBUILD=1 scripts/test.sh probe_steps5"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from device import Checks, open_device  # noqa: E402

SEL = 0x20018c18 + 0x64


def main():
    check = Checks()
    s = open_device(sys.argv[1])
    vp = s.vp
    r32 = vp.r32
    s.run_ms(500)

    def vt(o, k):
        return r32(r32(o) + k)

    def lens():
        pv = r32(SEL + 0x5c)
        return [vp.call_fn(vt(vp.call_fn(vt(pv, 0), pv, t), 4), vp.call_fn(vt(pv, 0), pv, t)) for t in range(8)]

    def on(t, i):
        pv = r32(SEL + 0x5c)
        trk = vp.call_fn(vt(pv, 0), pv, t)
        st = vp.call_fn(vt(trk, 0), trk, i)
        return vp.call_fn(vt(st, 0xc), st) & 0xff
    print('départ', lens())
    s.knob(10, -4, after_ms=300)
    print('potard sans rien', lens())
    s.pad(2, 0, hold_ms=40, after_ms=300)
    s.knob(10, -4, after_ms=300)
    print('après un tap piste 3 (pas posé %d)' % on(2, 0), lens())
    vp.inputs.pad(4, 0, 0)
    s.run_ms(150)
    s.knob(10, -4, after_ms=200)
    vp.inputs.pad(4, 0, 1)
    s.run_ms(300)
    print('pas (piste 5, pas 1) tenu + potard (pas posé %d)' % on(4, 0), lens())
    vp.inputs.pad(5, 19, 0)
    s.run_ms(150)
    s.knob(10, -4, after_ms=200)
    vp.inputs.pad(5, 19, 1)
    s.run_ms(300)
    print('Select de la piste 6 tenu + potard', lens())
    s.pad(6, 19, hold_ms=40, after_ms=300)
    s.knob(10, -4, after_ms=300)
    print('tap Select piste 7 puis potard', lens())
    check('investigation faite', True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
