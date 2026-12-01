#!/usr/bin/env python3
"""Recompose le LCD capturé (capture.py) dans l'écran carré de l'invité (240 x 240) et l'écrit en C (build/lcd.c).

Chaque bloc du LCD (métronome et modes, chiffres, machine à coudre, personnage, bobines, patterns, icônes, pas) est
déplacé et agrandi pour remplir le carré (choix du propriétaire, 01/12 : « blocs réorganisés »). Couches :
  * fond beige (couleur CSS « beige » du site) ;
  * le dessin fixe (jamais éteint : le corps de la machine, les lettres A et B...) : alpha 4 bits sur 240 x 240 ;
  * chaque segment : alpha 4 bits dans son cadre ; éteint il est gris clair (« hidden »), allumé presque noir
    (« visible ») ; le métronome : deux masques (retourné ou non), allumés tour à tour, sans gris.
usage: compose.py CAPTURE build/lcd.c [aperçu.png]"""
import json
import sys

import numpy as np
from PIL import Image

DSF = 4
BEIGE = np.array([245, 245, 220], np.float32)
GHOST = np.array([210, 210, 200], np.float32)
INK = np.array([24, 24, 22], np.float32)
# blocs : rectangle source (px CSS du LCD : x0, y0, x1, y1) -> origine dans le carré et échelle
LAYOUT = {
    'metronomeModeContainer': ((2, 2, 110, 36), (2, 3), 1.2),
    'timeBox': ((226, 4, 316, 36), (130, 5), 1.15),
    'sewingMachineBlock': ((100, 10, 190, 108), (-2, 46), 1.15),
    'coolFigureBlock': ((190, 34, 254, 108), (136, 50), 1.12),
    'soundTumblerLineBox': ((254, 34, 316, 108), (180, 148), 0.95),
    'patternIndicator': ((4, 38, 110, 66), (2, 162), 1.15),
    'playPauseIcons': ((4, 66, 90, 90), (2, 198), 1.1),
    'beatsContainer': ((4, 110, 318, 124), (2, 226), 0.75),
}
W = 240


def tf(block, x, y):
    (sx0, sy0, _, _), (dx, dy), s = LAYOUT[block]
    return dx + (x - sx0) * s, dy + (y - sy0) * s


def place(alpha_full, block, out):
    """alpha_full : alpha (0..1) sur le LCD capturé (DSF) ; le bloc rendu à sa place, ajouté (max) dans out"""
    (sx0, sy0, sx1, sy1), (dx, dy), s = LAYOUT[block]
    ys, xs = np.nonzero(alpha_full > 0.02)
    if not len(xs):
        return None
    x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
    crop = Image.fromarray((alpha_full[y0:y1, x0:x1] * 255).astype(np.uint8))
    # position et taille cibles (au pixel près : on garde la grille du carré)
    tx0, ty0 = dx + (x0 / DSF - sx0) * s, dy + (y0 / DSF - sy0) * s
    tw, th = (x1 - x0) / DSF * s, (y1 - y0) / DSF * s
    ix0, iy0 = int(np.floor(tx0)), int(np.floor(ty0))
    iw, ih = int(np.ceil(tx0 + tw)) - ix0, int(np.ceil(ty0 + th)) - iy0
    # rééchantillonnage sur une grille fine puis moyenne (décalage sous-pixel compris)
    K = 8
    big = crop.resize((max(1, int(round(tw * K))), max(1, int(round(th * K)))), Image.LANCZOS)
    canvas = Image.new('L', (iw * K, ih * K), 0)
    canvas.paste(big, (int(round((tx0 - ix0) * K)), int(round((ty0 - iy0) * K))))
    a = np.asarray(canvas.resize((iw, ih), Image.BOX)).astype(np.float32) / 255.0
    if out is not None:
        for yy in range(ih):
            for xx in range(iw):
                X, Y = ix0 + xx, iy0 + yy
                if 0 <= X < W and 0 <= Y < W:
                    out[Y, X] = max(out[Y, X], a[yy, xx])
    return ix0, iy0, a


def main(cap, out_c, preview=None):
    info = json.load(open(cap + '/segments.json'))
    segs = info['segs']
    base = np.asarray(Image.open(cap + '/base.png').convert('RGB')).astype(np.float32)
    H, Wl = base.shape[:2]
    gi = (GHOST - INK).max()
    cover = np.zeros((H, Wl), np.float32)
    masks = []
    for i, s in enumerate(segs):
        on = np.asarray(Image.open(cap + '/on_%04d.png' % i).convert('RGB')).astype(np.float32)
        a = np.clip((base - on).max(axis=2) / gi, 0, 1)
        masks.append(a)
        cover = np.maximum(cover, a)
    # le dessin fixe : l'encre du fond hors segments (son alpha vers l'encre)
    stat = np.clip((BEIGE - base).max(axis=2) / (BEIGE - INK).max(), 0, 1)
    stat[cover > 0.05] = 0.0
    stat[stat < 0.06] = 0.0
    # (le cadre noir du LCD, 2 px CSS, n'est pas repris : l'écran entier est le LCD)
    stat[:3 * DSF, :] = stat[-3 * DSF:, :] = 0
    stat[:, :3 * DSF] = stat[:, -3 * DSF:] = 0
    blocks = list(LAYOUT)
    st_out = np.zeros((W, W), np.float32)
    yy, xx = np.mgrid[0:H, 0:Wl] / DSF
    for b in blocks:
        (sx0, sy0, sx1, sy1), _, _ = LAYOUT[b]
        sel = (xx >= sx0) & (xx < sx1) & (yy >= sy0) & (yy < sy1)
        place(np.where(sel, stat, 0), b, st_out)
    # métronome : deux masques, sans le fond
    met = []
    for k in range(2):
        img = np.asarray(Image.open(cap + '/met_%d.png' % k).convert('RGB')).astype(np.float32)
        met.append(np.clip((base - img).max(axis=2) / (BEIGE - INK).max(), 0, 1))
    seg_out = []
    for i, s in enumerate(segs):
        r = place(masks[i], s['block'], None)
        seg_out.append(r)
    met_out = [place(m, 'metronomeModeContainer', None) for m in met]

    def q4(a):
        return np.clip(np.round(a * 15), 0, 15).astype(np.uint8)

    data = bytearray()
    table = []
    for r in seg_out + met_out:
        if r is None:
            table.append((0, 0, 0, 0, 0))
            continue
        x0, y0, a = r
        q = q4(a).flatten()
        if len(q) % 2:
            q = np.append(q, 0).astype(np.uint8)
        off = len(data)
        data += ((q[0::2] << 4) | q[1::2]).astype(np.uint8).tobytes()
        table.append((x0, y0, a.shape[1], a.shape[0], off))
    sq = q4(st_out).flatten()
    with open(out_c, 'w') as f:
        f.write('/* généré par guest/po12/lcd/compose.py depuis le LCD de po-12 web (ulnd/po-12, MIT, © Jake Chvatal) */\n')
        f.write('const unsigned char po_lcd_static[%d] = {\n' % (len(sq) // 2))
        pk = (sq[0::2] << 4) | sq[1::2]
        for i in range(0, len(pk), 32):
            f.write(','.join(str(v) for v in pk[i:i + 32]) + ',\n')
        f.write('};\nconst short po_lcd_seg[%d][5] = {\n' % len(table))
        f.write(',\n'.join('{%d,%d,%d,%d,%d}' % t for t in table) + '};\n')
        f.write('const unsigned char po_lcd_mask[%d] = {\n' % max(1, len(data)))
        for i in range(0, len(data), 32):
            f.write(','.join(str(v) for v in data[i:i + 32]) + ',\n')
        f.write('};\nconst int po_lcd_nseg = %d;\n' % len(segs))
    print('segments', len(segs), 'masques', len(data), 'o, fond', len(sq) // 2, 'o')
    if preview:
        for name, lit in (('off', set()), ('on', set(range(len(segs) + 2)))):
            img = np.tile(BEIGE, (W, W, 1))
            img = img * (1 - st_out[..., None]) + INK * st_out[..., None]
            for i, r in enumerate(seg_out + met_out):
                if r is None or (i >= len(segs) and i - len(segs) != (1 if name == 'on' else 0)):
                    continue
                x0, y0, a = r
                col = INK if (i in lit or i >= len(segs)) else GHOST
                for yy2 in range(a.shape[0]):
                    for xx2 in range(a.shape[1]):
                        X, Y = x0 + xx2, y0 + yy2
                        if 0 <= X < W and 0 <= Y < W and a[yy2, xx2] > 0:
                            img[Y, X] = img[Y, X] * (1 - a[yy2, xx2]) + col * a[yy2, xx2]
            Image.fromarray(img.astype(np.uint8)).resize((480, 480), Image.NEAREST).save(preview.replace('.png', '_%s.png' % name))


if __name__ == '__main__':
    main(*sys.argv[1:])
