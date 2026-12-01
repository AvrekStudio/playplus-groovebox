# PO12 : un PO-12 « rhythm » sur le Play+

Invité Avrek OS natif, réécrit en C d'après l'émulateur web [ulnd/po-12](https://github.com/ulnd/po-12) (MIT,
© Jake Chvatal). Aucun code du site n'est repris ; les 16 sons (`public/samples`) sont intégrés au `.pgi` par
`build_po12.py` (pas dans git), comme les dessins du LCD (capturés à la construction).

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
- **Écran** : le LCD du site lui-même (ses dessins SVG, MIT), recomposé en carré. `lcd/capture.py` compile le site,
  l'ouvre dans Chrome sans fenêtre et capture chaque segment (éteint gris clair / allumé noir, comme le site) ;
  `lcd/compose.py` déplace les blocs dans le 240 x 240 (choix du propriétaire : « blocs réorganisés ») et écrit
  `build/lcd.c` (fond fixe et 143 masques en alpha 4 bits). `po12.c` allume les segments comme les composants du
  site : modes, chiffres, 16 pas, icônes, machine à coudre (SpoolIndicator, SpoolFeeder, SpoolStamp, SpinningWheel,
  useSpoolAnimator), personnage (useFigureAnimator : kick, charleston, batterie, clap, cloche), indicateurs de
  pattern, bobines A / B, métronome. Seul écart : sans horloge, l'afficheur montre le tempo au lieu de l'heure.

## Diagnostic sur la machine (02/12)

PO12 est lié en SDRAM (0x81E00000, 2 Mo, comme LOOM et les invités Felucca) : en OCRAM (472 Ko sur 512),
il n'avait ni image ni son sur la machine alors que le Play+ virtuel passait.
Pour comprendre un nouveau souci : créer un fichier vide `/Guests/PO12/diag.on` sur la carte SD ;
PO12 écrit alors toutes les 2 s `/Guests/PO12/diag.txt` (ms, nombre de tick / audio / event / draw,
lecture, pas, crête audio, BPM).
