#!/usr/bin/env python3
"""Investigation (pas un test) pour le mode « une piste » de View : l'état de page, le groupe audio / MIDI, le mode
de View, la tête de lecture de chaque piste, le potard Note, et (étude Digitakt) ce que joue un paramètre sample non
verrouillé. Sorties en texte.

usage: TARGET=playplus-1.3.0-base NOBUILD=1 scripts/test.sh probe_steps3"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from device import CFW_RAM, Checks, open_device  # noqa: E402
import flows  # noqa: E402
import hle  # noqa: E402

APP = 0x20018c18
CTRL = APP + 0x38
SEL = CTRL + 0x2c
OUT = CFW_RAM + 0xF0
SPAN = 0x4700


def main():
    check = Checks()
    s = open_device(sys.argv[1])
    vp = s.vp
    r32 = vp.r32
    s.run_ms(300)
    flows.load_samples(s, [0])
    hle.enable_audio(vp)

    def vt(o, k):
        return r32(r32(o) + k)

    def snap():
        return bytes(vp.mu.mem_read(APP, SPAN))

    def diff(a, b, tag):
        out = []
        for o in range(0, SPAN, 4):
            x, y = struct.unpack_from('<I', a, o)[0], struct.unpack_from('<I', b, o)[0]
            if x != y:
                out.append('+%#x:%#x->%#x' % (o, x, y))
        print('%s : %d mots changés : %s' % (tag, len(out), ' '.join(out[:40])))

    def step(t, i):
        pv = r32(SEL + 0x5c)
        trk = vp.call_fn(vt(pv, 0), pv, t)
        return vp.call_fn(vt(trk, 0), trk, i)

    def getp(st, i):
        vp.mu.mem_write(OUT, b'\0\0\0\0')
        ok = vp.call_fn(vt(st, 0x18), st, i, OUT) & 0xff
        return ok, struct.unpack('<h', bytes(vp.mu.mem_read(OUT, 2)))[0]

    # E. View
    a = snap()
    print('mode courant %#x (vtable %#x)' % (r32(CTRL + 0x24b4), r32(r32(CTRL + 0x24b4))))
    s.tap(11, hold_ms=40, after_ms=400)
    b = snap()
    print('après View : mode %#x (vtable %#x)' % (r32(CTRL + 0x24b4), r32(r32(CTRL + 0x24b4))))
    diff(a, b, 'View')
    s.tap(11, hold_ms=40, after_ms=400)
    print('après View x2 : mode %#x (vtable %#x)' % (r32(CTRL + 0x24b4), r32(r32(CTRL + 0x24b4))))
    # B. page (Shift + colonne 17 de la rangée 0 ?) et groupe audio / MIDI (Shift + Patterns)
    a = snap()
    vp.inputs.button(10, 0)
    s.run_ms(100)
    s.pad(0, 17, hold_ms=60, after_ms=100)
    vp.inputs.button(10, 1)
    s.run_ms(300)
    b = snap()
    diff(a, b, 'Shift + pad (0,17)')
    vp.inputs.button(10, 0)
    s.run_ms(100)
    s.pad(0, 16, hold_ms=60, after_ms=100)
    vp.inputs.button(10, 1)
    s.run_ms(300)
    a = snap()
    vp.inputs.button(10, 0)
    s.run_ms(100)
    s.tap(2, hold_ms=60, after_ms=100)
    vp.inputs.button(10, 1)
    s.run_ms(400)
    b = snap()
    diff(a, b, 'Shift + Patterns (audio -> MIDI)')
    vp.inputs.button(10, 0)
    s.run_ms(100)
    s.tap(2, hold_ms=60, after_ms=100)
    vp.inputs.button(10, 1)
    s.run_ms(400)
    # D. le potard Note (work step)
    dflt = r32(SEL + 0x7c)
    n0 = getp(dflt, 6)
    s.knob(1, 1, after_ms=300)
    n1 = getp(dflt, 6)
    s.knob(1, 3, after_ms=300)
    n2 = getp(dflt, 6)
    s.knob(1, -4, after_ms=300)
    print('Note du work step : %s, +1 cran %s, +3 crans %s' % (n0, n1, n2))
    # C. tête de lecture : pas 1 de la piste 1, et piste 2 ; mots du pattern joué qui bougent avec la lecture
    s.pad(0, 0, hold_ms=40, after_ms=100)
    s.pad(1, 0, hold_ms=40, after_ms=100)
    seq = r32(APP + 0x10)
    s.tap(8, hold_ms=40, after_ms=300)
    buf = vp.call_fn(vt(seq, 8), seq)
    print('en lecture %d, pattern joué %#x, tête +0x24 = %d' % (vp.call_fn(vt(seq, 0x28), seq) & 0xff, buf, r32(buf + 0x24)))
    hist = []
    for _ in range(6):
        hist.append((r32(buf + 0x24), bytes(vp.mu.mem_read(buf, 0x98 + 2 * 0xbb4))))
        s.run_ms(140)
    moving = []
    for o in range(0, 0x98 + 2 * 0xbb4, 4):
        vals = [struct.unpack_from('<I', h[1], o)[0] for h in hist]
        heads = [h[0] for h in hist]
        if vals == heads or (len(set(vals)) > 2 and all(v < 64 for v in vals)):
            moving.append('+%#x:%s' % (o, vals))
    print('têtes +0x24 :', [h[0] for h in hist])
    print('mots qui suivent la lecture :', ' '.join(moving[:20]))
    s.tap(8, hold_ms=40, after_ms=300)
    # A. Digitakt : volume non verrouillé
    st = step(0, 0)
    vp.inputs.pad(0, 0, 0)
    s.run_ms(150)
    s.knob(6, -20, after_ms=200)
    vp.inputs.pad(0, 0, 1)
    s.run_ms(300)
    inst = r32(buf + 0x98)

    def vol():
        t = vp.call_fn(vt(inst, 0x18), inst, 0)
        return struct.unpack('<h', bytes(vp.mu.mem_read(t + 2, 2)))[0]
    print('pas : volume', getp(st, 0), 'work step : volume', getp(dflt, 0))
    s.tap(8, hold_ms=40, after_ms=400)
    print('lecture, volume du pas verrouillé -> cible', vol())
    s.tap(8, hold_ms=40, after_ms=300)
    m = struct.unpack('<H', bytes(vp.mu.mem_read(st + 38, 2)))[0]
    vp.mu.mem_write(st + 38, struct.pack('<H', m & ~1))
    s.knob(6, 10, after_ms=300)
    print('bit effacé ; work step : volume', getp(dflt, 0))
    s.tap(8, hold_ms=40, after_ms=400)
    print('lecture, volume du pas non verrouillé -> cible', vol())
    s.tap(8, hold_ms=40, after_ms=300)
    check('investigation faite', True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
