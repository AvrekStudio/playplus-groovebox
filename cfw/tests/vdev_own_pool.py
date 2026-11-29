#!/usr/bin/env python3
"""Cible playplus-1.3.0-own : « Load Wav » du navigateur charge directement dans le dossier de pool « pool »
(pool.c, 0.7.7).

Carte avec un WAV, main rendue au Play+ d'origine, Menu > Samples > Load Files or Folders, le fichier, puis :
  * un seul appui sur « Load Wav » : pas d'écran de choix du dossier ni de clavier ; on reste dans le navigateur, le
    dossier « pool » existe (créé) et le sample 1 y est ;
  * un 2e « Load Wav » : le sample 2 va dans le même « pool », pas de 2e dossier.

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
    fl.open_menu(s)
    fl.enter_item(s, fl.MENU_SAMPLES)
    fl.enter_item(s, fl.SAMPLES_LOAD_FILES, after_ms=800)
    ui = r32(APP + 0x24)
    br = r32(ui + 8)
    s.turn(1, after_ms=150)

    def state():
        md = r32(r32(br + 0x2c) + 8)
        n = r32(md + 0x400)
        names = [bytes(vp.mu.mem_read(md + 0x404 + 17 * k, 17)).split(b'\0')[0].decode('latin1') for k in range(n)]
        return fl.current_screen(s), vp.mu.mem_read(br + 0x294, 1)[0], names, [r32(md + 4 * k) for k in range(3)]
    s.tap(fl.BTN_SOFT3, after_ms=3000)
    sc, sel, names, fold = state()
    print('après Load Wav :', sc, sel, names, fold)
    check('un appui sur Load Wav : chargé, on reste dans le navigateur (pas de choix de dossier ni de clavier)',
          sc == 'browser' and sel == 0, '%s %d' % (sc, sel))
    check('le dossier « pool » est créé et le sample 1 y est', names == ['pool'] and fold[0] == 0, '%s %s' % (names, fold))
    s.tap(fl.BTN_SOFT3, after_ms=3000)
    sc, sel, names, fold = state()
    print('après le 2e Load Wav :', sc, sel, names, fold)
    check('un 2e Load Wav : le sample 2 dans le même « pool », pas de 2e dossier',
          sc == 'browser' and names == ['pool'] and fold[1] == 0, '%s %s %s' % (sc, names, fold))
    fl.close_menu(s)
    s.run_ms(500)
    import subprocess
    ls = subprocess.run(['mdir', '-b', '-i', card, '::/workspace/samples'], capture_output=True, text=True).stdout
    meta = subprocess.run(['mtype', '-i', card, '::/workspace/samples/samplesMetadata'], capture_output=True).stdout
    wavs = sorted(x.rsplit('/', 1)[-1] for x in ls.split() if x.lower().endswith('.wav'))
    print('carte :', wavs, b'pool' in meta)
    check('sur la carte : 2 samples dans la pool et « pool » dans samplesMetadata', len(wavs) == 2 and b'pool' in meta,
          '%s %s' % (wavs, b'pool' in meta))
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
