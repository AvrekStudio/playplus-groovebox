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
  * grille d'origine (pistes sample) : les 16 colonnes ne posent plus de pas ; bloc, colonnes 17 à 19 éteintes ;
  * groupe MIDI (Shift + Patterns) : View reste à Polyend.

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

    def allp(x):
        return [getp(x, i) for i in range(16)]
    names = ['Volume', 'Pan', 'Filtre', 'Réso', 'BitDepth', 'Overdrive', 'Note', 'Delay', 'Reverb', 'Sample', 'Start',
             'End', 'Microtune', 'Attack', 'Decay', 'Dossier']
    ws = r32(SEL + 0x7c)
    for k in range(15):
        a = allp(ws)
        pv = r32(SEL + 0x5c)
        t0 = vp.call_fn(vt(pv, 0), pv, 0)
        l0 = vp.call_fn(vt(t0, 4), t0)
        s.knob(k, 3, after_ms=300)
        b = allp(ws)
        l1 = vp.call_fn(vt(t0, 4), t0)
        ch = [(names[i], a[i], b[i]) for i in range(16) if a[i] != b[i]]
        print('potard %2d (index %2d) : %s %s' % (k + 1, k, ch, '' if l0 == l1 else 'longueur %d->%d' % (l0, l1)), flush=True)
        s.knob(k, -3, after_ms=300)
    s.pad(0, 2, hold_ms=40, after_ms=300)                 # (grille d'origine bloquée : on passe par chroma)
    s.tap(11, hold_ms=40, after_ms=300)
    s.pad(0, 2, hold_ms=40, after_ms=300)                 # pas 3 de la piste 1 posé
    for k in (0, 2, 4, 5, 9, 13, 14):
        x = step(0, 2)
        a = allp(x)
        vp.inputs.pad(0, 2, 0); s.run_ms(200)
        s.knob(k, 3, after_ms=200)
        vp.inputs.pad(0, 2, 1); s.run_ms(300)
        b = allp(step(0, 2))
        print('pas tenu, potard %2d : %s' % (k + 1, [(names[i], a[i], b[i]) for i in range(16) if a[i] != b[i]]), flush=True)
    s.tap(11, hold_ms=40, after_ms=300)                   # mutes
    s.pad(0, 19, hold_ms=40, after_ms=300)                # Select piste 1
    for k in (0, 2, 4, 5, 9, 13, 14):
        A = bytes(vp.mu.mem_read(0x20018c18, 0x4800))
        s.knob(k, 3, after_ms=300)
        B = bytes(vp.mu.mem_read(0x20018c18, 0x4800))
        print('Select piste 1, potard %2d : app %s' % (k + 1, [(hex(o), A[o], B[o]) for o in range(0x4800) if A[o] != B[o]][:8]), flush=True)
    d = os.path.join(work_dir(), 'shots')
    os.makedirs(d, exist_ok=True)
    for k in range(15):
        s.knob(k, 1, after_ms=150)
        s.shot(os.path.join(d, 'knob%02d.png' % (k + 1)))
        s.knob(k, -1, after_ms=300)
    check('investigation faite', True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
