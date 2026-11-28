#!/usr/bin/env python3
"""Investigation (pas un test) : comment le firmware officiel range et joue un pas d'une piste sample.

Lit, au Play+ virtuel, l'objet pas (vtable, getParam de chaque paramètre : verrouillé ou non), les pas par défaut de
la sélection, et ce que changent : poser un pas, tourner un potard sans pas tenu, tourner en tenant le pas.
Adresses (notes FreePlay, docs/FIRMWARE_NOTES.md) : contrôleur = app 0x20018c18 + 0x38, sélection = contrôleur + 0x2c,
vue du pattern = *(sélection + 0x5c) ; vt[0](pv, piste) -> piste ; vt[0](piste, pas) -> pas ; pas vt+0x18 getParam.

usage: TARGET=playplus-1.3.0-base NOBUILD=1 scripts/test.sh probe_steps"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from device import CFW_RAM, Checks, open_device  # noqa: E402

SEL = 0x20018c18 + 0x38 + 0x2c
NAMES = ['Volume', 'Pan', 'Filter', 'Reso', 'BitDepth', 'Overdrive', 'Note', 'Delay', 'Reverb', 'Sample', 'Start',
         'End', 'Microtune', 'Attack', 'Decay', 'Folder']
OUT = CFW_RAM + 0xF0


def main():
    check = Checks()
    s = open_device(sys.argv[1])
    vp = s.vp
    r32 = vp.r32
    s.run_ms(3000)

    def vt(o, k):
        return r32(r32(o) + k)

    def step(t, i):
        pv = r32(SEL + 0x5c)
        trk = vp.call_fn(vt(pv, 0), pv, t)
        return trk, vp.call_fn(vt(trk, 0), trk, i)

    def params(st):
        out = []
        for i in range(16):
            vp.mu.mem_write(OUT, b'\0\0\0\0')
            ok = vp.call_fn(vt(st, 0x18), st, i, OUT) & 0xff
            v = struct.unpack('<h', bytes(vp.mu.mem_read(OUT, 2)))[0]
            out.append((NAMES[i], ok, v))
        return out

    def show(tag, st):
        on = vp.call_fn(vt(st, 0x0c), st) & 0xff
        typ = vp.call_fn(vt(st, 0x40), st)
        print('== %s : pas %#x on=%d type=%d vtable=%#x' % (tag, st, on, typ, r32(st)))
        print('   ' + '  '.join('%s%s=%d' % (n, '*' if ok else '', v) for n, ok, v in params(st)))
        print('   octets : ' + bytes(vp.mu.mem_read(st, 64)).hex())

    trk, st = step(0, 0)
    print('vue du pattern %#x, piste 1 %#x (vtable %#x), longueur %d' % (r32(SEL + 0x5c), trk, r32(trk),
                                                                         vp.call_fn(vt(trk, 4), trk)))
    print('vtable du pas : ' + ' '.join('%02x:%#x' % (k, vt(st, k)) for k in range(0, 0x60, 4)))
    d0, d1, fl = r32(SEL + 0x7c), r32(SEL + 0x80), vp.mu.mem_read(SEL + 0x84, 1)[0]
    print('pas par défaut : %#x %#x (choix %d)' % (d0, d1, fl))
    show('avant, piste 1 pas 1', st)
    for d in (d0, d1):
        if d:
            show('pas par défaut %#x' % d, d)
    s.pad(0, 0, after_ms=400)                             # poser un pas
    show('après le tap', st)
    s.knob(11, 10, after_ms=400)                          # Filtre, sans pas tenu
    show('filtre +10 sans pas tenu : le pas', st)
    for d in (d0, d1):
        if d:
            show('filtre +10 sans pas tenu : pas par défaut %#x' % d, d)
    vp.inputs.pad(0, 0, 0)                                # tenu + filtre
    s.run_ms(200)
    s.knob(11, 5, after_ms=300)
    vp.inputs.pad(0, 0, 1)
    s.run_ms(300)
    show('tenu + filtre +5 : le pas', st)
    _, st2 = step(0, 4)
    s.pad(0, 4, after_ms=400)                             # un 2e pas : ce qu'il reçoit
    show('2e pas posé (pas 5)', st2)
    check('investigation faite', True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
