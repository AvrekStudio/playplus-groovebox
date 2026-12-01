#!/usr/bin/env python3
"""Cible playplus-1.3.0-own : CHIP (moteur .psyn de Polyend, MIT) à la place du modèle DIRT (chip.c, 0.10.0).

Carte : /Synths/CHIP.psyn (construit depuis le SDK de Polyend :
variable CHIP_PSYN, sinon ~/src/engines/tracker-ce/synth-plugin-sdk/build/CHIP.psyn ; absent : test sauté).
Au menu d'allumage, la dernière entrée dit « DIRT : d'origine » ; un clic la passe à « DIRT : CHIP » et écrit « 010 »
dans /avrek.txt. Main rendue au Play+ d'origine : CHIP.psyn est chargé
en OCRAM (état chip.c à 0x2027F000 : signature, table des fonctions du moteur, plages des réglages). Synth 2 passe
au modèle DIRT (Synths > Synth 2 > Model, 6e). Une note envoyée à une voix DIRT par sa vtable (case 2) crée une
voix CHIP ; le rendu (case 4) sort alors du son de CHIP ; un réglage DIRT (case 3, id 13 = Cutoff) change le
réglage Cutoff de CHIP (id 17) ; la fin de note (5) éteint la voix.

usage: TARGET=playplus-1.3.0-own scripts/test.sh vdev_own_chip"""
import os
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vdev'))
from device import CFW_RAM, Checks, clean_card, open_device, snapshot_for, work_dir  # noqa: E402
from vdev_guest_sd import out_peak, sd_put  # noqa: E402
import flows  # noqa: E402
import hle  # noqa: E402

CHIP_ST = 0x2027F000
DIRT_VT = 0x6008c830
O_MAGIC, O_API, O_VAL, O_MIN, O_MAX, O_NVOI = 0, 20, 24, 24 + 128, 24 + 256, 12
SCR = 0x2027E000                                      # bloc de travail du test (OCRAM, sous l'état de chip.c)


def texts(vp):
    return [a[2] for n, a in vp.eve.cmd_log if n == 'TEXT' and len(a) > 2]


def f32(vp, a):
    return struct.unpack('<f', bytes(vp.mu.mem_read(a, 4)))[0]


def main():
    check = Checks()
    psyn = os.environ.get('CHIP_PSYN') or os.path.expanduser('~/src/engines/tracker-ce/synth-plugin-sdk/build/CHIP.psyn')
    if not os.path.exists(psyn):
        print('CHIP.psyn absent (%s) : test sauté' % psyn)
        return 0
    clean_card(sys.argv[1])
    snapshot_for(sys.argv[1])
    img = os.path.join(work_dir(), 'sd.img')
    env = dict(os.environ, MTOOLS_SKIP_CHECK='1')
    subprocess.run(['mmd', '-i', img, '::/Synths'], env=env, capture_output=True)
    sd_put(img, '/Synths/CHIP.psyn', open(psyn, 'rb').read())
    subprocess.run(['mdel', '-i', img, '::/avrek.txt'], env=env, capture_output=True)
    s = open_device(sys.argv[1])
    vp = s.vp
    hle.enable_audio(vp)
    vp.eve.max_log = 200000
    for _ in range(50):
        if vp.r32(CFW_RAM) and vp.r32(vp.r32(CFW_RAM) + 4) == 1:
            break
        s.run_ms(200)
    s.run_ms(1500)
    vp.eve.cmd_log.clear()
    s.turn(6, after_ms=400)                               # tout en bas (« Debug », 0.10.1), puis « DIRT »
    s.turn(-2, after_ms=400)                              # (0.10.4 : « DMA » en dernier)
    check("avant-dernière entrée : « DIRT : d'origine »", "DIRT : d'origine" in texts(vp), str(sorted(set(texts(vp)))[:14]))
    vp.eve.cmd_log.clear()
    s.tap(6, after_ms=600)
    s.run_ms(300)
    check('un clic : « DIRT : CHIP »', any('DIRT : CHIP' in t for t in texts(vp)), str(sorted(set(texts(vp)))[:14]))
    r = subprocess.run(['mtype', '-i', img, '::/avrek.txt'], capture_output=True, env=env)
    check('/avrek.txt = « 0100 »', r.returncode == 0 and r.stdout == b'0100', repr(r.stdout))
    s.turn(-3, after_ms=300)                              # « Play+ d'origine »
    s.tap(6, after_ms=1500)
    s.run_ms(2500)
    api = vp.r32(CHIP_ST + O_API)
    check('CHIP.psyn chargé en OCRAM (signature, table du moteur)', vp.r32(CHIP_ST + O_MAGIC) == 0x50494843 and
          0x20200000 <= api < CHIP_ST, '%#x %#x' % (vp.r32(CHIP_ST), api))
    cmin, cmax = f32(vp, CHIP_ST + O_MIN + 4 * 17), f32(vp, CHIP_ST + O_MAX + 4 * 17)
    check('plages des réglages lues dans les métadonnées de CHIP (Cutoff)', cmax > cmin, '%r %r' % (cmin, cmax))

    flows.open_menu(s)                                    # Synths > Synth 2 > Model : DIRT (6e)
    flows.enter_item(s, 2, after_ms=500)
    flows.enter_item(s, 1, after_ms=500)
    flows.enter_item(s, 0, after_ms=400)
    s.turn(5, after_ms=400)
    s.tap(flows.BTN_ENTER, after_ms=800)
    s.run_ms(500)
    check('Synth 2 = DIRT', any(t.startswith('Synths > Synth 2') and 'DIRT' in t for t in texts(vp)) or
          any('DIRT' == t for t in texts(vp)), str([t for t in texts(vp) if 'Synth 2' in t][-3:]))
    flows.close_menu(s)
    s.run_ms(500)
    objs = []
    for lo, hi in ((0x20000000, 0x20080000), (0x20200000, CHIP_ST)):
        data = bytes(vp.mu.mem_read(lo, hi - lo))
        for o in range(0, len(data), 4):
            if struct.unpack_from('<I', data, o)[0] == DIRT_VT:
                objs.append(lo + o)
    check('voix DIRT présentes', len(objs) > 0, str([hex(o) for o in objs]))
    if not objs:
        return check.done()
    ev_fn, par_fn = vp.r32(DIRT_VT + 8), vp.r32(DIRT_VT + 12)
    o = objs[0]
    vp.mu.mem_write(SCR + 16, struct.pack('<ff', 120.0, 2.0))
    vp.mu.mem_write(SCR, bytes([4, 0, 60, 100, 0, 0, 0, 0]))
    vp.call_fn(ev_fn, o, SCR + 16, SCR)                   # note 60 par la case 2 (notre crochet)
    check('une note crée une voix CHIP', vp.r32(CHIP_ST + O_NVOI) >= 1, str(vp.r32(CHIP_ST + O_NVOI)))
    pk = 0.0
    for _ in range(20):
        s.run_ms(10)
        pk = max(pk, out_peak(vp))
    check('le Play+ sort le son de CHIP', pk > 0.01, '%.4f' % pk)
    vp.mu.mem_write(SCR + 32, struct.pack('<f', 0.25))
    vp.call_fn(par_fn, o, 13, SCR + 32)                   # Cutoff de DIRT à 0.25
    want = cmin + 0.25 * (cmax - cmin)
    got = f32(vp, CHIP_ST + O_VAL + 4 * 17)
    check('Cutoff de DIRT -> Cutoff de CHIP (plage de CHIP)', abs(got - want) < 1e-3 * max(1.0, abs(want)),
          '%r attendu %r' % (got, want))
    vp.mu.mem_write(SCR, bytes([5, 0, 60, 0, 0, 0, 0, 0]))
    vp.call_fn(ev_fn, o, SCR + 16, SCR)                   # fin de note
    s.run_ms(3000)
    pk = 0.0
    for _ in range(10):
        s.run_ms(10)
        pk = max(pk, out_peak(vp))
    check('fin de note : silence', pk < 0.01, '%.4f' % pk)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
