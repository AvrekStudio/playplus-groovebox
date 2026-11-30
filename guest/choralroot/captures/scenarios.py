# Captures des écrans de ChoralRoot (émulateur headless de son dépôt, compilé pour Linux : ~/src/choral/linemu/emu).
# Chaque scénario part d'un allumage neuf : réveil (C4), puis ses gestes, puis une capture.
# (nom, titre FR, groupe, description FR (geste), script)
H = lambda b, ms=700: f"btn {b} down\nwait {ms}\n"           # tenu (calque ouvert), pas relâché
T = lambda b: f"btn {b}\nwait 400\n"
K = lambda k, n: f"knob {k} {n:+d}\nwait 250\n"
Kd = lambda k, n: "".join(f"knob {k} {1 if n > 0 else -1:+d}\nwait 350\n" for _ in range(abs(n)))
UP = lambda b: f"btn {b} up\nwait 300\n"
CH = "btn G#3 down\nbtn G3 down\nbtn D4 down\nwait 500\n"     # Dm7 tenu
S = []
def sc(name, title, grp, gest, script): S.append((name, title, grp, gest, script))

sc('vue_accord', 'Vue Chord', 'Vues', 'MIN + m7 tenus, D4', CH)
for i, (n, t) in enumerate([('clavier', 'Keyboard'), ('notes', 'Notes'), ('geek', 'Geek Out'), ('scope', 'Scope'), ('geek2', 'Geek Out 2')]):
    sc('vue_' + n, 'Vue ' + t, 'Vues', 'HOME tapé %d fois sur la vue, accord tenu' % (i + 1), ''.join(T('HOME') for _ in range(i + 1)) + CH)
sc('menu_vues', 'Menu des vues', 'Vues', 'HOME tenu 0,6 s', H('HOME', 900))

for k, t, g in [('SELECT', 'Tempo', 'SELECT'), ('PRESETS', 'Son de l’accord', 'PRESETS'), ('ALGORITHM', 'Son de basse', 'ALGORITHM'),
                ('KNOB1', 'Voicing', 'KNOB 1'), ('KNOB2', 'Registre de basse', 'KNOB 2'), ('KNOB3', 'Paramètre de PERF', 'KNOB 3'),
                ('KNOB4', 'Envoi vers l’effet', 'KNOB 4')]:
    sc('pop_' + k.lower(), 'Pop-up ' + t, 'Pop-ups des potards', g + ' tourné', K(k, 1))
for k, t in [('SELECT', 'Niveau du métronome'), ('PRESETS', 'Moteur de l’accord'), ('ALGORITHM', 'Moteur de basse'), ('KNOB1', 'Point de split')]:
    sc('pop_opt_' + k.lower(), 'Pop-up ' + t, 'Pop-ups des potards', 'OPT (GLO) tenu + ' + k, H('GLO', 150) + K(k, 1))
sc('pop_bass_algo', 'Pop-up Niveau de basse', 'Pop-ups des potards', 'BASS (ENV) tenu + ALGORITHM', H('ENV', 150) + K('ALGORITHM', 1))

sc('fx_tap', 'FX on', 'Calque FX', 'FX tapé', 'btn FX 100\nwait 120\n')
for i in range(14):
    sc('fx_%d' % i, 'Calque FX, page %d' % (i + 1), 'Calque FX', 'FX tenu' + (', SELECT +%d' % i if i else ''), 'btn FX 600\nwait 400\n' + Kd('SELECT', i))
sc('key_tap', 'Key Mode on', 'Calque KEY', 'KEY (SEL) tapé', T('SEL'))
for i in range(3):
    sc('key_%d' % i, 'Calque KEY page %d' % (i + 1), 'Calque KEY', 'KEY (SEL) tenu' + (', SELECT +%d' % i if i else ''), 'btn SEL 600\nwait 400\n' + Kd('SELECT', i))
sc('bass_tap', 'Basse on', 'Calque BASS', 'BASS (ENV) tapé', T('ENV'))
for i in range(5):
    sc('bass_%d' % i, 'Calque BASS, comportement %d' % (i + 1), 'Calque BASS', 'BASS (ENV) tenu' + (', SELECT +%d' % i if i else ''), 'btn ENV 600\nwait 400\n' + Kd('SELECT', i))
sc('lock_tap', 'LOCK on', 'Calque LOCK', 'LOCK (LFO) tapé', T('LFO'))
sc('lock_layer', 'Calque LOCK', 'Calque LOCK', 'LOCK (LFO) tenu', 'btn LFO 600\nwait 400\n')
sc('latch', 'LATCH', 'Calque LOCK', 'OPT (GLO) tenu + LFO', H('GLO', 150) + T('LFO'))
sc('perf_tap', 'PERF on', 'Calque PERF', 'PERF (ARP) tapé, accord tenu', T('ARP') + CH)
for i in range(12):
    sc('perf_%d' % i, 'Calque PERF, mode %d' % (i + 1), 'Calque PERF', 'PERF (ARP) tenu' + (', SELECT +%d' % i if i else ''), 'btn ARP 600\nwait 400\n' + Kd('SELECT', i))
sc('bperf', 'Calque Bass PERF', 'Calque PERF', 'BASS (ENV) tenu + PERF (ARP) tenu', H('ENV', 150) + 'btn ARP 600\nwait 400\n')

sc('picker', 'Choix du moteur', 'Sons', 'EDIT tenu', 'btn EDIT 700\nwait 400\n')
sc('save', 'Sauvegarde du son', 'Sons', 'SAVE tapé', T('SAVE'))
sc('save_all', 'Tout sauvegarder', 'Sons', 'SAVE tenu', 'btn SAVE 1300\nwait 60\n')
for b, g in [('FX', 'OSC'), ('SEL', 'FILT'), ('ENV', 'ENV'), ('LFO', 'LFO'), ('SEQ', 'MOD'), ('PLAY', 'FX'), ('REC', 'MIX')]:
    for j in range(4):
        n = j + (0 if g == 'OSC' else 1)
        sc('ed_%s_%d' % (g.lower(), j + 1), 'Éditeur : %s, écran %d' % (g, j + 1), 'Éditeur de son', 'EDIT, puis %s ×%d' % (b, n), T('EDIT') + T(b) * n)
for e in ['VA', 'FM TONE', 'CZ-1', 'P5', 'WHEEL', 'FM6']:
    pass
sc('ed_lane', 'Éditeur : lane suivante', 'Éditeur de son', 'EDIT, SELECT +1', T('EDIT') + K('SELECT', 1))
sc('ed_bass', 'Éditeur : son de basse', 'Éditeur de son', 'BASS (ENV) tenu + EDIT', H('ENV', 150) + T('EDIT'))
sc('ed_snap', 'Éditeur : SHIFT (snap)', 'Éditeur de son', 'EDIT, OPT (GLO) tapé', T('EDIT') + T('GLO'))

sc('opt', 'Options : groupes', 'Options', 'OPT (GLO) tapé', T('GLO'))
for i, g in enumerate(['Play', 'Chords', 'Keys', 'MIDI', 'Screen', 'Audio', 'System']):
    for j in range(16):
        sc('opt_%s_%d' % (g.lower(), j + 1), 'Options : %s, réglage %d' % (g, j + 1), 'Options', 'OPT, SELECT +%d, OCT+' % i + (', SELECT +%d' % j if j else ''), T('GLO') + Kd('SELECT', i) + T('OCT+') + Kd('SELECT', j))
sc('play_menu', 'Menu PLAY', 'Looper', 'LOOP (PLAY) tenu', 'btn PLAY 600\nwait 400\n')
for i in range(1, 3):
    sc('play_menu_%d' % i, 'Menu PLAY, page %d' % (i + 1), 'Looper', 'LOOP tenu, SELECT +%d' % i, 'btn PLAY 600\nwait 400\n' + Kd('SELECT', i))
for i in range(1, 6):
    sc('play_mode_%d' % i, 'Menu PLAY, mode d’enregistrement %d' % (i + 1), 'Looper', 'LOOP tenu, KNOB 1 +%d' % i, 'btn PLAY 600\nwait 400\n' + Kd('KNOB1', i))
sc('play_loops', 'Menu PLAY : les boucles', 'Looper', 'LOOP tenu, puis OPT (GLO) tenu', 'btn PLAY 600\nwait 400\n' + H('GLO', 400))
sc('seq_trig', 'Éditeur de boucle : Trig', 'Looper', 'SEQ tapé, SELECT +1', T('SEQ') + Kd('SELECT', 1))
sc('drums', 'Menu du beat : Drums', 'Looper', 'SEQ tenu, SELECT +1', 'btn SEQ 700\nwait 400\n' + Kd('SELECT', 1))
sc('rec', 'REC (armé / décompte)', 'Looper', 'REC tapé', T('REC'))
sc('rec_play', 'Enregistrement', 'Looper', 'REC, accord, attendre', T('REC') + 'wait 2500\n' + CH)
sc('seq_tap', 'Éditeur de boucle', 'Looper', 'SEQ tapé', T('SEQ'))
sc('seq_hold', 'Menu du beat (SEQ tenu)', 'Looper', 'SEQ tenu', 'btn SEQ 700\nwait 400\n')
sc('beat', 'Beat on', 'Looper', 'OPT (GLO) tenu + SEQ', H('GLO', 150) + T('SEQ'))
sc('panic', 'PANIC', 'Divers', 'OCT- + OCT+ ensemble', 'btn OCT- down\nbtn OCT+ down\nwait 200\nbtn OCT+ up\nbtn OCT- up\nwait 200\n')
sc('oct_up', 'Octave +1', 'Divers', 'OCT+ tapé', T('OCT+'))
sc('logo', 'Logo de démarrage', 'Divers', 'à l’allumage', None)
