#!/usr/bin/env python3
"""Cible playplus-1.3.0-own : l'invité PO12 (guest/po12, d'après ulnd/po-12), câblé par docs/correspondance/po12.json.

  * PO12.pgi seul dans /Guests : chargé depuis le menu d'allumage ;
  * l'écran (le LCD) dessiné, les bandes : BPM 80 ;
  * pad r1 c0 (= 1) : le son 1 ;
  * B9 (= BPM) : 120 ;
  * B7 (= PLAY) : le pattern de démonstration du site joue (du son) ; capture ;
  * B8 (= WRITE), pad r1 c2 (= 3) : le son 1 posé au pas 3 (vide dans le pattern de démonstration) ; ✱ (B1) tenu +
    B5 (= PLAY) : sauvé sur la carte, /Guests/PO12/patterns.json au format du site (16 patterns de 16 pas), le pas 3
    du pattern 1 avec le son 1 (et le pas 8 de la démonstration toujours là) ;
    /Guests/PO12/po12.txt (réglages) écrit.
  * (01/12) les fonctions du guide teenage engineering, état lu dans la mémoire de l'invité (symboles de po12.elf) :
    numéro seul = joue ET choisit le son ; SOUND + numéro choisit ; WRITE pose / retire ; pas tenu + BPM = re-trig ;
    BPM + numéro = volume ; potard 1 = volume ; BPM + A swing, BPM + B tempo (sans changer de preset au relâché) ;
    WRITE + PATTERN + numéro = copie ; ✱ + PATTERN = efface ; FX + numéro = effet en direct (du son), enregistré en
    écriture, FX seul efface ; WRITE tenu en lecture + numéro = enregistrement en direct ; WRITE tenu + A = verrou ;
    PATTERN + 2 numéros = chaîne jouée en boucle ; ✱ + PLAY écrit po12x.bin (verrous, effets, re-trig, chaîne).

usage: TARGET=playplus-1.3.0-own scripts/test.sh vdev_own_po12   (guest/po12/build_po12.py d'abord)"""
import json
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vdev'))
from device import CFW_RAM, ROOT, Checks, clean_card, open_device, snapshot_for, work_dir  # noqa: E402
from vdev_guest_sd import out_peak, sd_put  # noqa: E402
from vdev_own_loom import O  # noqa: E402
import hle  # noqa: E402


def texts(vp):
    return [a[2] for n, a in vp.eve.cmd_log if n == 'TEXT' and len(a) > 2]


def guest_syms():
    elf = os.path.join(ROOT, 'guest', 'po12', 'build', 'po12.elf')
    out = subprocess.run(['llvm-nm', elf], capture_output=True, text=True).stdout
    return {ln.split()[2]: int(ln.split()[0], 16) for ln in out.splitlines() if len(ln.split()) == 3}


def main():
    check = Checks()
    pgi = os.path.join(ROOT, 'guest', 'po12', 'po12.pgi')
    if not os.path.exists(pgi):
        print('pas de po12.pgi : python3 guest/po12/build_po12.py')
        return 1
    clean_card(sys.argv[1])
    snapshot_for(sys.argv[1])
    img = os.path.join(work_dir(), 'sd.img')
    env = dict(os.environ, MTOOLS_SKIP_CHECK='1')
    subprocess.run(['mmd', '-i', img, '::/Guests'], env=env, capture_output=True)
    subprocess.run(['mdeltree', '-i', img, '::/Guests/PO12'], env=env, capture_output=True)
    sd_put(img, '/Guests/PO12.pgi', open(pgi, 'rb').read())
    sd_put(img, '/Guests/eve.on', b'')                    # (0.10.5) le diagnostic de l'écran
    subprocess.run(['mmd', '-i', img, '::/Guests/PO12'], env=env, capture_output=True)
    sd_put(img, '/Guests/PO12/couleurs.txt', b'#102030 fond\r\n# commentaire\r\n405060\r\n')   # fond, éteint (allumé : défaut)
    s = open_device(sys.argv[1])
    vp = s.vp
    hle.enable_audio(vp)
    d = os.path.join(work_dir(), 'shots')
    os.makedirs(d, exist_ok=True)
    st = 0
    for _ in range(60):
        st = vp.r32(CFW_RAM)
        m = st and vp.r32(st + 4) == 1 and vp.r32(st + O['menu'])
        if m and vp.r32(m) == 1:
            break
        s.run_ms(200)
    s.run_ms(800)
    s.turn(-40, after_ms=300)                             # le premier invité : PO12
    s.tap(6, after_ms=100)
    for _ in range(80):
        if vp.r32(st + O['pgi']) and vp.r32(st + O['ready']):
            break
        s.run_ms(200)
    check('PO12 chargé', vp.r32(st + O['ready']) == 1)
    vp.eve.max_log = 200000
    vp.eve.cmd_log.clear()
    s.run_ms(1200)
    t = texts(vp)
    s.run_ms(2500)
    r = subprocess.run(['mtype', '-i', img, '::/Guests/eve_PO12.txt'], capture_output=True, env=env)
    check('(0.10.5) /Guests/eve.on : /Guests/eve.txt (registres de l\'écran) écrit', r.returncode == 0 and b' RD ' in r.stdout,
          repr(r.stdout[:300]))
    print(r.stdout.decode(errors='replace')[:400])
    S0 = guest_syms()
    cu = [int.from_bytes(vp.mu.mem_read(S0['col_user'] + 2 * k, 2), 'little') for k in range(3)]
    rgb = lambda r, g, b: (r >> 3) << 11 | (g >> 2) << 5 | b >> 3  # noqa: E731
    check('couleurs.txt : fond 102030, éteint 405060, allumé par défaut', cu == [rgb(0x10, 0x20, 0x30), rgb(0x40, 0x50, 0x60),
          rgb(235, 230, 200)], str(cu))
    check('bandes : BPM 80', 'BPM' in t and '80' in t, str(sorted(set(t)))[:200])
    s.vp.eve.screenshot(os.path.join(d, 'own_po12_1_lcd.png'), 2)

    vp.inputs.pad(1, 0, 0)                                # 1
    pk = 0
    for _ in range(10):
        s.run_ms(10)
        pk = max(pk, out_peak(vp))
    vp.inputs.pad(1, 0, 1)
    check('pad r1 c0 (= 1) : le son 1', pk > 300, str(pk))
    s.run_ms(800)

    vp.eve.cmd_log.clear()
    s.tap(9, after_ms=400)                                # BPM
    s.run_ms(300)
    check('B9 (= BPM) : 120', '120' in texts(vp), str(sorted(set(texts(vp))))[:200])

    s.tap(7, after_ms=100)                                # PLAY
    pk = 0
    for _ in range(80):
        s.run_ms(20)
        pk = max(pk, out_peak(vp))
    check('B7 (= PLAY) : le pattern de démonstration joue', pk > 300, str(pk))
    s.vp.eve.screenshot(os.path.join(d, 'own_po12_2_play.png'), 2)
    s.tap(7, after_ms=300)                                # arrêt

    s.tap(8, after_ms=300)                                # WRITE
    vp.inputs.pad(1, 2, 0); s.run_ms(80); vp.inputs.pad(1, 2, 1); s.run_ms(300)   # 3 : le son 1 au pas 3 (vide)
    s.vp.eve.screenshot(os.path.join(d, 'own_po12_3_write.png'), 2)
    vp.inputs.button(1, 0); s.run_ms(100)                 # ✱ tenu
    vp.inputs.button(5, 0); s.run_ms(80); vp.inputs.button(5, 1); s.run_ms(100)   # + PLAY : sauver
    vp.inputs.button(1, 1)
    s.run_ms(1500)
    r = subprocess.run(['mtype', '-i', img, '::/Guests/PO12/patterns.json'], capture_output=True, env=env)
    ok = False
    try:
        pj = json.loads(r.stdout)
        ok = len(pj) == 16 and all(len(p['notes']) == 16 for p in pj) and pj[0]['notes'][2] == [{'note': 1}] and pj[0]['notes'][7] == [{'note': 1}]
        detail = str(pj[0]['notes'])[:200]
    except Exception as e:  # noqa: BLE001
        detail = repr(e) + ' ' + repr(r.stdout[:200])
    check('✱ + PLAY : patterns.json au format du site, le son 1 au pas 3', ok, detail)
    r = subprocess.run(['mtype', '-i', img, '::/Guests/PO12/po12.txt'], capture_output=True, env=env)
    check('po12.txt (réglages) écrit, tempo 120', r.returncode == 0 and r.stdout.startswith(b'120 '), repr(r.stdout[:40]))
    features(s, vp, check, img, env, d)
    return check.done()


def features(s, vp, check, img, env, d):
    S = guest_syms()
    rd = lambda n, off=0, size=4: int.from_bytes(vp.mu.mem_read(S[n] + off, size), 'little', signed=size == 4)  # noqa: E731
    pat = lambda p, k: rd('pat', (p * 16 + k) * 2, 2)  # noqa: E731

    def pad(n, ms=80, rel=True):                          # numéro 1..16 : rangées 1-4, colonnes 0-3
        vp.inputs.pad(1 + (n - 1) // 4, (n - 1) % 4, 0); s.run_ms(ms)
        if rel:
            vp.inputs.pad(1 + (n - 1) // 4, (n - 1) % 4, 1); s.run_ms(60)

    def padup(n):
        vp.inputs.pad(1 + (n - 1) // 4, (n - 1) % 4, 1); s.run_ms(60)

    def btn(b, st, ms=60):
        vp.inputs.button(b, st); s.run_ms(ms)

    SOUND, SPECIAL, FX, PATTERN, PLAY, WRITE, BPM = 0, 1, 2, 3, 7, 8, 9
    btn(WRITE, 0); btn(WRITE, 1, 200)                      # sortir de l'écriture
    check('WRITE (appui court) : sort de l\'écriture', rd('write_on') == 0)
    vp.inputs.pad(2, 0, 0); pk = 0
    for _ in range(6):
        s.run_ms(10); pk = max(pk, out_peak(vp))
    vp.inputs.pad(2, 0, 1); s.run_ms(100)
    check('numéro 5 seul : joue le son 5 et le choisit', rd('sel_snd') == 4 and pk > 300, f'sel {rd("sel_snd")} pic {pk}')
    btn(SOUND, 0); pad(7); btn(SOUND, 1)
    check('SOUND + 7 : choisit le son 7', rd('sel_snd') == 6, str(rd('sel_snd')))
    btn(WRITE, 0); btn(WRITE, 1, 150)
    pad(2)
    a = pat(0, 1) >> 6 & 1
    pad(2)
    b = pat(0, 1) >> 6 & 1
    check('écriture : 2 pose le son 7 au pas 2, un 2e appui le retire', a == 1 and b == 0, f'{a} {b}')
    vp.inputs.pad(1, 3, 0); s.run_ms(80)                  # 4 tenu...
    btn(BPM, 0); btn(BPM, 1, 100)                         # ... + BPM
    padup(4)
    check('pas 4 tenu + BPM : re-trig du son 7 sur le pas 4 (posé), tempo inchangé',
          rd('rtg', 3 * 2, 2) >> 6 & 1 and pat(0, 3) >> 6 & 1 and rd('bpm') == 120, f'{rd("rtg", 6, 2)} {pat(0, 3)} {rd("bpm")}')
    btn(WRITE, 0); btn(WRITE, 1, 150)
    btn(BPM, 0); pad(8); btn(BPM, 1)
    check('BPM + 8 : volume général 50, tempo inchangé', rd('master') == 50 and rd('bpm') == 120, f'{rd("master")} {rd("bpm")}')
    vp.inputs.knob(0, 5); s.run_ms(100)
    check('potard 1 : volume général (+5 crans = 60)', rd('master') == 60, str(rd('master')))
    btn(BPM, 0); vp.inputs.knob(3, 10); s.run_ms(80); vp.inputs.knob(4, 3); s.run_ms(80); btn(BPM, 1, 100)
    check('BPM + A : swing 10 ; BPM + B : tempo 123 ; pas de preset au relâché', rd('swing') == 10 and rd('bpm') == 123,
          f'swing {rd("swing")} bpm {rd("bpm")}')
    btn(WRITE, 0); btn(PATTERN, 0); pad(6); btn(PATTERN, 1); btn(WRITE, 1, 100)
    check('WRITE + PATTERN + 6 : pattern 1 copié vers 6, sans basculer l\'écriture',
          all(pat(5, k) == pat(0, k) for k in range(16)) and any(pat(5, k) for k in range(16)) and rd('write_on') == 0)
    btn(PATTERN, 0); pad(6); btn(PATTERN, 1)
    check('PATTERN + 6 : le pattern 6', rd('cur_pat') == 5, str(rd('cur_pat')))
    btn(SPECIAL, 0); btn(PATTERN, 0); btn(PATTERN, 1); btn(SPECIAL, 1)
    check('✱ + PATTERN : efface le pattern 6 (le 1 intact)', not any(pat(5, k) for k in range(16)) and any(pat(0, k) for k in range(16)))
    btn(PATTERN, 0); pad(1); btn(PATTERN, 1)
    btn(PLAY, 0); btn(PLAY, 1)
    btn(FX, 0); vp.inputs.pad(3, 0, 0); s.run_ms(60)      # FX + 9 (stutter) tenus
    f = rd('fx_live'); pk = 0
    for _ in range(20):
        s.run_ms(20); pk = max(pk, out_peak(vp))
    vp.inputs.pad(3, 0, 1); s.run_ms(60); btn(FX, 1, 100)
    check('FX + 9 tenus en lecture : effet 9 en direct (du son), arrêté au relâché', f == 9 and pk > 300 and rd('fx_live') == 0,
          f'fx {f} pic {pk} après {rd("fx_live")}')
    btn(WRITE, 0); btn(WRITE, 1, 100)                     # écriture
    btn(FX, 0); vp.inputs.pad(1, 1, 0); s.run_ms(700); vp.inputs.pad(1, 1, 1); s.run_ms(60); btn(FX, 1, 100)
    n_fx = sum(1 for k in range(16) if rd('fxs', k, 1) == 2)
    btn(WRITE, 0); btn(WRITE, 1, 100)
    check('écriture + FX + 2 tenus : l\'effet 2 enregistré sur des pas', n_fx >= 3, str(n_fx))
    btn(FX, 0); btn(FX, 1, 100)
    check('FX seul : effets du pattern effacés', all(rd('fxs', k, 1) == 0 for k in range(16)))
    btn(WRITE, 0); s.run_ms(100)
    vp.inputs.pad(3, 1, 0); s.run_ms(60); vp.inputs.pad(3, 1, 1); s.run_ms(60)   # 10 en direct
    st = rd('sel_snd')
    vp.inputs.knob(3, 8); s.run_ms(300)                    # + A : verrou
    btn(WRITE, 1, 100)
    rec = any(pat(0, k) >> 9 & 1 for k in range(16))
    locks = sum(1 for k in range(16) if rd('lock_a', (k * 16 + 9), 1) != 0xFF)
    check('WRITE tenu en lecture + 10 : enregistré en direct (son 10), choisi', rec and st == 9, f'{rec} sel {st}')
    check('WRITE tenu + A en lecture : verrou de hauteur sur un pas', locks >= 1 and rd('write_on') == 0, f'{locks} write {rd("write_on")}')
    btn(PLAY, 0); btn(PLAY, 1)
    btn(PATTERN, 0); pad(1); pad(6); btn(PATTERN, 1)
    check('PATTERN + 1 + 6 : chaîne de 2', rd('chain_len') == 2 and rd('chain', 0, 1) == 0 and rd('chain', 1, 1) == 5)
    btn(PLAY, 0); btn(PLAY, 1)
    seen = set()
    for _ in range(80):                                    # 2 tours à 123 : 3,9 s
        s.run_ms(60); seen.add(rd('cur_pat'))
    btn(PLAY, 0); btn(PLAY, 1)
    check('la chaîne joue 1 puis 6', seen == {0, 5}, str(seen))
    s.vp.eve.screenshot(os.path.join(d, 'own_po12_4_fonctions.png'), 2)
    btn(SPECIAL, 0); btn(PLAY, 0); btn(PLAY, 1); btn(SPECIAL, 1, 1500)
    r = subprocess.run(['mdir', '-i', img, '::/Guests/PO12/po12x.bin'], capture_output=True, env=env, text=True)
    check('✱ + PLAY : po12x.bin écrit (8984 o)', '8984' in r.stdout.replace(' ', ''), r.stdout[-200:])
    r = subprocess.run(['mtype', '-i', img, '::/Guests/PO12/po12.txt'], capture_output=True, env=env)
    check('po12.txt : volume général en dernier (60)', r.stdout.strip().split(b'\n')[-1] == b'60', repr(r.stdout[-20:]))


if __name__ == '__main__':
    sys.exit(main())
