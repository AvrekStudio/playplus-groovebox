# PO12 : un PO-12 « rhythm » sur le Play+

Invité Avrek OS natif, réécrit en C d'après l'émulateur web [ulnd/po-12](https://github.com/ulnd/po-12) (MIT,
© Jake Chvatal). Aucun code du site n'est repris ; les 16 sons (`public/samples`) sont intégrés au `.pgi` par
`build_po12.py` (pas dans git).

```sh
python3 guest/po12/build_po12.py        # -> guest/po12/po12.pgi, à copier en /Guests/PO12.pgi
TARGET=playplus-1.3.0-own scripts/test.sh vdev_own_po12
```

- **Câblage** : `docs/correspondance/po12.json` (fait sur la page « Câblage firmware → Play+ », appareil PO-12),
  intégré ; un `/Guests/PO12/map.json` le remplace sans recompiler.
- **Comme le site** : 16 sons, 16 patterns de 16 pas, SOUND puis un numéro, PATTERN puis un numéro (en lecture : à la
  fin du tour), WRITE (les numéros posent / retirent le son choisi), PLAY, BPM 80 → 120 → 140.
- **Ajouté** (inactif sur le site) : A = hauteur du son choisi, B = sa durée ; tempo fin, swing (jusqu'à 50 %),
  métronome ; PATTERN + WRITE efface le pattern, SOUND + WRITE retire le son choisi, BPM + A / B tempo fin / swing,
  SOUND + A volume du son, ✱ + PLAY sauve, ✱ + WRITE recharge, ✱ + PATTERN copie (puis un numéro : colle),
  ✱ + BPM métronome, ✱ + SOUND écoute les 16 sons. FX : rien, comme sur le site.
- **Carte** : `/Guests/PO12/patterns.json` (même format que l'export du site : on passe ses patterns de l'un à
  l'autre) et `/Guests/PO12/po12.txt` (tempo, swing, métronome, réglages des sons), sauvés 3 s après un changement.
- **Écran** : un LCD redessiné (tempo à 7 segments, les 16 patterns, un danseur, les bobines A / B, les 16 pas).
