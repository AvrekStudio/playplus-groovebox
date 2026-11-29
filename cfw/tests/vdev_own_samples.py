#!/usr/bin/env python3
"""Cible playplus-1.3.0-own : le sample par défaut de chaque piste (piste.c, 0.7.9).

Carte avec un WAV, main rendue au Play+ d'origine, deux samples chargés dans la pool (dossier Kick), puis :
  * piste 1 : son pas modèle a le sample 1 de la pool (index 0), dossier « All » ;
  * chroma, piste 2 : son pas modèle a le sample 2 (index 1) ; un pas posé le reçoit ; une touche du clavier sonne ;
  * le potard 3 (Sample) sur la piste 2 : le choix tient (pas réécrit par le sample par défaut).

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
    hle.enable_audio(vp)
    s.run_ms(500)

    import flows as fl
    APP = 0x20018c18
    OUT = CFW_RAM + 0xF0
    SEL = APP + 0x64

    def vt(o, k):
        return r32(r32(o) + k)

    def getp(x, i):
        vp.mu.mem_write(OUT, b'\0\0')
        vp.call_fn(vt(x, 0x18), x, i, OUT)
        return struct.unpack('<h', bytes(vp.mu.mem_read(OUT, 2)))[0]

    def step(t, i):
        pv = r32(SEL + 0x5c)
        trk = vp.call_fn(vt(pv, 0), pv, t)
        return vp.call_fn(vt(trk, 0), trk, i)

    def peak(ms):
        p = 0
        for _ in range(ms // 10):
            s.run_ms(10)
            v = struct.unpack('<512h', bytes(vp.mu.mem_read(vdev_guest.AUDIO_OUT, 1024)))
            p = max(p, max(abs(x) for x in v))
        return p
    fl.open_menu(s)
    fl.enter_item(s, fl.MENU_SAMPLES)
    fl.enter_item(s, fl.SAMPLES_LOAD_FILES, after_ms=800)
    s.turn(1, after_ms=150)
    for _ in range(2):
        s.tap(fl.BTN_SOFT3, after_ms=800)
        s.tap(fl.BTN_ENTER, after_ms=3000)
    fl.close_menu(s)
    s.run_ms(800)
    ws = r32(APP + 0xe0)
    check('piste 1 : sample 1 de la pool (index 0), dossier All', getp(ws, 9) == 0 and getp(ws, 15) == -1,
          '%d %d' % (getp(ws, 9), getp(ws, 15)))
    s.tap(11, hold_ms=40, after_ms=300)                   # chroma
    s.pad(1, 19, hold_ms=40, after_ms=300)                # piste 2
    check('chroma, piste 2 : sample 2 (index 1), dossier All', getp(ws, 9) == 1 and getp(ws, 15) == -1,
          '%d %d' % (getp(ws, 9), getp(ws, 15)))
    s.pad(0, 0, hold_ms=40, after_ms=300)
    check('un pas posé sur la piste 2 reçoit le sample 2', getp(step(1, 0), 9) == 1, str(getp(step(1, 0), 9)))
    s.pad(0, 0, hold_ms=40, after_ms=300)
    s.run_ms(1500)
    vp.inputs.pad(7, 4, 0)
    pk = peak(200)
    vp.inputs.pad(7, 4, 1)
    s.run_ms(300)
    check('une touche du clavier sonne (crête %d)' % pk, pk > 1000, str(pk))
    s.knob(2, -1, after_ms=300)                           # potard 3 : le sample 1
    v = getp(ws, 9)
    s.run_ms(1500)
    check('le potard 3 change le sample de la piste 2 et le choix tient (%d)' % v, v != 1 and getp(ws, 9) == v,
          '%d %d' % (v, getp(ws, 9)))
    s.pad(0, 19, hold_ms=40, after_ms=300)                # piste 1 : la sienne
    check('retour piste 1 : sample 1 (index 0)', getp(ws, 9) == 0, str(getp(ws, 9)))
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
