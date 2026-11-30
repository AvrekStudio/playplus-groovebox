#!/usr/bin/env python3
"""Cible playplus-1.3.0-own : la banque de samples de LOOM-8 (guest/loom/plat_playplus.c, bank_boot / plat_data).

  * sans /Guests/LOOM-8/samples.bin : la banque d'usine intégrée (12 entrées : les samples des kits et instruments,
    aucune place utilisateur) ;
  * avec un samples.bin (tools/loom_samples.py build, ou la page de câblage) : ses entrées, ici les 4 breaks en
    places utilisateur 1 à 4 plus la banque d'usine (16) ;
  (le son de LOOM est vérifié par vdev_own_loom.)

usage: TARGET=playplus-1.3.0-own scripts/test.sh vdev_own_loom_bank   ($LOOM_PGI : un loom.pgi déjà construit)"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vdev'))
from device import CFW_RAM, ROOT, Checks, clean_card, open_device, snapshot_for, work_dir  # noqa: E402
from vdev_guest_sd import sd_put  # noqa: E402
from vdev_own_loom import O  # noqa: E402
import hle  # noqa: E402


def syms():
    out = {}
    elf = os.path.join(ROOT, 'guest', 'loom', 'build', 'loom.elf')
    for line in subprocess.run(['llvm-nm', elf], capture_output=True, text=True).stdout.splitlines():
        p = line.split()
        if len(p) == 3:
            out.setdefault(p[2], int(p[0], 16))
    return out


def main():
    check = Checks()
    clean_card(sys.argv[1])
    wd = work_dir()
    pgi = os.environ.get('LOOM_PGI')
    if not pgi:
        pgi = os.path.join(wd, 'loom.pgi')
        sys.path.insert(0, os.path.join(ROOT, 'guest', 'loom'))
        import build_loom
        build_loom.build(pgi)
    S = syms()
    bank = os.environ.get('LOOM_BANK')
    if not bank:
        bank = os.path.join(wd, 'loom_breaks.bin')
        subprocess.run([sys.executable, 'tools/loom_samples.py', 'build', bank, 'breaks'],
                       cwd=os.path.expanduser('~/src/fm1-loom'), check=True, capture_output=True)
    snapshot_for(sys.argv[1])
    img = os.path.join(wd, 'sd.img')
    env = dict(os.environ, MTOOLS_SKIP_CHECK='1')
    subprocess.run(['mmd', '-i', img, '::/Guests'], env=env, capture_output=True)
    try:
        for case, data, n_ent, n_user in (('usine', None, 12, 0), ('samples.bin', open(bank, 'rb').read(), 16, 4)):
            subprocess.run(['mdeltree', '-i', img, '::/Guests/LOOM-8'], env=env, capture_output=True)
            sd_put(img, '/Guests/LOOM-8.pgi', open(pgi, 'rb').read())
            if data:
                subprocess.run(['mmd', '-i', img, '::/Guests/LOOM-8'], env=env, capture_output=True)
                sd_put(img, '/Guests/LOOM-8/samples.bin', data)
            s = open_device(sys.argv[1])
            vp = s.vp
            hle.enable_audio(vp)
            st, m = 0, 0
            for _ in range(60):
                st = vp.r32(CFW_RAM)
                m = st and vp.r32(st + 4) == 1 and vp.r32(st + O['menu'])
                if m and vp.r32(m) == 1:
                    break
                s.run_ms(200)
            s.tap(6, after_ms=100)
            for _ in range(100):
                if vp.r32(st + O['pgi']) and vp.r32(st + O['ready']):
                    break
                s.run_ms(200)
            s.run_ms(1500)
            src = vp.r32(S['pp_bank_src'])
            un = vp.mu.mem_read(S['user_n'], 1)[0]
            vn = vp.mu.mem_read(S['vis_n'], 1)[0]
            check('%s : banque lue (source %d), %d entrées, %d places utilisateur' % (case, 1 if data else 2, n_ent, n_user),
                  src == (1 if data else 2) and un == n_ent and vn == n_user, 'source %d, %d entrées, %d places' % (src, un, vn))
            del s, vp
    finally:
        subprocess.run(['mdel', '-i', img, '::/Guests/LOOM-8.pgi'], env=env, capture_output=True)
        subprocess.run(['mdel', '-i', img, '::/Guests/boot.txt'], env=env, capture_output=True)
        subprocess.run(['mdeltree', '-i', img, '::/Guests/LOOM-8'], env=env, capture_output=True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
