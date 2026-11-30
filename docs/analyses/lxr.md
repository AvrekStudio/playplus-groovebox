# La LXR sur le Play+ : étude de faisabilité (30/11/2026)

> **Mise à jour 30/11 (fin de matinée)** : la voie 2 est faite, à la demande du propriétaire : `guest/lxr02` (voir son
> README et `docs/JOURNAL.md`). Le firmware officiel tourne non modifié au Play+ virtuel. Ce qui suit est l'étude
> d'avant.

Demandée par le propriétaire : peut-on faire tourner la boîte à rythmes LXR sur le Play+, comme les firmwares du
FM-1 (Avrek OS, invités PGI) ? Rien n'est codé ici. Sources lues dans `~/src` : `lxr-sp` (Sonic Potions),
`lxr02` (Erica Synths, `erica-synths/lxr-desktop-app` 5de79e0), `elixir` (dmajka/elixir 243d14a),
`clatter-pocket` (clickysteve/clatter-pocket 90cce20), `lxr02-recomp` (gregsadetsky/lxr02-recomp c72927f).

## En bref

**Oui, et il y a un chemin court.** La LXR-02 est open source depuis octobre 2026 (GPL-3.0), et deux firmwares
du FM-1 en sont déjà des portages : **Elixir** (le plus complet) et **CLATTER Pocket**. Elixir est construit sur
la couche matérielle de Felucca et a un émulateur web, exactement comme Skiff, Melodee, CoralFlower et Hortator
qu'Avrek OS héberge déjà : on peut l'héberger par le même chemin, sans toucher à son code.

Recommandation : **1. Elixir en invité** (court, le plus riche), **2. plus tard, si on veut l'interface d'origine
de la LXR-02, son firmware officiel en natif** (plus long, mais faisable : déjà démontré sur un Cortex-M7 virtuel).

## Les versions de la LXR

| | Processeurs | Licence | Pour nous |
|---|---|---|---|
| **LXR d'origine** (Sonic Potions, 2013) | Atmega644 (interface) + STM32F4 Cortex-M4 (son, séquenceur) | GPL-3.0 (`LICENSE.txt`) | dépassée par la LXR-02 ; deux puces à faire dialoguer : non |
| **LXR-02** (Erica Synths, ouverte en octobre 2026) | **un seul STM32F765, Cortex-M7 à 216 MHz** : voix, effets, séquenceur, MIDI, carte SD, écran LCD et boutons | GPL-3.0 ; « Erica Synths », « LXR » et le matériel restent leurs marques | la référence ; même famille de cœur que le Play+ (M7 à 600 MHz) |
| **Elixir** (FM-1, dmajka) | portage de la LXR-02 au FM-1, sur Felucca | GPL-3.0 | **le plus court à héberger** |
| **CLATTER Pocket** (FM-1, clickysteve) | moteur de la LXR-02 + séquenceur génératif, sur le SDK `fm1_open` de M-VAVE | GPL-3.0 | possible, mais un autre SDK que celui de nos invités Felucca |

## Voie 1 : Elixir en invité (recommandée)

**Ce que c'est** (son README) : les six voix de la LXR-02 sur sept pistes, plus 29 moteurs sur les trois pistes
DRUM (Rings, 11 moteurs de Plaits, granulaire, ENSEMBLE…), 18 filtres, effets (bus FX, delay, 4 réverbs,
compresseur sidechain), séquenceur 32 patterns × 64 pas avec p-locks (8 par pas), conditions de déclenchement,
ratchets, longueur par piste, générateurs (Euclide, Grids, Turing…), les 85 kits d'usine de la LXR-02 (avec
l'accord d'Erica Synths), import des kits `.SND`.

**Pourquoi c'est court** : `web/emu/elixir_web.c` compile tout le firmware contre un FM-1 simulé (horloge, panneau
par la matrice de touches, LED relues, écran 240 × 240 RGB565 par `lcd_fill` / `lcd_blit`, flash NOR de 1 Mo
derrière les crochets de `storage.c`). C'est le modèle « émulateur web » de Felucca, celui de nos invités Skiff,
Melodee, CoralFlower, Hortator (`guest/sdk/webapi_pgi.h`, grande zone de 8 Mo). Le travail :
1. `guest/felucca_build.py` : une entrée `elixir` (dépôt, commit, ses en-têtes générés par `tools/gen.sh`) ;
2. `guest/elixir/plat_elixir.c` : inclure `elixir_web.c`, brancher son, horloge, écran, touches, LED, flash
   (fichier `flash.bin` sur la carte, comme Skiff) ;
3. la matrice `docs/correspondance/elixir.json` (page de câblage) : les touches du FM-1 sur la grille et les
   boutons du Play+ ;
4. test au Play+ virtuel, puis sur la machine.

**Risques**
- **La charge** : sur le FM-1, les voix tournent sur un second cœur (`FELUCCA_CPU2`) ; l'émulateur web met tout sur
  un seul. Le Play+ n'a qu'un cœur (600 MHz, flottant matériel) ; Elixir est en virgule fixe (le FM-1 n'a pas de
  FPU). Les moteurs Plaits sont « lourds » (deux à la fois au plus sur le FM-1) : à mesurer (l'auto-test de
  charge d'Avrek OS le fait), et au pire limiter ces moteurs.
- **L'écran** : 240 × 240 dans les 320 × 240 du Play+ (centré, comme les autres invités FM-1).
- **Ce qui manque à l'émulateur** : USB (audio et MIDI), mises à jour : sans objet ici.
- Le dépôt bouge vite (1.5.4 le 24/11) : on fixe un commit, comme pour les autres.

**Effort estimé** : une à deux séances (comparable à Skiff ou Hortator).

## Voie 2 : le firmware officiel de la LXR-02 en natif (plus tard)

**L'idée** : compiler le firmware d'Erica Synths **sans le modifier** pour le Cortex-M7 du Play+, au-dessus d'une
« carte LXR-02 » simulée qui le relie au matériel du Play+. On aurait la vraie LXR-02, avec son interface d'origine.

**C'est déjà démontré** : `lxr02-recomp` compile le code d'Erica (ses options de compilation) pour Cortex-M7 au-dessus
d'une carte virtuelle (`2.engine/platform/board.c`, ~900 lignes) : temps, interruptions (SysTick, TIM14, TIM2,
USART3, fin de DMA I2S), broches GPIO, l'écran LCD HD44780 lu sur ses broches, 40 boutons et LED par registres à
décalage, potentiomètres et faders par le tampon DMA de l'ADC, MIDI UART, deux DAC I2S, carte SD par blocs. Sa sortie
est identique bit à bit à la même build sur un Cortex-M7 émulé (QEMU).

**Ce qu'il faudrait faire** : notre propre carte, sur le modèle de la leur :
- son : les deux DAC I2S (blocs de 64 trames, 44,1 kHz) vers la sortie du Play+ ;
- écran : le texte du LCD dessiné sur l'écran du Play+ ;
- boutons et LED (40) : sur la grille, les boutons et les LED du Play+ ;
- potentiomètres et faders : les potards du Play+ (sans fin) convertis en valeurs absolues, avec reprise ;
- carte SD : une image disque dans un fichier sur la carte du Play+ (lecture et écriture par blocs) ;
- MIDI : le MIDI du Play+.

**Place et puissance** : la LXR-02 a 512 Ko de RAM et 992 Ko de flash au plus (`STM32F765VGTX_FLASH.ld`) : la grande
zone de 8 Mo des invités suffit. Le modèle de coût de `lxr02-recomp` donne le rendu d'un bloc à ~51 % d'un cœur à
216 MHz, soit ~110 MHz : ~20 % du Play+ [H, à mesurer]. Moteur en flottant : le Cortex-M7 du Play+ a l'unité
flottante (double précision).

**Effort estimé** : nettement plus long (plusieurs séances) : la carte simulée, la correspondance des 40 boutons, la
lecture des potards. À n'envisager que si l'interface d'origine de la LXR-02 compte plus que les ajouts d'Elixir.

## Voie 3 : CLATTER Pocket (non retenue pour l'instant)

Le moteur de la LXR-02 avec un séquenceur génératif, vérifié sur un vrai FM-1. Il est écrit sur le SDK `fm1_open`
de M-VAVE, pas sur Felucca : il faudrait un nouvel adaptateur pour ce SDK. Elixir couvre déjà le moteur de la LXR-02.

## Licences et usage

Tout est GPL-3.0 (LXR-02, Elixir, Felucca, CLATTER) ; les moteurs Mutable Instruments repris par Elixir sont MIT.
Comme pour les autres invités : les `.pgi` sont pour l'usage personnel du propriétaire, pas distribués ; les noms
« Erica Synths » et « LXR » restent les marques d'Erica Synths.

## Proposition

1. Héberger **Elixir** par la voie 1 (une à deux séances), test au Play+ virtuel puis sur la machine, mesure de la
   charge avec les moteurs Plaits.
2. Selon l'usage : rester sur Elixir, ou ouvrir la voie 2 (LXR-02 d'origine) plus tard.
