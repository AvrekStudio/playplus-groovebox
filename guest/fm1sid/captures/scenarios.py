# Captures des écrans de FM-1 SID (banc harness.c : son module fm1-dock sur notre hôte, temps simulé).
# Chaque scénario part d'un allumage neuf (le lecteur, 1er morceau), puis ses gestes, puis une capture.
# (nom, titre FR, groupe, geste FR, script)
T = lambda b, ms=100: f"btn {b} {ms}\nwait 400\n"
K = lambda k, n: "".join(f"knob {k} {1 if n > 0 else -1:+d}\nwait 250\n" for _ in range(abs(n)))
H = lambda b: f"btn {b} down\nwait 300\n"
SYN = T('HOME')
SEQ = SYN + T('SEQ')
ED = K('PRESETS', 1) + 'wait 600\n' + T('SEQ')        # (un morceau GoatTracker : l'éditeur s'ouvre sur lui)
S = []
def sc(name, title, grp, gest, script): S.append((name, title, grp, gest, script))

sc('lecteur', 'Lecteur : le morceau joue', 'Lecteur', 'à l’allumage', 'wait 1500\n')
for i in range(1, 4):
    sc('lecteur_%d' % i, 'Lecteur : morceau %d' % (i + 1), 'Lecteur', 'PRESETS +%d (ou OCT+)' % i, K('PRESETS', i) + 'wait 1500\n')
sc('lecteur_sub', 'Lecteur : sous-morceau', 'Lecteur', 'PRESETS +1, ALGORITHM +1', K('PRESETS', 1) + K('ALGORITHM', 1) + 'wait 1200\n')
sc('lecteur_pause', 'Lecteur : pause', 'Lecteur', 'PLAY', 'wait 800\n' + T('PLAY'))
sc('lecteur_moteur', 'Lecteur : moteur propre (au lieu de reSID)', 'Lecteur', 'EDIT', 'wait 800\n' + T('EDIT') + 'wait 800\n')
sc('lecteur_jeu', 'Lecteur : jouer par-dessus', 'Lecteur', 'une touche tenue (C4)', 'wait 800\nkey C4 down\nwait 500\n')
sc('fx', 'Page des effets', 'Effets', 'FX', T('FX'))
sc('fx_reglee', 'Effets réglés', 'Effets', 'FX, KNOB1-4 et SELECT tournés', T('FX') + K('KNOB1', 4) + K('KNOB2', 3) + K('KNOB3', 1) + K('KNOB4', 4) + K('SELECT', 3))
sc('fx_puce', 'Effets : puce 6581 / 8580', 'Effets', 'FX, PRESETS', T('FX') + K('PRESETS', 1) + 'wait 300\n')

sc('synth', 'Synthé SID', 'Synthé', 'HOME (appui court)', SYN)
for i in range(1, 12):
    sc('synth_p%d' % i, 'Synthé : instrument %d' % (i + 1), 'Synthé', 'HOME, PRESETS +%d' % i, SYN + K('PRESETS', i))
sc('synth_note', 'Synthé : une note jouée', 'Synthé', 'HOME, C4 tenue', SYN + 'key C4 down\nwait 400\n')
sc('synth_knobs', 'Synthé : KNOB1-4 (coupure, résonance, attaque, relâche)', 'Synthé', 'HOME, KNOB1-4 tournés', SYN + K('KNOB1', 3) + K('KNOB2', 3) + K('KNOB3', 2) + K('KNOB4', 2))
sc('synth_oct', 'Synthé : octave +1', 'Synthé', 'HOME, OCT+', SYN + T('OCT+'))
sc('seq', 'Séquenceur pas à pas', 'Séquenceur du synthé', 'HOME, SEQ', SEQ)
sc('seq_play', 'Séquenceur : lecture', 'Séquenceur du synthé', 'HOME, SEQ, PLAY', SEQ + T('PLAY') + 'wait 1000\n')
sc('seq_rec', 'Séquenceur : enregistrement', 'Séquenceur du synthé', 'HOME, SEQ, REC, des notes', SEQ + T('REC') + 'key C4 200\nwait 200\n' + K('SELECT', 2) + 'key E4 200\nwait 300\n')
sc('seq_t2', 'Séquenceur : piste 2', 'Séquenceur du synthé', 'HOME, SEQ, ENV', SEQ + T('ENV'))
sc('seq_t3', 'Séquenceur : piste 3 (batterie)', 'Séquenceur du synthé', 'HOME, SEQ, LFO', SEQ + T('LFO'))
sc('seq_t1', 'Séquenceur : piste 1', 'Séquenceur du synthé', 'HOME, SEQ, SEL', SEQ + T('ENV') + T('SEL'))
sc('seq_tempo', 'Séquenceur : tempo', 'Séquenceur du synthé', 'HOME, SEQ, ALGORITHM', SEQ + K('ALGORITHM', 4))
sc('seq_patch', 'Séquenceur : instrument de la piste', 'Séquenceur du synthé', 'HOME, SEQ, PRESETS', SEQ + K('PRESETS', 2))

for i, p in enumerate(['PATTERNS', 'ORDERS', 'INSTRUMENT', 'TABLES', 'SONG']):
    sc('ed_%s' % p.lower(), 'Éditeur GoatTracker : ' + p, 'Éditeur GoatTracker', 'lecteur sur un .sng, SEQ' + (' puis SEQ ×%d' % i if i else ''), ED + T('SEQ') * i)
sc('ed_nouveau', 'Éditeur : nouveau morceau (depuis un .sid)', 'Éditeur GoatTracker', 'lecteur sur un .sid, SEQ', T('SEQ'))
sc('ed_rec', 'Éditeur : REC (édition)', 'Éditeur GoatTracker', 'éditeur, REC', ED + T('REC'))
sc('ed_note', 'Éditeur : note écrite', 'Éditeur GoatTracker', 'éditeur, REC, une note', ED + T('REC') + 'key C4 150\nwait 300\n')
sc('ed_play', 'Éditeur : lecture (le curseur suit)', 'Éditeur GoatTracker', 'éditeur, PLAY', ED + T('PLAY') + 'wait 800\n')
sc('ed_seqheld', 'Éditeur : SEQ tenu (les raccourcis)', 'Éditeur GoatTracker', 'éditeur, SEQ tenu', ED + H('SEQ') + 'wait 400\n')
sc('ed_mute', 'Éditeur : canal coupé', 'Éditeur GoatTracker', 'éditeur, LFO', ED + T('LFO'))
sc('ed_curseur', 'Éditeur : curseur déplacé', 'Éditeur GoatTracker', 'éditeur, SELECT +3, PRESETS +4', ED + K('SELECT', 3) + K('PRESETS', 4))
sc('ed_pattern', 'Éditeur : autre pattern', 'Éditeur GoatTracker', 'éditeur, KNOB2 +1', ED + K('KNOB2', 1))
sc('ed_instr_knob', 'Éditeur : instrument des touches', 'Éditeur GoatTracker', 'éditeur, KNOB1 +2', ED + K('KNOB1', 2))
sc('ed_instr_sons', 'Éditeur INSTRUMENT : sons tout prêts', 'Éditeur GoatTracker', 'INSTRUMENT, KNOB2 +3', ED + T('SEQ') * 2 + K('KNOB2', 3))
for i, t in enumerate(['pulse', 'filter', 'speed']):
    sc('ed_table_%s' % t, 'Éditeur TABLES : table %s' % t, 'Éditeur GoatTracker', 'TABLES, SEQ tenu + SELECT +%d' % (i + 1),
       ED + T('SEQ') * 3 + 'btn SEQ down\nwait 200\n' + K('SELECT', i + 1) + 'btn SEQ up\nwait 300\n')
sc('ed_orders_sub', 'Éditeur ORDERS : sous-morceau', 'Éditeur GoatTracker', 'ORDERS, KNOB2 +1', ED + T('SEQ') + K('KNOB2', 1))
sc('ed_save', 'Éditeur : sauvegarde', 'Éditeur GoatTracker', 'éditeur, SAVE', ED + T('SAVE') + 'wait 200\n')
sc('ed_quitter', 'Éditeur : quitter sans sauver ?', 'Éditeur GoatTracker', 'éditeur, REC, une note, HOME', ED + T('REC') + 'key C4 150\nwait 300\n' + T('HOME'))
