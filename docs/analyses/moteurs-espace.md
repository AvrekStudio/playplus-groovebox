# Étude : place et mémoire d'un moteur de son open source sur une piste synthé du Play+

*30/11/2026. Demande du propriétaire : porter un moteur open source sur une piste synthé du Play+ **en gardant
intact le fonctionnement de base du Play+**. Rien n'est codé : mesures et plan.*

## Principe retenu

- Un modèle d'usine (ACD, FAT, VAP, WTFM, PERC, DIRT) est **remplacé** par le nôtre, réversible depuis le menu
  Avrek OS. Branchement : la table de fonctions de ses voix (comme le Voice Sleep sur VAP, `analyses/charge-audio.md`) :
  case 4 = rendu d'un bloc de 128 flottants à 44,1 kHz, case 2 = événements (note, fin de note, pitch bend…),
  case 6 = « voix active ».
- **Le moteur vit sur la carte SD** et se charge à la demande dans un **coin réservé** en haut de la mémoire des
  samples (on retire au démarrage, par exemple, 1 Mo des ~27 Mo de la mémoire des samples). Pas d'écriture en flash
  pendant le fonctionnement, pas de déplacement du code de Polyend. Seuls le chargeur et les crochets vont en flash.
- Région MPU « normale, cache, exécutable » sur ce coin (la SDRAM est hors cache chez Polyend), comme pour les invités.

## Mesures

Compilation pour le Cortex-M7 du Play+ (arm-none-eabi-gcc 13.2, `-O2`, FPU simple précision), comptage exact des
instructions dans Unicorn (même méthode que `tools/bench_braids`). Les sources des moteurs ne sont pas dans le dépôt
(`~/src/engines` de la session).

| Moteur (licence) | Code | Tables / données | RAM par voix | 8 voix, tout compris | Coût (instr. / échantillon) |
|---|---|---|---|---|---|
| **CHIP** (Polyend, `.psyn`, MIT) | 49 Ko | 2 Ko | 0,8 Ko | **~57 Ko** | non mesuré (léger : chiptune) |
| **Braids** (MI, MIT) | ~46 Ko | ~56 Ko | ~17 Ko | **~240 Ko** | 23 à 220, médiane 108 |
| **Plaits** (MI, MIT, 24 modèles dont un FM 6 opérateurs façon DX7) | 75 Ko | 91 Ko | 8,9 Ko + 16 Ko de tampon = ~25 Ko | **~370 Ko** | 190 à 740, médiane ~435 |
| FM DX7 seul (msfa, Apache 2.0) | non mesuré (le code de Dexed dépend de JUCE) | | | | Plaits contient déjà un FM 6 op. |

Plaits, par modèle (pire de trois réglages, sur 24 échantillons par bloc) : VA_VCF 331, PHASE_DIST 463, SIX_OP ~436,
WAVE_TERRAIN 459, STRING_MACHINE 511, CHIPTUNE 188, VA 407, WAVESHAPING 292, FM 434, GRAIN 435, ADDITIVE 736,
WAVETABLE 405, CHORD 442, SPEECH 344, SWARM 391, NOISE 338, PARTICLE 569, STRING 488, MODAL 711, BASS_DRUM 351,
SNARE 445, HIHAT 404. (Le FM 6 op. est muet dans le banc : banques de sons non chargées ; son coût est mesuré.)

## Lecture

- **Place :** les trois tiennent largement dans un coin de **1 Mo** (Plaits 8 voix ≈ 370 Ko), même deux moteurs à
  la fois. 512 Ko suffiraient pour CHIP ou Braids.
- **Processeur :** même base de mesure que la charge du virtuel (instructions exactes). VAP coûte ~3,9 % par voix
  (≈ 530 instructions par échantillon sur 13 600 cycles disponibles). Plaits (~435 en médiane) coûte **à peu près
  autant que VAP** ; Braids 4 fois moins ; les pires modèles de Plaits (ADDITIVE, MODAL) ~40 % de plus que VAP.
  Avec 8 voix au maximum comme les moteurs d'usine, ça tient. Le Voice Sleep (ne pas calculer une voix muette) est à
  reprendre pour notre moteur.
- **Fréquence :** CHIP est en 44,1 kHz / blocs de 128 (format exact) ; Plaits est pensé pour 48 kHz (recaler la
  hauteur, quelques constantes de temps) ; Braids pour 96 kHz (tables de hauteur à refaire).

## Points à vérifier avant de coder

1. Que Polyend remplit la mémoire des samples **du bas vers le haut** (curseur `fw_sample_pool[2]`) et qu'un
   plafond abaissé au démarrage (`fw_sample_pool[1]`) donne un « mémoire pleine » propre, pas un plantage
   (au virtuel, avec un projet chargé de samples).
2. Où le modèle remplacé lit ses réglages (potards de la piste synthé) et comment ses voix naissent et meurent.
3. Rendu depuis la SDRAM avec cache : vérifier la charge réelle sur la machine (*Diagnostic*).

## Étapes proposées

1. Coin réservé + chargeur + une sinusoïde à la place d'un modèle d'usine (au virtuel), réversible au menu.
2. Un vrai moteur (CHIP pour la simplicité, Plaits pour la variété), potards reliés à ses paramètres.
3. Essai sur la machine.
