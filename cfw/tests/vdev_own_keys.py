#!/usr/bin/env python3
"""Cible playplus-1.3.0-own : le clavier du mode « une piste » fait sonner la piste choisie (piste.c, 0.7.2), et la
sortie du mode redessine le bloc de Polyend tout de suite, la piste choisie gardée.

Carte avec un WAV (un la de 1 s, chargé en sample 1), main rendue au Play+ d'origine (Shift + B6 tenus 2 s), puis :
  * View (mode « une piste ») : une touche du clavier (rangée 8) fait du son ; au repos, silence ;
  * trig preview (0.7.5) : un pas tenu + Play : du son, et le séquenceur ne démarre pas ;
  * la piste 3 choisie, View : retour à la grille de Polyend ; le bloc est redessiné sans appui sur Shift et la piste 3
    y est la seule choisie (colonne Select, octet app + 0x70). (Un appui sur Shift, ensuite, efface la sélection :
    c'est Polyend.)

usage: vdev_own_keys.py <image.ppf>"""
import math
import os
import shutil
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from device import CFW_RAM, Checks, work_dir  # noqa: E402
import flows  # noqa: E402
import hle  # noqa: E402
import vdev_guest  # noqa: E402


def led(vp, i):
    fr = bytes(vp.mu.mem_read(vp.r32(0x20004d84 + 4) + 48 * i, 48))

    def comp(o):
        return sum(1 << (7 - k) for k in range(8) if fr[o + 1 + k] == 0x07)
    return comp(16), comp(0), comp(32)


def main():
    check = Checks()
    snap = os.path.join(work_dir(), 'wav.boot.snap')
    card, keep = os.path.join(work_dir(), 'sd.img'), os.path.join(work_dir(), 'wav.sd.img')
    if not os.path.exists(snap) or not os.path.exists(keep):                          # (une fois) une carte avec un WAV : un la de 1 s
        import stage
        pcm = b''.join(struct.pack('<h', int(12000 * math.sin(2 * math.pi * 440 * i / 44100))) for i in range(44100))
        wav = b'RIFF' + struct.pack('<I', 36 + len(pcm)) + b'WAVEfmt ' + \
            struct.pack('<IHHIIHH', 16, 1, 1, 44100, 88200, 2, 16) + b'data' + struct.pack('<I', len(pcm)) + pcm
        print('démarrage avec un WAV sur la carte (une fois) ...', flush=True)
        stage.stage(sys.argv[1], None, snap, insns=12000 * 100_000, seconds=3600, quiet=True,
                    sd_files={'/Samples/tone.wav': wav})
        shutil.copyfile(card, keep)                       # (la carte de cet instantané : les autres tests la refont)
    shutil.copyfile(keep, card)
    from session import Session
    s = Session(snap, ppf=sys.argv[1])
    vp = s.vp
    r32 = vp.r32
    for _ in range(50):
        if r32(CFW_RAM) and r32(r32(CFW_RAM) + 4) == 1:
            break
        s.run_ms(200)
    s.run_ms(1500)
    vp.inputs.button(10, 0)                               # Shift + B6 tenus 2 s : main rendue au Play+ d'origine
    vp.inputs.button(6, 0)
    s.run_ms(2300)
    vp.inputs.button(6, 1)
    vp.inputs.button(10, 1)
    s.run_ms(1500)
    flows.load_samples(s, [0])
    hle.enable_audio(vp)
    s.run_ms(500)

    def peak(ms):
        p = 0
        for _ in range(ms // 10):
            s.run_ms(10)
            v = struct.unpack('<512h', bytes(vp.mu.mem_read(vdev_guest.AUDIO_OUT, 1024)))
            p = max(p, max(abs(x) for x in v))
        return p

    s.tap(11, hold_ms=40, after_ms=300)                   # View : le mode « une piste »
    check('View : le mode « une piste » (colonne 20 : piste 1 en vert vif)', led(vp, 19) == (0, 0xd0, 0x40), str(led(vp, 19)))
    s.run_ms(1500)
    calm = peak(150)
    vp.inputs.pad(7, 4, 0)                                # rangée 8, colonne 5 : G3
    pk = peak(200)
    vp.inputs.pad(7, 4, 1)
    s.run_ms(300)
    check('une touche du clavier fait sonner la piste (crête %d, repos %d)' % (pk, calm), pk > 1000 and calm < 200,
          '%d %d' % (pk, calm))
    s.pad(0, 2, hold_ms=40, after_ms=300)                 # (0.7.5) trig preview : un pas posé (piste 1, pas 3), tenu + Play
    seq = r32(0x20018c18 + 0x10)
    s.run_ms(1500)
    vp.inputs.pad(0, 2, 0)
    s.run_ms(150)
    vp.inputs.button(8, 0)
    pk = peak(200)
    vp.inputs.button(8, 1)
    s.run_ms(100)
    vp.inputs.pad(0, 2, 1)
    s.run_ms(300)
    playing = vp.call_fn(r32(r32(seq) + 0x28), seq) & 0xff
    check('trig preview : pas tenu + Play, le pas sonne (crête %d) et le séquenceur reste arrêté' % pk, pk > 1000 and not playing,
          '%d %d' % (pk, playing))
    s.pad(0, 2, hold_ms=40, after_ms=300)                 # (effacé)
    s.pad(2, 19, hold_ms=40, after_ms=300)                # la piste 3
    s.tap(11, hold_ms=40, after_ms=400)                   # View : la grille de Polyend
    bloc = [led(vp, r * 20 + c) for r in range(8) for c in range(16, 20)]
    dim, lit = (10, 25, 9), (106, 255, 93)                # (couleurs du bloc de Polyend, relevées au virtuel)
    check('sortie du mode : le bloc de Polyend est redessiné tout de suite, la piste 3 choisie (Select)',
          all(bloc[k] == (lit if k == 2 * 4 + 3 else dim) for k in range(32)), str(bloc))
    check('seule la piste 3 est choisie dans Polyend (app + 0x70 = 4)', vp.mu.mem_read(0x20018c18 + 0x70, 1)[0] == 4,
          str(vp.mu.mem_read(0x20018c18 + 0x70, 1)[0]))
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
