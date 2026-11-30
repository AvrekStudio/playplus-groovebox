#!/usr/bin/env python3
"""Investigation (pas un test) : la pré-écoute du navigateur (volume). Cible playplus-1.3.0-own : la pool de samples (pool.c, 0.7.8).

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
    def peak(ms):
        p = 0
        for _ in range(ms // 10):
            s.run_ms(10)
            v = struct.unpack('<512h', bytes(vp.mu.mem_read(vdev_guest.AUDIO_OUT, 1024)))
            p = max(p, max(abs(x) for x in v))
        return p
    hle.enable_audio(vp)
    fl.open_menu(s)
    fl.enter_item(s, fl.MENU_SAMPLES)
    fl.enter_item(s, fl.SAMPLES_LOAD_FILES, after_ms=800)
    print('repos', peak(300), flush=True)
    s.turn(1, after_ms=0)
    print('tour sur le fichier', peak(600), flush=True)
    s.shot(os.path.join(work_dir(), 'shots', 'prev_browser.png'))
    from unicorn import UC_HOOK_CODE
    from unicorn.arm_const import UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3

    def traced(fn, ms):
        out = []
        st = {'p': 0, 'n': 0}

        def code(mu, addr, size, _):
            p, n = st['p'], st['n']
            if p and addr != p + n:
                hw = mu.mem_read(p, n)
                h1 = hw[0] | hw[1] << 8
                if (n == 4 and (h1 & 0xF800) == 0xF000) or (n == 2 and (h1 & 0xFF87) == 0x4780):
                    out.append((addr, p) + tuple(mu.reg_read(r) for r in (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)))
            st['p'], st['n'] = addr, size
        h = vp.mu.hook_add(UC_HOOK_CODE, code, begin=0x60000000, end=0x601fffff)
        fn()
        s.run_ms(ms)
        vp.mu.hook_del(h)
        return out

    def show(tag, out, n=160):
        print('==', tag, len(out), 'appels', flush=True)
        seen = set()
        k = 0
        for a, p, r0, r1, r2, r3 in out:
            if (a, p) in seen or 0x6018c000 <= a < 0x601a0000 or 0x6018c000 <= p < 0x601a0000:
                continue
            seen.add((a, p))
            print('  %08x <- %08x r0=%08x r1=%08x r2=%08x r3=%08x' % (a, p, r0, r1, r2, r3), flush=True)
            k += 1
            if k >= n:
                break
    out = traced(lambda: vp.inputs.button(8, 0), 40)
    show('Play (navigateur)', out, 150)
    print('Play tenu', peak(1500), flush=True)
    vp.inputs.button(8, 1)
    print('Play lâché', peak(1500), flush=True)
    s.shot(os.path.join(work_dir(), 'shots', 'prev_browser2.png'))
    check('investigation faite', True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
