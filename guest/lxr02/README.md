# Invité LXR-02 (la boîte à rythmes d'Erica Synths sur le Play+)

Le **firmware officiel de la LXR-02** (Erica Synths, GPL-3.0, `erica-synths/lxr-desktop-app` commit `5de79e0`),
**non modifié**, compilé pour le Cortex-M7 du Play+ et lancé par Avrek OS comme les firmwares du FM-1. Il tourne
au-dessus d'une « carte Play+ » à nous (`board.c`, `hal.c`) qui remplace le matériel de la LXR-02 : écran, boutons,
LED, potards, faders, encodeur, son, carte SD.

## Installer sur la carte SD du Play+

```
/Guests/LXR-02.pgi
/Guests/LXR-02/card.img      la carte SD de la LXR (6 Mo, ~20 projets ; 64 kits d'usine dans le projet 0)
```

Ensuite, la LXR n'écrit jamais `card.img` : ce qu'elle sauvegarde (SAVE + PROJECT, comme sur la vraie) va dans des
morceaux de 32 Ko à côté (`seg000.bin`…, avec `seg.id`), écrits un par un 1 s après sa dernière écriture (bande SAUV :
morceaux écrits, « * » tant qu'il en reste). Au lancement : `card.img`, puis les morceaux par-dessus. Pour repartir de
la carte d'usine : effacer `seg*.bin` et `seg.id` (un `card.img` remplacé ignore de lui-même les anciens morceaux).

Puis, au menu d'allumage d'Avrek OS, choisir **LXR-02.pgi**. La LXR démarre (« Sonic Potions / LXR2 Drums V 1.7 »,
puis le chargement des kits). Sans `card.img`, elle démarre sans carte (« No Card! ») avec un kit vide.

## Commandes (matrice `docs/correspondance/lxr02.json`)

| LXR-02 | Play+ |
|---|---|
| Encodeur DATA, clic | encodeur, clic (B6) |
| Potards 1-4 (sous l'écran) | potards 1-4 |
| Fader VOLUME | potard 5 (gain de sortie) |
| Faders DRUM1, DRUM2, DRUM3, SNARE, CLP/CYM, HIHATS | potards 6-11 |
| Pas 1-16 | grille, rangée 1 |
| BAR ◀ / ▶ | bloc, rangée 1, colonnes 19 / 20 |
| Voix DRUM1 … OP HH | bloc, colonne 20, rangées 2-8 |
| OSC, AEG / MOD, FM / CLICK, FILTER / LFO | bloc, colonnes 17-18, rangées 4 / 5 / 6 / 7 |
| MIX | bloc, rangée 8, colonne 18 |
| SHIFT, PLAY, REC, COPY | Shift, B7, B8, B9 |
| VOICE, PERF, LOAD, SAVE | Patterns (B2), Fill (B1), B0, B3 |

Les LED de la LXR s'allument sur les pads. Chaque pad a deux états, chacun avec sa couleur et sa luminosité :
**allumé** (la LED du bouton LXR relié est allumée) et **éteint**. Par défaut (`colors_default` dans `board.c`) :
la famille du bouton relié (pas rouge-orangé, voix jaune, OSC… MIX bleu, BAR vert, VOICE… SAVE blanc, SHIFT… COPY
violet), allumé à 100 %, éteint à 8 % de la même couleur ; un pad sans bouton reste noir.

**`/Guests/LXR-02/map.json`** (facultatif) : le JSON de la page « Câblage LXR-02 → Play+ »
(`lxr02-playplus-map/1`). Lu au lancement, sans rien reconstruire : il remplace le câblage compilé (`links`, sauf les
liens Shift) et applique `pad_colors` : `[{pad, on:"#rrggbb", on_level:0..100, off:"#rrggbb", off_level:0..100}]`
(pad = index 0..159 de la grille du Play+). L'outil **Peindre** de la page remplit ces couleurs. Sans fichier : le
câblage de `docs/correspondance/lxr02.json` compilé dans l'invité. `build_lxr02.py` compile aussi les `pad_colors`
de ce fichier s'il en a (`map_col`).

Au lancement, la carte se lit par bouts de 64 Ko (un par passage de la boucle d'Avrek OS, écran « CHARGEMENT nn % »),
puis le firmware démarre : tout lire d'un coup bloquait la machine plusieurs secondes et l'écran du Play+ ne revenait
pas (30/11). Diagnostic : un fichier `diag.on` dans le dossier de l'invité fait écrire `diag.txt` toutes les 2 s (boucle,
tranches, dessins, son) ; à n'activer que pour chercher, l'écriture fait craquer le son. Variante de carte de 2 Mo :
`LXR_CARD_MB=2 LXR_NAME=LXR2MB build_lxr02.py sortie.pgi` (dossier `/Guests/LXR2MB/`).

L'écran montre le LCD de la LXR et l'état de VOICE / PERF / LOAD / SAVE et SHIFT / PLAY / REC / COPY. Bandes :
CARTE (carte lue), SAUV (morceaux de la carte écrits), MAP (`int` = câblage compilé, `SD` = map.json lu, `err` = map.json
illisible, câblage compilé gardé), VOL, SOUS (trames de son manquées : doit rester à 0), RES (réserve de son la plus
basse de la dernière seconde, en ms : 20-23 normal, proche de 0 = la LXR peine à suivre).

## Construire

```
sudo apt-get install -y gcc-arm-none-eabi libnewlib-arm-none-eabi cmake ninja-build mtools dosfstools
python3 guest/lxr02/build_lxr02.py          # -> guest/lxr02/LXR-02.pgi et guest/lxr02/card.img
TARGET=playplus-1.3.0-own scripts/test.sh vdev_own_lxr02
```

Les sources tierces sont clonées dans `~/src` à des commits fixés (`lxr02` ; `elixir` pour les kits d'usine de la
LXR-02, distribués avec l'accord d'Erica Synths). Le `.pgi` et `card.img` sont pour un **usage personnel** : jamais
commités ni distribués. « Erica Synths » et « LXR-02 » sont des marques d'Erica Synths.

## Comment ça marche (détails dans `board.c` et `docs/JOURNAL.md`, 30/11)

- Chaque périphérique de la STM32F765 (GPIO, minuteries, UART, I2S…) et du cœur (SCB, NVIC, SysTick, DWT, FPU) est
  une variable en RAM (en-têtes générés par `build_lxr02.py`) ; le firmware y lit et écrit comme dans ses registres.
  Principe repris de `lxr02-recomp` (gregsadetsky), code à nous.
- Le `main()` de la LXR tourne dans une coroutine : Avrek OS lui donne la main à chaque tour de sa boucle ; il la rend
  toutes les 2 ms (dans les fonctions HAL) ou quand il attend.
- Ses interruptions sont appelées par la carte à leur heure : SysTick au temps réel, TIM14 (horloge du séquenceur) au
  compte des trames de son calculées, la fin de DMA du son dès que la réserve a de la place.
- L'interruption audio d'Avrek OS ne fait que recopier une réserve de ~23 ms.

## Pas encore fait

- MIDI (entrée et sortie DIN, USB).
- Couche Shift dans la matrice (les liens « Shift » de la page de câblage sont ignorés).
- Les sorties séparées (la LXR a deux sorties stéréo : on les mélange).
