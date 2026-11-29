#!/usr/bin/env python3
"""Investigation (pas un test) : nombre de samples de la pool, champ Sample du pas. Cible playplus-1.3.0-own : la pool de samples (pool.c, 0.7.8).

Carte avec un WAV, main rendue au Play+ d'origine, puis :
  * le projet a les 19 dossiers par défaut (Kick ... Single Cycle, Divers) ;
  * Menu > Samples > Load Files or Folders, le fichier, Load Wav : le choix du dossier s'ouvre, curseur sur Kick (le
    1er) ; 3 crans (Closed Hat), Enter : le sample 1 est dans Closed Hat ;
  * un 2e Load Wav : le curseur est sur Closed Hat (le dernier utilisé) ; Enter : le sample 2 aussi ;
  * sur la carte : 2 samples, « Closed Hat » dans samplesMetadata.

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
    import struct as S
    APP = 0x20018c18
    ui = r32(APP + 0x24)
    br = r32(ui + 8)
    pool = r32(br + 0x2c)
    print('objet pool %#x' % pool)
    def snap():
        return bytes(vp.mu.mem_read(pool, 0x400))
    A = snap()
    fl.open_menu(s)
    fl.enter_item(s, fl.MENU_SAMPLES)
    fl.enter_item(s, fl.SAMPLES_LOAD_FILES, after_ms=800)
    s.turn(1, after_ms=150)
    s.tap(fl.BTN_SOFT3, after_ms=800)
    s.tap(fl.BTN_ENTER, after_ms=3000)
    B = snap()
    s.tap(fl.BTN_SOFT3, after_ms=800)
    s.tap(fl.BTN_ENTER, after_ms=3000)
    C = snap()
    fl.close_menu(s)
    s.run_ms(500)
    for o in range(0, 0x400, 4):
        a, b, c = (S.unpack_from('<I', x, o)[0] for x in (A, B, C))
        if a != b or b != c:
            print('pool + %#x : %#x %#x %#x' % (o, a, b, c))
    ws = r32(APP + 0xe0)
    OUT = CFW_RAM + 0xF0
    def getp(x, i):
        vp.mu.mem_write(OUT, b'\0\0')
        ok = vp.call_fn(r32(r32(x) + 0x18), x, i, OUT) & 0xff
        return ok, S.unpack('<h', bytes(vp.mu.mem_read(OUT, 2)))[0]
    print('pas modèle : sample', getp(ws, 9), 'dossier', getp(ws, 15))
    raw0 = bytes(vp.mu.mem_read(ws, 44))
    vp.call_fn(r32(r32(ws) + 0x10), ws, 9, 1)
    raw1 = bytes(vp.mu.mem_read(ws, 44))
    print('sample 1 : octets', [(k, raw0[k], raw1[k]) for k in range(44) if raw0[k] != raw1[k]], getp(ws, 9))
    vp.call_fn(r32(r32(ws) + 0x10), ws, 15, 0)
    raw2 = bytes(vp.mu.mem_read(ws, 44))
    print('dossier 0 : octets', [(k, raw1[k], raw2[k]) for k in range(44) if raw1[k] != raw2[k]], getp(ws, 15))
    vp.call_fn(r32(r32(ws) + 0x10), ws, 15, 0xffffffff)
    s.knob(2, 0, after_ms=200)
    d = os.path.join(work_dir(), 'shots')
    s.knob(2, 1, after_ms=300)
    s.knob(2, -1, after_ms=300)
    s.shot(os.path.join(d, 'sp_knob.png'))
    print('après potard : sample', getp(ws, 9))
    check('investigation faite', True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
