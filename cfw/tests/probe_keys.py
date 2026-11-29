#!/usr/bin/env python3
"""Investigation (pas un test) : comment le clavier de View d'origine joue une note sur une piste sample.

View de Polyend (les colonnes du bloc deviennent un clavier) ; un appui sur une touche : les blocs de code exécutés
pendant l'appui et pas au repos (crochet de blocs Unicorn sur la flash), et l'état de la voix de la piste 1.

usage: TARGET=playplus-1.3.0-base NOBUILD=1 scripts/test.sh probe_keys"""
import os
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from device import Checks, open_device  # noqa: E402
import flows  # noqa: E402
import hle  # noqa: E402
from unicorn import UC_HOOK_BLOCK, UC_HOOK_CODE  # noqa: E402
from unicorn.arm_const import UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3  # noqa: E402

APP = 0x20018c18
AUDIO_OUT = None


def main():
    check = Checks()
    import math
    import struct as st_
    from device import work_dir
    snap = os.path.join(work_dir(), 'wav.boot.snap')
    if not os.path.exists(snap):                          # (une fois) une carte avec un WAV : un la de 1 s
        import stage
        n = 44100
        pcm = b''.join(st_.pack('<h', int(12000 * math.sin(2 * math.pi * 440 * i / 44100))) for i in range(n))
        wav = b'RIFF' + st_.pack('<I', 36 + len(pcm)) + b'WAVEfmt ' + st_.pack('<IHHIIHH', 16, 1, 1, 44100, 88200, 2, 16) + \
            b'data' + st_.pack('<I', len(pcm)) + pcm
        print('démarrage avec un WAV sur la carte (une fois) ...', flush=True)
        stage.stage(sys.argv[1], None, snap, insns=12000 * 100_000, seconds=3600, quiet=True, sd_files={'/Samples/tone.wav': wav})
    from session import Session
    s = Session(snap, ppf=sys.argv[1])
    vp = s.vp
    r32 = vp.r32
    s.run_ms(300)
    flows.load_samples(s, [0])
    hle.enable_audio(vp)
    s.run_ms(500)

    def vt(o, k):
        return r32(r32(o) + k)

    seq = r32(APP + 0x10)

    def voice():
        buf = vp.call_fn(vt(seq, 8), seq)
        inst = r32(buf + 0x98)
        return vp.mu.mem_read(inst + 0xd8 + 0x18, 1)[0], r32(inst + 0xd8 + 0x68) >> 8

    rec = Counter()
    on = [False]

    def blk(mu, addr, size, _):
        if on[0]:
            rec[addr] += 1
    vp.mu.hook_add(UC_HOOK_BLOCK, blk, begin=0x60000000, end=0x601fffff)

    def window(fn, ms):
        rec.clear()
        on[0] = True
        fn()
        s.run_ms(ms)
        on[0] = False
        return Counter(rec)

    import struct
    import vdev_guest

    def peak(ms):
        p = 0
        for _ in range(ms // 10):
            s.run_ms(10)
            v = struct.unpack('<512h', bytes(vp.mu.mem_read(vdev_guest.AUDIO_OUT, 1024)))
            p = max(p, max(abs(x) for x in v))
        return p

    def press(r, c, tag):
        s.run_ms(1500)                                    # (le la dure 1 s : silence d'abord)
        base = peak(30)
        b = window(lambda: vp.inputs.pad(r, c, 0), 60)
        pk = peak(200)
        vp.inputs.pad(r, c, 1)
        s.run_ms(200)
        print('%s pad (%d,%d) : crête avant %d, après %d' % (tag, r, c, base, pk))
        return b
    idle = window(lambda: None, 60)
    a = press(1, 3, 'grille normale, pas vide')
    b = press(1, 16, 'grille normale, Mute')
    new = sorted(x for x in a if x not in b and x not in idle)
    print('pose d\'un pas (son) moins Mute : %d blocs : %s' % (len(new), ' '.join('%x' % x for x in new)))
    s.tap(11, hold_ms=40, after_ms=400)                   # View de Polyend

    def calls(r, c):
        """les appels (cible, appelant, r0..r3) pendant l'appui"""
        out = []
        st = {'p': 0, 'n': 0}

        def code(mu, addr, size, _):
            p, n = st['p'], st['n']
            if p and addr != p + n:
                hw = mu.mem_read(p, n)
                h1 = hw[0] | hw[1] << 8
                isbl = (n == 4 and (h1 & 0xF800) == 0xF000) or (n == 2 and (h1 & 0xFF87) == 0x4780)
                if isbl:
                    out.append((addr, p, mu.reg_read(UC_ARM_REG_R0), mu.reg_read(UC_ARM_REG_R1),
                                mu.reg_read(UC_ARM_REG_R2), mu.reg_read(UC_ARM_REG_R3)))
            st['p'], st['n'] = addr, size
        s.run_ms(1500)
        h = vp.mu.hook_add(UC_HOOK_CODE, code, begin=0x60000000, end=0x601fffff)
        vp.inputs.pad(r, c, 0)
        s.run_ms(40)
        vp.mu.hook_del(h)
        pk = peak(100)
        vp.inputs.pad(r, c, 1)
        s.run_ms(200)
        return out, pk
    vp.inputs.pad(7, 17, 0)                               # une touche, pour que l'objet existe
    s.run_ms(100)
    vp.inputs.pad(7, 17, 1)
    s.run_ms(300)
    span = bytes(vp.mu.mem_read(APP, 0x4700))
    for o in range(0, 0x4700, 4):
        v = struct.unpack_from('<I', span, o)[0]
        if v in (0x2003b4e0, 0x2003b4f4):
            print('app + %#x -> %#x' % (o, v))
    s.tap(11, hold_ms=40, after_ms=400)                   # grille normale
    buf = vp.call_fn(vt(seq, 8), seq)

    def pos():
        return [r32(r32(buf + 0x98 + t * 0xbb4) + 0xd8 + 0x48) for t in range(8)]
    for trk_pad in (None, 2):
        if trk_pad is not None:
            s.pad(trk_pad, 5, hold_ms=40, after_ms=200)    # dernière piste touchée : 3 (un pas posé puis effacé)
            s.pad(trk_pad, 5, hold_ms=40, after_ms=200)
        s.run_ms(1500)
        p0 = pos()
        vp.call_fn(0x600d2395, 0x2003b4f4, 50, 100, 1)    # « note 50, vélocité 100, appuyée »
        pk = peak(150)
        p1 = pos()
        vp.call_fn(0x600d2395, 0x2003b4f4, 50, 0, 0)
        s.run_ms(300)
        print('appel direct (dernière piste touchée %s) : crête %d ; pistes qui bougent %s' %
              (trk_pad, pk, [t for t in range(8) if p0[t] != p1[t]]))
    check('investigation faite', True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
