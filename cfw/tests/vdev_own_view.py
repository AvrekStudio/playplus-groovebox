#!/usr/bin/env python3
"""Cible playplus-1.3.0-own : le mode « une piste » de View dans le Play+ d'origine (piste.c, 0.7.0).

Main rendue au Play+ d'origine (Shift + B6 tenus 2 s depuis le menu d'allumage), puis :
  * notre table de contrôles devant celle de Polyend ;
  * View : le mode s'allume (colonne 20 : la piste 1 en vert vif) ; View encore : il s'éteint ;
  * un pas (rangée 1, colonne 4) sur la piste choisie : le pas 4 de cette piste est posé (Polyend) ; au-delà de la
    longueur de la piste (16 pas au départ), les rangées 2 à 4 sont éteintes ;
  * la piste 3 choisie : un pas (rangée 1, colonne 1) pose le pas 1 de la piste 3, pas de la piste 1 ;
  * pas modèle par piste : le volume réglé sur la piste 3 n'est pas celui de la piste 1, et revient avec la piste 3 ;
  * clavier : pas tenu + touche (rangée 8, colonne 3 : E3 = 52) donne sa note au pas ;
  * (0.7.9) plus de page mutes : chroma s'allume seul, View ne fait rien ; bloc, colonnes 17 à 19 éteintes ;
  * page Audio (Shift + Patterns, l'autre groupe de pistes) : View ne fait rien (0.7.6).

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
    check('(0.8.0) région ext : signature CFWX à 0x60190b00, chroma dedans', r32(0x60190b00) == 0x58574643 and
          0x60190b00 <= sym.get('vt', 0) < 0x601a0b00, '%#x %s' % (r32(0x60190b00), sym))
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

    d = os.path.join(work_dir(), 'shots')
    os.makedirs(d, exist_ok=True)
    check('chroma allumé tout seul (0.7.9 : plus de page mutes)', led(vp, 19) == (0, 0xd0, 0x40), str(led(vp, 19)))
    s.tap(11, hold_ms=40, after_ms=300)                   # View : rien
    check('View ne fait rien : chroma reste (colonne 20 : piste 1 en vert vif, piste 2 faible)',
          led(vp, 19) == (0, 0xd0, 0x40) and led(vp, 39) == (0, 0x20, 0x08), '%s %s' % (led(vp, 19), led(vp, 39)))
    s.pad(0, 16, hold_ms=40, after_ms=300)                # colonne 17 (Mute de Polyend) : sans effet
    check('bloc, colonnes 17 à 19 éteintes', all(led(vp, r * 20 + c) == (0, 0, 0) for r in range(8) for c in (16, 17, 18)),
          str([led(vp, r * 20 + 16) for r in range(8)]))
    check('rangées 7-8 : le clavier (C3 chaud), rangée 5 éteinte', led(vp, 140) == (0x40, 0x38, 0x20) and led(vp, 80) == (0, 0, 0),
          '%s %s' % (led(vp, 140), led(vp, 80)))
    s.pad(0, 3, hold_ms=40, after_ms=300)                 # rangée 1, colonne 4 : le pas 4 de la piste 1
    check('un pas de la rangée 1 : le pas 4 (index 3) de la piste 1, pas de la piste 2', on(0, 3) == 1 and on(1, 3) == 0,
          '%d %d' % (on(0, 3), on(1, 3)))
    check('sa LED : allumée (blanc) ; rangée 2 hors de la longueur (16 pas) : éteinte',
          led(vp, 3) == (0xb4, 0xb4, 0xb4) and led(vp, 23) == (0, 0, 0), '%s %s' % (led(vp, 3), led(vp, 23)))
    s.pad(0, 3, hold_ms=40, after_ms=300)                 # (effacé)
    s.knob(10, 48, after_ms=300)                          # Track Length : la piste 1 (la dernière touchée) à 64 pas
    pv = r32(SEL + 0x5c)
    t1 = vp.call_fn(vt(pv, 0), pv, 0)
    ln = vp.call_fn(vt(t1, 4), t1)
    s.pad(2, 0, hold_ms=40, after_ms=300)                 # rangée 3, colonne 1 : le pas 33
    check('64 pas : longueur de la piste 1 = %d ; la rangée 3 pose le pas 33 (index 32)' % ln, ln == 64 and on(0, 32) == 1,
          '%d %d' % (ln, on(0, 32)))
    s.pad(2, 0, hold_ms=40, after_ms=300)
    ws = r32(SEL + 0x7c)
    v1 = getp(ws, 0)
    s.pad(2, 19, hold_ms=40, after_ms=300)                # la piste 3
    s.knob(6, -10, after_ms=300)                          # son volume (pas modèle)
    v3 = getp(ws, 0)
    s.pad(0, 0, hold_ms=40, after_ms=300)                 # un pas : le pas 1 de la piste 3
    check('piste 3 choisie : un pas posé sur elle, pas sur la piste 1', on(2, 0) == 1 and on(0, 0) == 0,
          '%d %d' % (on(2, 0), on(0, 0)))
    check('le pas posé reçoit le volume de la piste 3', getp(step(2, 0), 0) == v3, '%d %d' % (getp(step(2, 0), 0), v3))
    s.pad(0, 19, hold_ms=40, after_ms=300)                # la piste 1 : son volume à elle
    va = getp(ws, 0)
    s.pad(2, 19, hold_ms=40, after_ms=300)
    vb = getp(ws, 0)
    check('un pas modèle par piste : piste 1 %d, piste 3 %d (réglé), retrouvé' % (v1, v3), v3 != v1 and va == v1 and vb == v3,
          '%d %d %d %d' % (v1, v3, va, vb))
    vp.inputs.pad(0, 0, 0)                                # pas 1 de la piste 3 tenu + touche E3
    s.run_ms(200)
    s.pad(7, 2, hold_ms=60, after_ms=200)
    vp.inputs.pad(0, 0, 1)
    s.run_ms(300)
    check('pas tenu + touche E3 : sa note devient 52', getp(step(2, 0), 6) == 52, str(getp(step(2, 0), 6)))
    s.shot(os.path.join(d, 'own_view.png'))
    s.tap(11, hold_ms=40, after_ms=300)                   # View : rien
    check('View encore : chroma reste (clavier en rangée 8)', led(vp, 140) == (0x40, 0x38, 0x20), str(led(vp, 140)))
    vp.inputs.button(10, 0)                               # groupe MIDI : Shift + Patterns
    s.run_ms(100)
    s.tap(2, hold_ms=60, after_ms=100)
    vp.inputs.button(10, 1)
    s.run_ms(400)
    s.tap(11, hold_ms=40, after_ms=300)
    check('page Audio (Shift + Patterns) : View ne fait rien (ni chroma ni clavier vertical de Polyend, 0.7.6)',
          led(vp, 19) != (0, 0xd0, 0x40) and led(vp, 159) != (255, 255, 97), '%s %s' % (led(vp, 19), led(vp, 159)))
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
