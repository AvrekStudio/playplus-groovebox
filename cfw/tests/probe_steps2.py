#!/usr/bin/env python3
"""Investigation (pas un test), suite de probe_steps : ce que joue un pas sample dont un paramètre n'est pas
verrouillé (bit à 0 dans le masque du pas, u16 à +38). On règle le filtre à 3 valeurs distinctes (pas par défaut,
pas posé), on efface le bit du filtre du pas, on lance la lecture et on lit la cible du filtre de l'instrument de la
piste 1 (séquenceur 0x2001e30c, vt+8 -> pattern joué ; + 0x98 : instrument ; instrument vt[0x18](1) -> cible, +2).

usage: TARGET=playplus-1.3.0-base NOBUILD=1 scripts/test.sh probe_steps2"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from device import CFW_RAM, Checks, open_device  # noqa: E402

SEL = 0x20018c18 + 0x38 + 0x2c
OUT = CFW_RAM + 0xF0


def main():
    check = Checks()
    s = open_device(sys.argv[1])
    vp = s.vp
    r32 = vp.r32
    s.run_ms(3000)
    import flows
    flows.load_samples(s, [0])                            # un sample dans la pool (break120.wav)
    s.run_ms(500)

    def vt(o, k):
        return r32(r32(o) + k)

    def step(t, i):
        pv = r32(SEL + 0x5c)
        trk = vp.call_fn(vt(pv, 0), pv, t)
        return vp.call_fn(vt(trk, 0), trk, i)

    def getp(st, i):
        vp.mu.mem_write(OUT, b'\0\0\0\0')
        ok = vp.call_fn(vt(st, 0x18), st, i, OUT) & 0xff
        return ok, struct.unpack('<h', bytes(vp.mu.mem_read(OUT, 2)))[0]

    def target(idv):
        seq = 0x2001e30c
        buf = vp.call_fn(vt(seq, 8), seq)
        inst = r32(buf + 0x98)
        t = vp.call_fn(vt(inst, 0x18), inst, idv)
        return struct.unpack('<h', bytes(vp.mu.mem_read(t + 2, 2)))[0], buf, inst

    st = step(0, 0)
    dflt = r32(SEL + 0x7c)
    s.pad(0, 0, after_ms=300)                             # un pas (copie du pas par défaut)
    vp.inputs.pad(0, 0, 0)                                # tenu : volume du pas -20 crans
    s.run_ms(200)
    s.knob(6, -20, after_ms=300)
    vp.inputs.pad(0, 0, 1)
    s.run_ms(300)
    print('pas : volume', getp(st, 0), ' pas par défaut : volume', getp(dflt, 0))
    s.tap(8, hold_ms=40, after_ms=700)                                # PLAY
    print('1. lecture, volume verrouillé -> cible %d' % target(0)[0])
    s.tap(8, hold_ms=40, after_ms=300)
    m = struct.unpack('<H', bytes(vp.mu.mem_read(st + 38, 2)))[0]
    vp.mu.mem_write(st + 38, struct.pack('<H', m & ~1))  # le volume n'est plus « à lui »
    print('bit du volume effacé : getParam ->', getp(st, 0))
    s.tap(8, hold_ms=40, after_ms=700)
    print('2. lecture, volume non verrouillé, pas par défaut inchangé -> cible %d' % target(0)[0])
    s.tap(8, hold_ms=40, after_ms=300)
    s.knob(6, -10, after_ms=300)                          # le pas par défaut : autre volume
    print('pas par défaut : volume', getp(dflt, 0))
    s.tap(8, hold_ms=40, after_ms=700)
    print('3. lecture, volume non verrouillé, pas par défaut changé -> cible %d' % target(0)[0])
    s.tap(8, hold_ms=40, after_ms=300)
    st2 = step(0, 8)                                      # un 2e pas, verrouillé, plus fort, joué avant
    s.pad(0, 8, after_ms=300)
    vp.inputs.pad(0, 8, 0)
    s.run_ms(200)
    s.knob(6, 25, after_ms=300)
    vp.inputs.pad(0, 8, 1)
    s.run_ms(300)
    print('2e pas (pas 9) : volume', getp(st2, 0))
    s.tap(8, hold_ms=40, after_ms=300)
    vals = []
    seq = 0x2001e30c
    for _ in range(60):                                   # ~ 3 s de lecture : la cible au fil des pas
        s.run_ms(50)
        tv, buf, inst = target(0)
        rd = inst + 0xd8
        v = (tv, vp.call_fn(vt(seq, 0x28), seq) & 0xff, r32(buf + 0x24), r32(rd + 0x68) >> 8, vp.mu.mem_read(rd + 0x18, 1)[0])
        if not vals or vals[-1] != v:
            vals.append(v)
    s.tap(8, hold_ms=40, after_ms=300)
    print('4. (cible volume, en lecture, pas joué, gain du lecteur /256, sonne) successifs :', vals)
    check('investigation faite', True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
