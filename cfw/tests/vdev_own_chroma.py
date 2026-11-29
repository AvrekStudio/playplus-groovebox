#!/usr/bin/env python3
"""Cible playplus-1.3.0-own : chroma (le mode « une piste » de View) avec les autres pages de Polyend et les potards
(piste.c, 0.7.3).

Main rendue au Play+ d'origine, puis :
  * bug des pads figés (29/11) : mutes, Patterns, View : rien (0.7.4 : ni chroma ni clavier de Polyend) ; idem sur la
    page du bouton 9 ;
    Patterns refermé, View : chroma, un pas répond ; chroma, Patterns : les pads sont à Polyend (pas de pas posé),
    Patterns refermé : chroma revient (LED) et un pas répond ;
  * potard 7 (Volume) sans pas tenu : le pas modèle et les pas de la piste 1 qui avaient l'ancienne valeur la
    reçoivent ; un pas avec un p-lock de volume (réglé pas tenu) le garde ; un pas de la piste 2 n'est pas touché ;
  * potard 15 (Move) sans pas tenu : la piste du bloc seule bouge (piste 1 : son pas 1 part ; piste 2 : rien).

usage: vdev_own_view.py <image.ppf>"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from device import CFW_RAM, Checks, clean_card, open_device, work_dir  # noqa: E402
import hle  # noqa: E402

APP = 0x20018c18
SEL = APP + 0x64
OUT = CFW_RAM + 0xF0


def led(vp, i):
    fr = bytes(vp.mu.mem_read(vp.r32(0x20004d84 + 4) + 48 * i, 48))

    def comp(o):
        return sum(1 << (7 - k) for k in range(8) if fr[o + 1 + k] == 0x07)
    return comp(16), comp(0), comp(32)


def main():
    check = Checks()
    clean_card(sys.argv[1])
    s = open_device(sys.argv[1])
    vp = s.vp
    r32 = vp.r32
    hle.enable_audio(vp)
    for _ in range(50):
        if r32(CFW_RAM) and r32(r32(CFW_RAM) + 4) == 1:
            break
        s.run_ms(200)
    s.run_ms(1500)
    st = r32(CFW_RAM)
    vp.inputs.button(10, 0)                               # Shift + B6 tenus 2 s : main rendue au Play+ d'origine
    vp.inputs.button(6, 0)
    s.run_ms(2300)
    vp.inputs.button(6, 1)
    vp.inputs.button(10, 1)
    s.run_ms(1500)
    sym = {}
    for line in open(os.path.join(work_dir(), 'link.map')):
        p = line.split()
        if len(p) >= 2 and p[-1] == 'piste_listener_vt':
            sym['vt'] = int(p[0], 16)
    check('Play+ d’origine, notre table de contrôles devant la sienne',
          r32(st + 4) == 0 and 'vt' in sym and r32(0x20018c34) == sym['vt'], '%s %#x' % (sym, r32(0x20018c34)))
    def vt(o, k):
        return r32(r32(o) + k)

    def step(t, i):
        pv = r32(SEL + 0x5c)
        trk = vp.call_fn(vt(pv, 0), pv, t)
        return vp.call_fn(vt(trk, 0), trk, i)

    def on(t, i):
        x = step(t, i)
        return vp.call_fn(vt(x, 0xc), x) & 0xff

    def getp(x, i):
        vp.mu.mem_write(OUT, b'\0\0\0\0')
        vp.call_fn(vt(x, 0x18), x, i, OUT)
        return struct.unpack('<h', bytes(vp.mu.mem_read(OUT, 2)))[0]

    MODE = 0x20018c18 + 0x24ec
    grid = r32(MODE)

    def ok_step(c=5, t=0):
        b = on(t, c)
        s.pad(0, c, hold_ms=40, after_ms=300)
        a = on(t, c)
        s.pad(0, c, hold_ms=40, after_ms=300)
        return a != b
    s.tap(2, hold_ms=40, after_ms=400)                    # mutes : Patterns
    m_pat = r32(MODE)
    bloc0 = [led(vp, r * 20 + c) for r in range(8) for c in range(16, 20)]
    s.tap(11, hold_ms=40, after_ms=300)                   # View : rien (0.7.4)
    bloc1 = [led(vp, r * 20 + c) for r in range(8) for c in range(16, 20)]
    check('mutes, Patterns ouvert, View : rien (même page, même bloc, pas de clavier)',
          r32(MODE) == m_pat != grid and bloc1 == bloc0, '%#x %s / %s' % (r32(MODE), bloc0, bloc1))
    while r32(MODE) != grid:                              # (refermer : Patterns encore, autant qu'il faut)
        s.tap(2, hold_ms=40, after_ms=400)
        if vp.ms > 10 ** 9:
            break
    d = os.path.join(work_dir(), 'shots')
    os.makedirs(d, exist_ok=True)
    s.tap(9, hold_ms=40, after_ms=400)                    # bouton 9 (B9) : une autre page
    m9 = r32(MODE)
    s.shot(os.path.join(d, 'bouton9.png'))
    bloc0 = [led(vp, r * 20 + c) for r in range(8) for c in range(16, 20)]
    s.tap(11, hold_ms=40, after_ms=300)
    bloc1 = [led(vp, r * 20 + c) for r in range(8) for c in range(16, 20)]
    check('page du bouton 9, View : rien', m9 != grid and r32(MODE) == m9 and bloc1 == bloc0, '%#x %#x' % (m9, r32(MODE)))
    for _ in range(3):
        if r32(MODE) == grid:
            break
        s.tap(9, hold_ms=40, after_ms=400)
    s.tap(11, hold_ms=40, after_ms=300)                   # chroma
    check('Patterns refermé, View : chroma, un pas répond', led(vp, 19) == (0, 0xd0, 0x40) and ok_step(), str(led(vp, 19)))
    s.tap(2, hold_ms=40, after_ms=400)                    # chroma : Patterns
    b = on(0, 6)
    s.pad(0, 6, hold_ms=40, after_ms=300)
    check('chroma, Patterns ouvert : les pads sont à Polyend (pas de pas posé)', on(0, 6) == b and r32(MODE) != grid,
          '%d %#x' % (on(0, 6), r32(MODE)))
    for _ in range(3):
        if r32(MODE) == grid:
            break
        s.tap(2, hold_ms=40, after_ms=400)
    s.run_ms(300)
    check('Patterns refermé : chroma revient (LED) et un pas répond', led(vp, 19) == (0, 0xd0, 0x40) and ok_step(),
          str(led(vp, 19)))
    # potard 7 (Volume, index 6) : pas 1 et 2 de la piste 1, p-lock de volume sur le pas 2 ; pas 1 de la piste 2
    s.pad(1, 19, hold_ms=40, after_ms=300)
    s.pad(0, 0, hold_ms=40, after_ms=300)
    s.pad(0, 19, hold_ms=40, after_ms=300)
    s.pad(0, 0, hold_ms=40, after_ms=300)
    s.pad(0, 1, hold_ms=40, after_ms=300)
    vp.inputs.pad(0, 1, 0)
    s.run_ms(200)
    s.knob(6, -8, after_ms=200)
    vp.inputs.pad(0, 1, 1)
    s.run_ms(300)
    ws = r32(SEL + 0x7c)
    v0, lock, t2 = getp(ws, 0), getp(step(0, 1), 0), getp(step(1, 0), 0)
    s.knob(6, 5, after_ms=400)
    v1 = getp(ws, 0)
    print('volume : modèle %d -> %d, pas 1 %d, pas 2 %d (p-lock %d), piste 2 %d (avant %d)' %
          (v0, v1, getp(step(0, 0), 0), getp(step(0, 1), 0), lock, getp(step(1, 0), 0), t2))
    check('potard 7 sans pas tenu : le pas modèle et le pas 1 de la piste 1 prennent le volume',
          v1 != v0 and getp(step(0, 0), 0) == v1, '%d %d %d' % (v0, v1, getp(step(0, 0), 0)))
    check('le pas 2 garde son p-lock de volume', lock != v0 and getp(step(0, 1), 0) == lock, '%d %d' % (lock, getp(step(0, 1), 0)))
    check('la piste 2 n’est pas touchée', getp(step(1, 0), 0) == t2, '%d %d' % (t2, getp(step(1, 0), 0)))
    s.run_ms(300)
    check('LED : pas 1 sans p-lock en blanc, pas 2 avec p-lock en violet (0.7.6)',
          led(vp, 0) == (0xb4, 0xb4, 0xb4) and led(vp, 1) == (0xb4, 0x28, 0xff), '%s %s' % (led(vp, 0), led(vp, 1)))
    # potard 15 (Move, index 14)
    before1 = [on(0, i) for i in range(16)]
    before2 = [on(1, i) for i in range(16)]
    s.knob(14, 1, after_ms=400)
    after1 = [on(0, i) for i in range(16)]
    after2 = [on(1, i) for i in range(16)]
    print('Move : piste 1 %s -> %s ; piste 2 %s -> %s' % (before1, after1, before2, after2))
    check('potard 15 (Move) : la piste 1 bouge, pas la piste 2', after1 != before1 and after2 == before2,
          '%s %s' % (after1, after2))
    check('Select de Polyend rendu comme avant (aucune piste)', vp.mu.mem_read(0x20018c18 + 0x70, 1)[0] == 0,
          str(vp.mu.mem_read(0x20018c18 + 0x70, 1)[0]))
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
