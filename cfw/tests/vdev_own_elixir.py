#!/usr/bin/env python3
"""Cible playplus-1.3.0-own : l'invité Elixir (dmajka/elixir, la LXR-02 portée au FM-1 et étendue), construit par
guest/felucca_build.py elixir, avec sa matrice par défaut (docs/correspondance/elixir.json).

  * chargé, image envoyée ;
  * SHIFT (OCT−, B3) + blanche 1 : écoute de la voix D1 (du son) ;
  * blanche 1 (pas 1 de D1) puis PLAY (B8) : la séquence fait du son ;
  * bibliothèque ($ELIXIR_SYX : un import.ktlb, $ELIXIR_SYX_N kits ; défaut : les 32 kits Hrtl) : passé à Elixir au démarrage, comme par l'USB ;
    import.log dit combien sont entrés, le fichier devient « DONE », la flash est réécrite sur la carte.

usage: TARGET=playplus-1.3.0-own scripts/test.sh vdev_own_elixir   ($ELIXIR_PGI : un .pgi déjà construit)"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vdev'))
from device import CFW_RAM, ROOT, Checks, clean_card, cstr, open_device, snapshot_for, work_dir  # noqa: E402
from vdev_guest_sd import out_peak, sd_put  # noqa: E402
from vdev_own_loom import O  # noqa: E402
import hle  # noqa: E402

NAME = 'ELIXIR'


def main():
    check = Checks()
    clean_card(sys.argv[1])
    wd = work_dir()
    pgi = os.environ.get('ELIXIR_PGI')
    if not pgi:
        pgi = os.path.join(wd, 'elixir.pgi')
        sys.path.insert(0, os.path.join(ROOT, 'guest'))
        import felucca_build
        felucca_build.build('elixir', pgi)
    snapshot_for(sys.argv[1])
    img = os.path.join(wd, 'sd.img')
    d = os.path.join(wd, 'shots')
    os.makedirs(d, exist_ok=True)
    env = dict(os.environ, MTOOLS_SKIP_CHECK='1')
    subprocess.run(['mmd', '-i', img, '::/Guests'], env=env, capture_output=True)
    subprocess.run(['mdeltree', '-i', img, '::/Guests/' + NAME], env=env, capture_output=True)
    syx = os.environ.get('ELIXIR_SYX')                   # un import.ktlb (guest/elixir/make_import.py)
    if not syx:                                           # défaut : les 32 kits Hrtl (DLC, UNTZ) du dépôt d'Elixir
        sys.path.insert(0, os.path.join(ROOT, 'guest', 'elixir'))
        import make_import
        kits = make_import.snd_kits([os.path.expanduser('~/src/elixir/assets/kits/hrtl-dlc'),
                                     os.path.expanduser('~/src/elixir/assets/kits/hrtl-untz')])
        syx = os.path.join(wd, 'import.ktlb')
        open(syx, 'wb').write(make_import.pack(kits))
        os.environ.setdefault('ELIXIR_SYX_N', str(len(kits)))
    try:
        sd_put(img, '/Guests/%s.pgi' % NAME, open(pgi, 'rb').read())
        subprocess.run(['mmd', '-i', img, '::/Guests/' + NAME], env=env, capture_output=True)
        sd_put(img, '/Guests/%s/map.json' % NAME, open(os.path.join(ROOT, 'docs', 'correspondance', 'elixir.json'), 'rb').read())
        if syx:
            sd_put(img, '/Guests/%s/import.ktlb' % NAME, open(syx, 'rb').read())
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
        r = lambda k: vp.r32(st + O[k])                   # noqa: E731
        s.tap(6, after_ms=100)
        for _ in range(100):
            if r('pgi') and r('ready'):
                break
            s.run_ms(200)
        check('%s chargé, init finie' % NAME, r('pgi') == 0x81800000 and r('ready') == 1)
        s.run_ms(3000)
        s.vp.eve.screenshot(os.path.join(d, 'own_elixir_a_boot.png'), 2)

        def peak_for(ms):
            p = 0
            for _ in range(ms // 20):
                s.run_ms(20)
                p = max(p, out_peak(vp))
            return p
        vp.inputs.button(3, 0)                            # OCT− = SHIFT, tenu
        s.run_ms(100)
        vp.inputs.pad(7, 0, 0)                            # blanche 1 : écoute de D1
        p1 = peak_for(400)
        vp.inputs.pad(7, 0, 1)
        s.run_ms(100)
        vp.inputs.button(3, 1)
        s.run_ms(300)
        check('SHIFT + blanche 1 : écoute de la voix D1', p1 > 300, str(p1))
        s.pad(7, 0, hold_ms=80, after_ms=200)             # pas 1 de D1
        s.pad(7, 4, hold_ms=80, after_ms=200)             # pas 5
        s.tap(8, after_ms=100)                            # PLAY
        p2 = peak_for(2000)
        s.vp.eve.screenshot(os.path.join(d, 'own_elixir_b_play.png'), 2)
        check('pas 1 et 5 + PLAY : la séquence fait du son', p2 > 300, str(p2))
        s.tap(8, after_ms=300)
        if syx:
            def rd(name):
                return subprocess.run(['mtype', '-i', img, '::/Guests/%s/%s' % (NAME, name)], env=env,
                                      capture_output=True).stdout
            log = rd('import.log').decode('latin-1')
            print('import.log :', log)
            nk = int(os.environ.get('ELIXIR_SYX_N', '0'))
            check('bibliothèque : import.ktlb passé à Elixir (%d kits ajoutés)' % nk, ('kits: %d ajoutes' % nk) in log, log)
            check('bibliothèque : import.ktlb marqué fait (DONE)', rd('import.ktlb')[:4] == b'DONE', rd('import.ktlb')[:8])
            for _ in range(40):                           # la flash changée réécrite sur la carte (morceaux)
                s.run_ms(250)
            segs = subprocess.run(['mdir', '-b', '-i', img, '::/Guests/' + NAME], env=env, capture_output=True,
                                  text=True).stdout
            check('bibliothèque : flash d’Elixir réécrite sur la carte (flashNN.bin)', 'FLASH' in segs.upper(), segs[-400:])
    finally:
        subprocess.run(['mdel', '-i', img, '::/Guests/%s.pgi' % NAME], env=env, capture_output=True)
        subprocess.run(['mdel', '-i', img, '::/Guests/boot.txt'], env=env, capture_output=True)
        subprocess.run(['mdeltree', '-i', img, '::/Guests/' + NAME], env=env, capture_output=True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
