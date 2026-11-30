#!/usr/bin/env python3
"""Cible playplus-1.3.0-own : l'invité LXR-02 (le firmware officiel d'Erica Synths, non modifié, sur notre carte
Play+, guest/lxr02), construit par guest/lxr02/build_lxr02.py, avec sa carte SD (card.img, 64 kits d'usine).

  * /Guests/LXR-02.pgi chargé depuis le menu d'allumage, init finie, carte SD lue ;
  * le firmware démarre : son écran LCD (lu dans la mémoire de l'invité) montre du texte, l'image est envoyée ;
  * le son est calculé (tours de DMA simulés) ;
  * PLAY (bouton B7 de la matrice) : la LED START_STOP s'allume et la séquence fait du son (le kit 1 a un motif ? sinon
    on pose des pas : pads de la rangée 1 = pas 1..16) ;
  * l'encodeur (DATA) et le potard 1 (POT1) changent le texte du LCD ;
  * SAVE + PROJECT (pas 11), clic, clic : les morceaux modifiés de la carte sont écrits (segNNN.bin, seg.id) sans son
    manqué ; relancée, la LXR relit card.img + les morceaux : sa carte en RAM est celle d'avant.

usage: TARGET=playplus-1.3.0-own scripts/test.sh vdev_own_lxr02   ($LXR_PGI : un .pgi déjà construit, avec card.img à côté)"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vdev'))
from device import CFW_RAM, ROOT, Checks, clean_card, cstr, open_device, snapshot_for, work_dir  # noqa: E402
from vdev_guest_sd import out_peak, sd_put  # noqa: E402
from vdev_own_loom import O  # noqa: E402
import hle  # noqa: E402

NAME = 'LXR-02'


def syms(elf):
    out = {}
    for line in subprocess.run(['arm-none-eabi-nm', elf], capture_output=True, text=True).stdout.splitlines():
        p = line.split()
        if len(p) == 3:
            out[p[2]] = int(p[0], 16)
    return out


def main():
    check = Checks()
    clean_card(sys.argv[1])
    wd = work_dir()
    pgi = os.environ.get('LXR_PGI')
    if not pgi:
        pgi = os.path.join(wd, 'lxr02.pgi')
        sys.path.insert(0, os.path.join(ROOT, 'guest', 'lxr02'))
        import build_lxr02
        build_lxr02.build(pgi)
    card = os.path.join(os.path.dirname(pgi), 'card.img')
    S = syms(os.path.join(ROOT, 'guest', 'lxr02', 'build', 'lxr02.elf'))
    snapshot_for(sys.argv[1])
    img = os.path.join(wd, 'sd.img')
    d = os.path.join(wd, 'shots')
    os.makedirs(d, exist_ok=True)
    env = dict(os.environ, MTOOLS_SKIP_CHECK='1')
    subprocess.run(['mmd', '-i', img, '::/Guests'], env=env, capture_output=True)
    subprocess.run(['mdeltree', '-i', img, '::/Guests/' + NAME], env=env, capture_output=True)
    try:
        sd_put(img, '/Guests/%s.pgi' % NAME, open(pgi, 'rb').read())
        subprocess.run(['mmd', '-i', img, '::/Guests/' + NAME], env=env, capture_output=True)
        sd_put(img, '/Guests/%s/card.img' % NAME, open(card, 'rb').read())
        import json
        mp = json.load(open(os.path.join(ROOT, 'docs', 'correspondance', 'lxr02.json')))
        mp['pad_colors'] = [{'pad': 0, 'on': '#00ff00', 'on_level': 100, 'off': '#0000ff', 'off_level': 50}]
        sd_put(img, '/Guests/%s/map.json' % NAME, json.dumps(mp).encode())
        s = open_device(sys.argv[1])
        vp = s.vp
        hle.enable_audio(vp)
        periph = {}
        if os.environ.get('LXR_PERIPH'):                 # diagnostic : accès du code de l'invité aux périphériques
            from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE

            def acc(mu, kind, addr, size, value, _):
                pc = mu.reg_read(__import__('unicorn').arm_const.UC_ARM_REG_PC)
                if 0x81800000 <= pc < 0x82000000:
                    k = (pc, addr & ~3, 'W' if kind == UC_MEM_WRITE else 'R')
                    periph[k] = periph.get(k, 0) + 1
            from unicorn import UC_MEM_WRITE
            if os.environ.get('LXR_PERIPH') == '2':       # qui d'autre que l'invité lit / écrit la zone de 8 Mo ?
                def acc2(mu, kind, addr, size, value, _):
                    pc = mu.reg_read(__import__('unicorn').arm_const.UC_ARM_REG_PC)
                    if not (0x81800000 <= pc < 0x82000000):
                        k = (pc, addr & ~0xFFF, 'W' if kind == UC_MEM_WRITE else 'R')
                        periph[k] = periph.get(k, 0) + 1
                vp.mu.hook_add(UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, acc2, begin=0x81800000, end=0x81FFFFFF)
            else:
                for lo, hi in ((0x40000000, 0x5FFFFFFF), (0xE0000000, 0xE00FFFFF)):
                    vp.mu.hook_add(UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, acc, begin=lo, end=hi)
        st, m = 0, 0
        for _ in range(60):
            st = vp.r32(CFW_RAM)
            m = st and vp.r32(st + 4) == 1 and vp.r32(st + O['menu'])
            if m and vp.r32(m) == 1:
                break
            s.run_ms(200)
        r = lambda k: vp.r32(st + O[k])                   # noqa: E731
        g = lambda k: vp.r32(S[k])                        # noqa: E731
        check('menu : %s listé' % NAME, m and cstr(vp, m + 8) == NAME + '.pgi', cstr(vp, m + 8) if m else '-')
        s.tap(6, after_ms=100)
        for _ in range(100):
            if r('pgi') and r('ready'):
                break
            s.run_ms(200)
        base = r('pgi')
        check('%s chargé (grande zone SDRAM), init finie' % NAME, base == 0x81800000 and r('ready') == 1,
              '%#x msg=%s' % (base, cstr(vp, r('msg')) if r('msg') else '-'))
        for _ in range(100):                              # (30/11) la carte se lit par bouts depuis tick
            if g('load_phase') == 3:
                break
            s.run_ms(200)
        check('carte SD de la LXR lue (card.img, 6 Mo)', g('card_blocks') == 12288, str(g('card_blocks')))

        def diag():
            print('DIAG', {k: g(k) for k in ('co_state', 'n_yield', 'y_slice', 'y_idle', 'n_audio', 'rounds', 'under', 'n_tim14',
                                             'card_saves', 'card_pending', 'seg_loaded', 'ring_target', 'under_w', 'w_ms_max', 'res_min', 'd_slice_all', 'd_slice_all_ms', 'd_tick_all') if k in S})

        def lcd():
            a = bytes(vp.mu.mem_read(S['lcd_ddram'], 128))
            f = lambda b: ''.join(chr(c) if 32 <= c < 127 else '#' for c in b)  # noqa: E731
            return f(a[0:16]) + '|' + f(a[0x40:0x50])
        seen = set()
        for _ in range(60):                               # démarrage : splash, kits lus sur la carte (virtuel lent)
            s.run_ms(500)
            seen.add(lcd())
            if g('co_state') != 1:
                break
            if len(seen) > 3 and vp.r32(S['rounds']) > 200:
                break
        print('LCD vus :', sorted(seen))
        if periph:
            import collections
            elf = os.path.join(ROOT, 'guest', 'lxr02', 'build', 'lxr02.elf')
            pcs = sorted({k[0] for k in periph})
            a2l = subprocess.run(['arm-none-eabi-addr2line', '-f', '-s', '-e', elf] + ['%x' % p for p in pcs], capture_output=True, text=True).stdout.split('\n')
            fn = {p: ('%08x ' % p) + a2l[2 * i] + ' ' + a2l[2 * i + 1] for i, p in enumerate(pcs)}
            by = collections.defaultdict(int)
            for (pc, a, k), n in periph.items():
                by[(fn[pc], a, k)] += n
            for (f, a, k), n in sorted(by.items(), key=lambda x: x[0][1]):
                print('PERIPH %s %08x %-40s x%d' % (k, a, f, n))
        diag()
        check('le firmware tourne (coroutine active, rend la main)', g('co_state') == 1 and g('n_yield') > 10,
              'état %d, %d rendues' % (g('co_state'), g('n_yield')))
        check('le LCD de la LXR affiche du texte', any(t.replace('|', '').strip() for t in seen), str(sorted(seen))[:300])
        check('le son est calculé (tours de DMA simulés)', g('rounds') > 100, str(g('rounds')))
        check('image de l’invité envoyée', r('bitmap') == 1)
        s.vp.eve.screenshot(os.path.join(d, 'own_lxr02_1_boot.png'), 2)
        check('map.json lu (bande MAP « SD »)', bytes(vp.mu.mem_read(S['map_state'], 3)) == b'SD\0',
              bytes(vp.mu.mem_read(S['map_state'], 3)))
        c0 = vp.r32(S['pad_last'])
        check('outil Peindre : pas 1 éteint = bleu à 50 % (0x00007F)', c0 == 0x00007F, '%06x' % c0)
        c5 = vp.r32(S['pad_last'] + 4 * 4)
        check('pad non peint (pas 5) : couleur par défaut, rouge-orangé faible', c5 == 0x140300, '%06x' % c5)
        t0 = lcd()
        s.turn(3, after_ms=800)
        t1 = lcd()
        check('encodeur (DATA) : le LCD change', t1 != t0, '%r -> %r' % (t0, t1))
        s.vp.eve.screenshot(os.path.join(d, 'own_lxr02_2_enc.png'), 2)
        for c in (0, 4, 8, 12):                           # pas 1, 5, 9, 13 (grille, rangée 1)
            s.pad(0, c, hold_ms=80, after_ms=150)
        s.tap(7, after_ms=200)                            # B7 = PLAY
        led33 = 0
        peak = 0
        for _ in range(40):
            s.run_ms(25)
            peak = max(peak, out_peak(vp))
            led33 |= (vp.mu.mem_read(S['leds'] + 4, 1)[0] >> 1) & 1
        check('PLAY (B7) : LED START_STOP allumée', led33 == 1, bytes(vp.mu.mem_read(S['leds'], 5)).hex())
        on0 = 0
        for _ in range(20):                               # pas 1 posé : allumé (vert), sauf quand la tête de lecture passe
            s.run_ms(20)
            on0 |= vp.r32(S['pad_last']) == 0x00FF00
        check('outil Peindre : pas 1 posé = vert à 100 %', on0, '%06x' % vp.r32(S['pad_last']))
        check('PLAY : la séquence fait du son', peak > 300, str(peak))
        s.vp.eve.screenshot(os.path.join(d, 'own_lxr02_3_play.png'), 2)
        t0 = lcd()
        s.knob(0, 6, after_ms=800)                        # potard 1 = POT1
        t1 = lcd()
        check('potard 1 (POT1) : le LCD change', t1 != t0, '%r -> %r' % (t0, t1))
        diag()
        s.tap(7, after_ms=300)                            # stop

        # ---- sauvegarde du projet (manuel : SAVE + PROJECT = pas 11, encodeur, encodeur) et écriture par morceaux
        u0, w0 = g('under'), g('card_saves')
        vp.inputs.button(3, 0)                            # B3 = SAVE, tenu
        s.run_ms(80)
        s.pad(0, 10, hold_ms=80, after_ms=200)            # pas 11 = PROJECT
        vp.inputs.button(3, 1)
        s.run_ms(500)
        l1 = lcd()
        s.tap(6, after_ms=600)                            # clic DATA : numéro choisi
        l2 = lcd()
        s.tap(6, after_ms=600)                            # clic DATA : nom gardé, sauvegarde
        l3 = lcd()
        print('SAUVEGARDE LCD :', l1, '/', l2, '/', l3)
        s.vp.eve.screenshot(os.path.join(d, 'own_lxr02_4_save.png'), 2)
        for _ in range(80):
            s.run_ms(250)
            if g('card_saves') > w0 and g('card_pending') == 0:
                break
        diag()
        segs = [x for x in subprocess.run(['mdir', '-b', '-i', img, '::/Guests/' + NAME], env=env, capture_output=True,
                                          text=True).stdout.split() if 'SEG' in x.upper()]
        check('sauvegarde : morceaux de la carte écrits (segNNN.bin + seg.id)', g('card_saves') > w0 and g('card_pending') == 0
              and any(x.upper().endswith('SEG.ID') for x in segs), '%d écrits, en attente %d, fichiers %s' % (
                  g('card_saves') - w0, g('card_pending'), segs[:12]))
        check('pas de son manqué pendant la sauvegarde', g('under') == u0, '%d trames' % (g('under') - u0))
        card_ram = bytes(vp.mu.mem_read(S['card'], 6 * 1024 * 1024))

        # ---- relance de la LXR : card.img + morceaux = la carte sauvegardée
        del s, vp
        s = open_device(sys.argv[1])
        vp = s.vp
        hle.enable_audio(vp)
        for _ in range(60):
            st = vp.r32(CFW_RAM)
            m = st and vp.r32(st + 4) == 1 and vp.r32(st + O['menu'])
            if m and vp.r32(m) == 1:
                break
            s.run_ms(200)
        s.tap(6, after_ms=100)
        for _ in range(100):
            if r('pgi') and r('ready'):
                break
            s.run_ms(200)
        for _ in range(150):                              # la carte et ses morceaux se lisent par bouts depuis tick
            if g('load_phase') == 3:
                break
            s.run_ms(200)
        n = g('seg_loaded')
        card2 = bytes(vp.mu.mem_read(S['card'], 6 * 1024 * 1024))
        diff = [i for i in range(192) if card2[i * 32768:(i + 1) * 32768] != card_ram[i * 32768:(i + 1) * 32768]]
        check('relance : morceaux relus par-dessus card.img, carte identique à la sauvegarde', n > 0 and not diff,
              '%d morceaux relus, morceaux différents %s' % (n, diff[:10]))
    finally:
        subprocess.run(['mdel', '-i', img, '::/Guests/%s.pgi' % NAME], env=env, capture_output=True)
        subprocess.run(['mdel', '-i', img, '::/Guests/boot.txt'], env=env, capture_output=True)
        subprocess.run(['mdeltree', '-i', img, '::/Guests/' + NAME], env=env, capture_output=True)
    return check.done()


if __name__ == '__main__':
    sys.exit(main())
