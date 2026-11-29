#!/usr/bin/env python3
"""Investigation (pas un test) : la page Audio (Shift + Patterns). Cible playplus-1.3.0-own : le mode « une piste » de View dans le Play+ d'origine (piste.c, 0.7.0).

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

    d = os.path.join(work_dir(), 'shots')
    os.makedirs(d, exist_ok=True)
    MODE = 0x20018c18 + 0x24ec
    def st(tag):
        print('%-30s mode %#x groupe %d bloc %s' % (tag, r32(MODE), vp.mu.mem_read(0x20018c18 + 0xe8, 1)[0],
              [led(vp, r * 20 + 19) for r in range(8)]), flush=True)
    st('grille')
    vp.inputs.button(10, 0); s.run_ms(100)
    s.tap(2, hold_ms=60, after_ms=100)
    s.shot(os.path.join(d, 'audio_shift.png'))
    st('Shift + Patterns (tenu)')
    vp.inputs.button(10, 1); s.run_ms(400)
    s.shot(os.path.join(d, 'audio.png'))
    st('Shift lâché')
    s.tap(11, hold_ms=40, after_ms=400)
    s.shot(os.path.join(d, 'audio_view.png'))
    st('View')
    s.tap(11, hold_ms=40, after_ms=400)
    st('View encore')
    check('investigation faite', True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
