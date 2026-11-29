#!/usr/bin/env python3
"""Investigation (pas un test) : le chargement de samples (pool, dossiers). Cible playplus-1.3.0-own : le clavier du mode « une piste » fait sonner la piste choisie (piste.c, 0.7.2), et la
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
    hle.enable_audio(vp)
    s.run_ms(500)

    from unicorn import UC_HOOK_CODE
    from unicorn.arm_const import UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3

    def txt(a):
        if not (0x20000000 <= a < 0x20080000 or 0x80000000 <= a < 0x82000000):
            return ''
        try:
            b = bytes(vp.mu.mem_read(a, 24))
        except Exception:
            return ''
        t = b.split(b'\0')[0]
        return repr(t.decode('latin1')) if len(t) >= 3 and all(32 <= c < 127 for c in t) else ''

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
            if (a, p) in seen:
                continue
            seen.add((a, p))
            print('  %08x <- %08x r0=%08x %s r1=%08x %s r2=%08x %s r3=%08x' % (a, p, r0, txt(r0), r1, txt(r1), r2, txt(r2), r3), flush=True)
            k += 1
            if k >= n:
                break

    APP = 0x20018c18
    ui = r32(APP + 0x1c + 8)
    br = r32(ui + 8)
    def dump(tag):
        md = r32(r32(br + 0x2c) + 8)
        names = [bytes(vp.mu.mem_read(md + 0x404 + 17 * k, 17)).split(b'\0')[0] for k in range(4)]
        print('%-28s cur=%s 0x50=%d 0x54=%d 0x58=%d 0x5c=%d 0x284=%d 0x288=%d 0x294=%d 0x278=%d | md %#x count %d %s | dossiers des 4 1ers samples %s' % (
            tag, flows.current_screen(s), vp.mu.mem_read(br + 0x50, 1)[0], r32(br + 0x54), r32(br + 0x58), r32(br + 0x5c),
            r32(br + 0x284), r32(br + 0x288), vp.mu.mem_read(br + 0x294, 1)[0], vp.mu.mem_read(br + 0x278, 1)[0],
            md, r32(md + 0x400), names, [r32(md + 4 * k) for k in range(4)]), flush=True)
    flows.open_menu(s)
    flows.enter_item(s, flows.MENU_SAMPLES)
    flows.enter_item(s, flows.SAMPLES_LOAD_FILES, after_ms=800)
    br = r32(ui + 8)
    print('ui %#x navigateur %#x écran courant %#x' % (ui, br, r32(ui + vp.profile['ui_cur'])))
    dump('navigateur')
    s.turn(1, after_ms=150)
    dump('fichier choisi')
    s.tap(flows.BTN_SOFT3, after_ms=800)
    dump('Load Wav (choix dossier)')
    s.tap(flows.BTN_ENTER, after_ms=800)
    dump('Add New Folder (clavier)')
    s.tap(flows.BTN_SOFT3, after_ms=500)
    s.tap(flows.BTN_ENTER, after_ms=3000)
    dump('chargé dans le nouveau')
    s.tap(flows.BTN_SOFT3, after_ms=800)
    dump('2e Load Wav (choix dossier)')
    # essai : écrire un 2e dossier « pool » à la main, le choisir, Enter
    md = r32(r32(br + 0x2c) + 8)
    n = r32(md + 0x400)
    vp.mu.mem_write(md + 0x404 + 17 * n, b'pool' + bytes(13))
    vp.mu.mem_write(md + 0x400, (n + 1).to_bytes(4, 'little'))
    vp.mu.mem_write(br + 0x288, n.to_bytes(4, 'little'))
    vp.mu.mem_write(br + 0x5c, n.to_bytes(4, 'little'))
    dump('pool écrit, choisi')
    s.tap(flows.BTN_ENTER, after_ms=3000)
    dump('Enter')
    s.shot(os.path.join(work_dir(), 'shots', 'pool_essai.png'))
    s.tap(flows.BTN_SOFT3, after_ms=800)
    dump('3e Load Wav')
    s.shot(os.path.join(work_dir(), 'shots', 'pool_essai2.png'))
    flows.close_menu(s)
    s.run_ms(1500)
    shutil.copyfile(card, '/tmp/pool_sd.img')
    check('investigation faite', True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
