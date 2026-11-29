#!/usr/bin/env python3
"""Investigation (pas un test) : pads figés sur chroma après mutes. Cible playplus-1.3.0-own : le mode « une piste » de View dans le Play+ d'origine (piste.c, 0.7.0).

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

    def works(tag, t=0, c=5):
        before = on(t, c)
        s.pad(0, c, hold_ms=40, after_ms=300)
        after = on(t, c)
        s.pad(0, c, hold_ms=40, after_ms=300)
        print('%-60s pas %d : %d -> %d %s' % (tag, c, before, after, 'OK' if after != before else 'FIGÉ'), flush=True)
        return after != before

    s.tap(11, hold_ms=40, after_ms=300)                   # chroma
    works('chroma, au départ')
    # A : pas tenu sur chroma, View, lâché sur mutes
    vp.inputs.pad(0, 3, 0); s.run_ms(200)
    s.tap(11, hold_ms=40, after_ms=300)
    vp.inputs.pad(0, 3, 1); s.run_ms(300)
    s.tap(11, hold_ms=40, after_ms=300)
    works('A : pas tenu, View, lâché sur mutes, retour')
    # B : pas tenu, changement de piste, lâché
    vp.inputs.pad(0, 7, 0); s.run_ms(200)
    s.pad(1, 19, hold_ms=40, after_ms=200)
    vp.inputs.pad(0, 7, 1); s.run_ms(300)
    works('B : pas tenu, piste 2, lâché', t=1)
    s.pad(0, 19, hold_ms=40, after_ms=200)
    works('B : retour piste 1')
    # C : mutes, jeu sur le bloc
    for col in (16, 17, 18, 19):
        s.tap(11, hold_ms=40, after_ms=300)
        s.pad(2, col, hold_ms=40, after_ms=200)
        s.pad(2, col, hold_ms=40, after_ms=200)
        s.pad(4, col, hold_ms=900, after_ms=200)          # tenu longtemps
        s.tap(11, hold_ms=40, after_ms=300)
        works('C : mutes, colonne %d (taps + tenu), retour' % (col + 1))
    # D : mutes, pad du bloc tenu pendant View
    s.tap(11, hold_ms=40, after_ms=300)
    vp.inputs.pad(3, 16, 0); s.run_ms(200)
    s.tap(11, hold_ms=40, after_ms=300)
    vp.inputs.pad(3, 16, 1); s.run_ms(300)
    works('D : mutes, bloc tenu pendant View')
    # E : mutes, grille tapée, Shift, Play
    s.tap(11, hold_ms=40, after_ms=300)
    for r in range(8):
        s.pad(r, r, hold_ms=40, after_ms=100)
    s.tap(10, hold_ms=40, after_ms=200)
    s.tap(8, hold_ms=40, after_ms=800)
    s.tap(11, hold_ms=40, after_ms=300)
    works('E : mutes, grille + Shift + Play, retour')
    s.tap(8, hold_ms=40, after_ms=300)
    # F : Shift tenu sur mutes + bloc (pages), View
    s.tap(11, hold_ms=40, after_ms=300)
    vp.inputs.button(10, 0); s.run_ms(100)
    s.pad(0, 17, hold_ms=40, after_ms=200)
    vp.inputs.button(10, 1); s.run_ms(300)
    s.tap(11, hold_ms=40, after_ms=300)
    works('F : mutes, Shift + bloc, retour')
    m0 = r32(0x20018c18 + 0x38 + 0x24b4)
    for btn in range(0, 16):
        if btn in (10, 11):
            continue
        s.tap(11, hold_ms=40, after_ms=300)               # mutes
        s.tap(btn, hold_ms=40, after_ms=400)
        m = r32(0x20018c18 + 0x38 + 0x24b4)
        s.tap(11, hold_ms=40, after_ms=300)               # chroma ?
        ok = works('G : mutes, bouton %d, retour (mode pads %#x / %#x)' % (btn, m, m0))
        if not ok or not r32(r32(CFW_RAM) + 0) or True:
            pass
        if r32(0x20018c18 + 0x38 + 0x24b4) != m0:
            s.tap(btn, hold_ms=40, after_ms=400)          # (rendre)
    for btn in (11,):
        s.tap(11, hold_ms=40, after_ms=300)
        vp.inputs.button(10, 0); s.run_ms(100)
        s.tap(btn, hold_ms=40, after_ms=300)
        vp.inputs.button(10, 1); s.run_ms(300)
        m = r32(0x20018c18 + 0x38 + 0x24b4)
        s.tap(11, hold_ms=40, after_ms=300)
        works('H : mutes, Shift + View, View (mode pads %#x / %#x)' % (m, m0))
    print('page affichée', r32(0x20018c18 + 0x2448))
    check('investigation faite', True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
