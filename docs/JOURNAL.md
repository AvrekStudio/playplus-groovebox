# Journal du projet (fil rouge)

Ce fichier est la mémoire du projet. **Toute nouvelle session le lit en entier avant de commencer**, et
ajoute une entrée à la fin de chaque séance de travail : ce qui a été fait, décidé, découvert, ce qui
reste en suspens. On écrit pour quelqu'un qui n'a aucun souvenir des séances précédentes. Les entrées
les plus récentes sont en bas.

## État actuel (à tenir à jour)

- **01/12, soir : PO12** (`guest/po12`), un PO-12 d'après ulnd/po-12 (MIT), invité natif réécrit en C, câblé par le
  JSON du propriétaire (`docs/correspondance/po12.json`). `vdev_own_po12` 7/7. Pas encore sur la machine.
- **01/12 : Avrek OS 0.10.2** : « Valeurs de debug : masquees » vide maintenant les bandes entières (sauf les cases
  de LOOM). **0.10.1 :** Menu d'allumage : jusqu'à 40 invités (16 avant : au-delà, les suivants dans l'ordre du
  dossier manquaient, d'où FM1SID absent sur la carte du propriétaire), triés par ordre alphabétique ; nouveau réglage
  « Valeurs de debug : affichees / masquees » (3e caractère de `/avrek.txt`). `vdev_own_debug`.
- **30/11, 23 h : FM-1 SID (joakimeriksson, 0.4) en invité** (`guest/fm1sid`) : son module fm1-dock sur notre hôte
  fm1-dock (`hbhost.h`). `vdev_own_felucca` 11/11 ; page de câblage : façade, rôles par mode, 54 captures. Pas encore
  sur la machine.
- **30/11, 22 h : ChoralRoot (Quixotic7, 0.46) en invité** (`guest/choralroot`, `guest/FELUCCA.md`). `vdev_own_felucca`
  11/11 au virtuel ; matrice par défaut = celle de CoralFlower (en attendant celle du propriétaire). Page de câblage :
  ChoralRoot ajouté (façade, rôles, 10 combinaisons, **122 captures d'écran** par groupe). Pas encore sur la machine.
- **30/11, soir : Avrek OS 0.10.0, CHIP (moteur `.psyn` de Polyend, MIT) à la place de DIRT** (`cfw/src/chip.c`).
  Réglage du menu d'allumage « DIRT : d'origine / CHIP » ; `/Synths/CHIP.psyn` chargé en OCRAM au passage au Play+
  d'origine ; 4 cases de la vtable des voix DIRT détournées. `vdev_own_chip` 11/11. **Pas encore sur la machine.**
  Limite v1 : CHIP part de ses valeurs par défaut (seuls les réglages tournés ensuite s'appliquent).
- **29/11, nuit : Avrek OS 0.7.0, mode « une piste » de View dans le Play+ d'origine** (`cfw/src/piste.c`, demande du
  28/11 23 h 51, pistes sample seulement). View alterne entre la grille de Polyend et : rangées 1-4 = les 64 pas de
  la piste choisie, 5-6 éteintes, 7-8 clavier (blanches C3..D5 en bas, noires au-dessus), colonne 20 = choix de la
  piste ; un pas modèle (work step) par piste. Fait en passant nos pads au code de Polyend (page mise à la rangée,
  potard Note pour le clavier, Select le temps d'un cran de Track Length). `vdev_own_view` 12/12. **Pas encore sur la
  machine.** La mise en page 5 colonnes de 0.6.6 n'est plus compilée (place dans la caverne ; `OWN_LAYOUT`).
  Étude Digitakt : **un paramètre non verrouillé d'un pas sample joue la valeur du work step** (mesuré, probe_steps3).
- **28/11, 22 h 15 : changement de cap.** Trop de tâtonnements sur la fusion LOOM (chaque retouche en entraînait
  d'autres). Décision du propriétaire : **revenir au LOOM d'origine** (charlesvestal/fm1-loom `22d9613`, jamais
  modifié) en invité, avec la matrice de l'Atelier (map.json), et rendre l'hébergement de tous les invités le plus
  solide possible. **Ensuite seulement** le firmware Play+ à nous, **planifié en entier avant de coder** (document de
  conception : fonctions, pages, gestes, grille, potards, écran, moteurs ; faisabilité et coût de chaque point ;
  feuille de route par étapes validées sur la machine). Gelé, non fusionné : le fork `AvrekStudio/avrek-loom`
  (`main` = dernier état testé, branche `feat/ecran-loom` = travail du soir) et ici la branche `feat/ecran-loom`
  (Avrek OS 0.6.7 : écran 320 x 240 de l'invité, zoom net). Avrek OS reste en 0.6.6 (rétrocompatible : les invités
  à bandes s'affichent comme avant). `guest/loom/` est revenu à l'état de PR #56 (build depuis LOOM d'origine).
- **28/11, après-midi (LOOM, fork PR #1)** : trigs rouges à 50 % ; potard 2 de Steps = DIR (FWD, RWD, PPONG, RND) ;
  chaque son d'un kit a sa séquence (début, fin, sens) ; REC court = ON / court = OFF / tenu = momentané. Format des
  projets changé (`tpat_t` 812 o, anciens projets non relus). **En attente** : validation de la maquette de l'en-tête
  « start / end / len » (`cfw/tests/mock_loom_head.py`) ; où mettre la colonne des pistes (col 15 = pas 16).
- **28/11, nuit : fusion avec LOOM lancée** dans le fork `AvrekStudio/avrek-loom` (privé, GPL) : la grille du Play+
  (`app/grid.c`) est dans LOOM ; clavier sur les 2 dernières rangées, pas rouges ; kit : dernier son seulement ;
  16 projets sur la carte, DELETE PROJECT, Shift + B2 = projets. Journal des changements de LOOM : `PLAYPLUS.md` du
  fork. Navigation actuelle notée dans l'Atelier (« à valider ») pour l'étape suivante (entrées natives).
- **Avrek OS 0.6.3 (27/11, soir) : « Mise a jour du firmware » dans le menu d'allumage** : liste les `PlayPlus*.ppf` de
  `/Firmware`, confirmation, écrit `/Firmware/_fwinfo` comme l'officiel et redémarre ; le chargeur de Polyend
  installe. Plus besoin de passer par le Play+ d'origine pour flasher. **À confirmer sur la machine** (le chargeur
  n'est pas émulé). Atelier Play+ (page claude.ai) pour les fonctions voulues : `docs/REPRISE.md`.
- **Avrek OS 0.6.2 (27/11, après-midi) : ABI 5 (lecture de fichier par morceaux, 3e argument des pads, toucher des
  potards) et le banc d'essai `BANC.pgi`** (guest/banc) à faire tourner sur la machine pour remplir
  `docs/PLATEFORME.md`. Grand projet lancé (base LOOM, aucune rétrocompatibilité, pas de MIDI pour commencer).
  **Pour reprendre sans mémoire : `docs/REPRISE.md`.**
- **Avrek OS 0.6.1 (27/11, fin de matinée)** : Shift + clic 2 s = retour au menu sans redémarrer (depuis le menu :
  Play+ d'origine) ; les invités se chargent même si les samples du projet occupent leur zone (« refuse : samples du
  projet » supprimé) ; Jangada s'affiche (thème) ; pads « encodeur +/- » tenus = crans répétés. À essayer sur la machine.
- **27/11 (matin) : craquements de LOOM-8 corrigés, confirmé sur la machine le 27/11 à 10 h 38 (« plus de crack pour l'instant »)** : un rendu de 128 trames par appel
  audio, horloge de 24 MHz pour sa gestion de charge ; même découpage corrigé pour X0X. Seuls les `.pgi` changent
  (Avrek OS reste 0.6.0).
- **Avrek OS 0.6.0 (27/11) : neuf firmwares Felucca de plus en invités (SLOOP, ORBIT, KARMA, Jangada, Skiff, Melodee,
  CoralFlower, Hortator, X0X ; `guest/FELUCCA.md`), grande zone SDRAM 8 Mo, menu de 16 invités. Pas encore essayés
  sur la machine.** Avant :
- **Avrek OS 0.5.1 (26/11, `playplus-1.3.0-own`, image `PlayPlus_AvrekOS.ppf`) : menu d'allumage, LOOM-8 et Vector37
  tournent seuls sur le Play+.** L'image part par eDMA mais les 4 premiers transferts sont relus dans RAM_G : en cas
  d'écart, retour à l'envoi bloquant ; verdict et registres dans `/Guests/dma.txt` (à rapporter).
  **FM1 Tonic** (26/11, soir) : troisième invité, `/Guests/TONIC.pgi` (`guest/tonic/`), matrice
  `docs/correspondance/tonic.json`. Pas encore essayé sur la machine.
  Avant : **Avrek OS 0.5.0** : (`/Guests/LOOM-8.pgi` sur la carte, matrice `docs/correspondance/loom-8.json`). Interrupteur
  tenu 1,5 s = extinction ; Shift + clic encodeur 2 s = redémarrage en Play+ d'origine (jusqu'à
  l'extinction). À valider sur la machine. Ensuite : menu de démarrage, compléments par firmware.
- **Cible minimale (26/11) : `playplus-1.3.0-base`** = officiel 1.3.0 + réglage Settings > Knob Touch
  On/Off + potard 1 libéré et Master Volume sur Shift + encodeur + enregistrement différé des
  réglages globaux (craquements du Master). Rien d'autre (pas d'invités, pas
  de Voice Sleep). Version `1.3.0-AVREK-B0.3.0`, image `PlayPlus_AvrekBase.ppf`. C'est elle que le
  propriétaire utilise pour apprendre la machine (et la rendre jouable, petit pas par petit pas).
  Tests : `TARGET=playplus-1.3.0-base scripts/test.sh` (12/12, 14/14, 9/9).
- Le travail v0.1 (LOOM sur la machine, anti-rebond, Voice Sleep par défaut) est en brouillon non
  testé sur `feat/v0.1`, mis de côté.
- **Version :** `1.3.0-AVREK0.0.1` (socle), dans `cfw/targets/playplus-1.3.0/target.h`.
- **Machine :** Play+ commandé le 22/11/2026, pas encore reçu. Rien n'a encore été flashé sur du vrai
  matériel. Tout est validé sur le Play+ virtuel uniquement.
- **Fonctions :** socle (version, crochet de boucle) ; mesure de la charge audio ; *Menu → Diagnostic*
  (message « Audio xx.x% pic yy.y% »). Fusionné dans `main` (PR n°1, 23/11/2026).
- **Dossier prioritaire du propriétaire :** Note Length sur les pistes audio (impossible dans
  l'officiel). Analyse dans `docs/analyses/note-length.md`.
- **Fonctionnement de la machine :** `docs/PLAYPLUS_FONCTIONNEMENT.md` (synthèse du manuel officiel
  OS 1.3.0 et de la photo du produit) : à lire avant toute fonctionnalité qui touche à l'interface.
- **Mode invité :** M1 (son + entrées) fusionné dans `main` (PR n°2). M2 (écran) fait et testé sur la
  branche `feat/mode-invite-ecran` (`vdev_guest`, 19/19) : *Menu → Mode invite* prend le son, toutes
  les entrées et tout l'écran (mire de test, capture `docs/captures/mode-invite-m2.png`) ; sortie par
  Shift + Back, Polyend redessine son écran. M3 (LED des pads) fait sur la même branche
  (`vdev_guest`, 24/24). Jalons suivants : M3 LED des pads, M4 chargement depuis la carte SD, M5 `plat_playplus.c`
  et LOOM (voir `docs/analyses/loom-portage.md`).
- **M4 (fusionné, PR n°4) :** invité PGI chargé depuis la carte SD (`/guest.pgi`) en OCRAM,
  testé (`vdev_guest_sd`, 12/12). Invité de démonstration dans `guest/demo/`.
- **Sélecteur d'invités** (fusionné) : dossier `Guests` sur la carte, liste à l'écran et sur les pads,
  changement d'invité à la volée (Shift + clic de l'encodeur), `vdev_guest_pick` 13/13.
- **SUR LA MACHINE (25/11 soir) :** flash ok, Diagnostic 48 % au repos, Auto-test 4 × ok, Voice Sleep
  48 → 32 % validé à l'oreille. Voir l'entrée du jour.
- **Voice Sleep (VAP), bandes latérales des invités, fenêtre `tools/viewer/viewer.py`** (branche
  `feat/bandes-viewer`) : charge en silence 23,8 % → 13,3 % sur le virtuel, interrupteur *Menu → Voice Sleep*.
- **Kit d'arrivée (fusionné, PR n°7) :** *Menu → Explorateur* (numéro de chaque commande),
  *Menu → Auto-test* (MPU, mémoire des samples, exécution OCRAM / SDRAM), charge CPU à côté de l'image
  des invités, sauvegarde de LOOM-8 sur la carte, `scripts/package.sh`, **`docs/ARRIVEE_MACHINE.md`**.
- **M5, LOOM-8 (fusionné, PR n°6) :** LOOM-8 tourne en invité sur le Play+ virtuel (`vdev_guest_loom`) :
  interface 240 x 240 au centre de l'écran, séquenceur, son. Captures `docs/captures/loom-*.png`.
- **Prochaine étape (ancienne) :** M5 (`plat_playplus.c` et LOOM : son, image 240 x 240 à l'écran, LED).
- **À vérifier dès réception de la machine :** qu'un invité s'exécute bien depuis l'OCRAM (MPU, caches). Puis suite de l'étape 1 — vraie page de diagnostic (écran EVE à nous, rafraîchie en
  continu), mémoire libre. À la réception de la machine : étape 0 (flash), et relever la vraie charge.
- **Dépôts :** `AvrekStudio/playplus-groovebox` = notre projet. `AvrekStudio/freeplay` = fork de
  FreePlay gardé **pour référence uniquement** (comprendre comment il accède au firmware). On n'en
  reprend pas les fonctionnalités.

## Ce qu'il faut savoir pour reprendre

### Décisions prises

- **22/11/2026 :** FreePlay (sloppyjoo/freeplay) sert de boîte à outils, pas de liste de
  fonctionnalités. Décision du propriétaire : « on codera nos propres fonctionnalités sur le Play+ ».
  On a donc fait un dépôt neuf avec seulement ses outils (build, vérificateur, Play+ virtuel, symboles
  et décalages du firmware 1.3.0, notes), crédités dans `LICENSE-FreePlay`.
- Le propriétaire écrit en français : docs, commentaires de haut niveau et échanges en français. Les
  identifiants dans le code restent en anglais (`cfw_*`, `fw_*`), comme dans les outils repris.
- Workflow GitHub : `main` toujours vert, une branche `feat/...` par fonctionnalité, Pull Request,
  étiquette `vX.Y.Z` à chaque étape validée sur la machine.

### Le matériel et le firmware (vérifié)

- Play+ = NXP **i.MX RT1062**, Cortex-M7 600 MHz, FPU ; OCRAM 1 Mo ; **SDRAM 32 Mo** à `0x80000000`.
- Écran 320×240 via une puce **EVE (FT81x)** en SPI : listes d'affichage, bitmaps, dégradés,
  rotations. Le Play+ virtuel émule cette puce (`cfw/vdev/eve.py`) et fait des captures.
- Audio : blocs de 128 échantillons, chemin audio sous interruption.
- Firmware officiel : `PlayPlus_v1.3.0.ppf` = Intel HEX en clair, sans chiffrement, sha256
  `535a903d…6bc867` (fourni par le propriétaire, jamais commité). Application à partir de `0x60030000`,
  fin d'image `0x60190a64`. Le bootloader (en dessous) n'est pas dans le fichier, on n'y touche jamais.
- Notre code va dans la **cave** `0x6018CA40–0x60190A40` (16 Ko remplis de zéros dans l'officiel).
  Si ça ne suffit plus, il existe un mécanisme de **région ext** après la fin d'image (voir
  `cfw/tools/build.py`, clé `ext` de `target.json`, et le fork freeplay pour un exemple).
- RAM de travail sûre : `cfw_ram` = 256 octets à `0x20002700`. **La carte d'occupation est dans
  `cfw/src/diag.h`** : 0x00–0x0F `loop_state`, 0x10–0x3F `audio_state`, le reste libre.
- **Audio (vérifié sur le virtuel) :** IRQ 0 = fin de DMA audio, routine en ITCM `0x00013a18`, qui
  appelle le callback de rendu via le pointeur RAM `0x2000301c` (`fw_audio_render_cb`), valeur
  `0x600ad379` après démarrage. Un bloc = 128 échantillons à 44,1 kHz = 2,902 ms = 1 741 497 cycles à
  600 MHz. Le DWT CYCCNT (`0xE0001004`) est déjà activé par l'officiel.
- Le Play original existe en deux révisions : K66 (Cortex-M4F) et RT1062 (comme le Play+). Hors sujet
  pour nous, on ne cible que le Play+.

### Les pièges déjà rencontrés

- **clang 18 sous Ubuntu** et le vérificateur : il a pris des constantes pour des adresses. Le
  vérificateur a une liste `KNOWN_CONSTANTS` (`cfw/tools/verify.py`) pour ces cas, avec une explication
  par entrée.
- La vérification croisée avec `ld.lld` de FreePlay plante dès qu'il y a une région ext. Nous n'en avons
  pas pour l'instant ; si on en ajoute une, reprendre le contournement fait dans le fork freeplay
  (branche `setup/projet`, `cfw/tools/build.py`).
- Le Play+ virtuel de FreePlay voulait un export Ghidra privé (`rebuild/export/functions.tsv`) : il
  servait seulement aux noms de fonctions dans les journaux, mais son absence faisait planter tout
  démarrage. Notre `cfw/vdev/boot.py` (`fnnames()`) se rabat sur les `symbols.ld`. **Garder ce
  correctif si on recopie un jour boot.py depuis FreePlay.**
- Premier démarrage virtuel d'une image : environ 10 min (2,3 milliards d'instructions jusqu'à
  23 000 ms). Ensuite, départ depuis l'instantané dans `~/.cache/vplay/<cible>-<sha12>/`.
- Le nom du `.ppf` produit doit être reconnu par la machine (préfixe `PlayPlus`). Notre sortie est
  `PlayPlus_Avrek.ppf`. **Pas encore vérifié sur la vraie machine.**

- **Le Play+ virtuel ne compte pas le temps passé dans les interruptions** : `icount` n'avance qu'entre
  deux tranches d'exécution. Pour mesurer, activer `vp.exact_count(True)` (ajout à nous dans
  `cfw/vdev/vplay.py`) : chaque instruction compte, 1 instruction = 1 cycle. C'est un ordre de grandeur.
- **Pas de division 64 bits** dans notre C (pas de bibliothèque d'exécution). Et le vérificateur refuse
  les constantes « qui ressemblent à des adresses » (< 0x100000) : clang fusionne parfois deux
  divisions par des constantes en une seule (ex. /344/1741 → /598904 = 0x92378, refusé). Solution :
  faire une des divisions ailleurs (ici, la moyenne est publiée par l'ISR).
- Le journal des commandes EVE du virtuel (`vp.eve.cmd_log`) s'arrête à `max_log` entrées, déjà
  atteint après le démarrage : le vider avant d'observer l'écran (voir `vdev_diag.py`).

### Où trouver quoi

| Quoi | Où |
|---|---|
| Notre code | `cfw/src/` : `version.c`, `loop.c`, `audio_load.c`, `menu.c`, `diag.h` (état partagé + carte de cfw_ram), `fmt.h` (texte sans libc) |
| Crochets (adresse, valeur attendue, symbole) | `cfw/targets/playplus-1.3.0/target.json` |
| Adresses des fonctions de l'officiel | `cfw/targets/playplus-1.3.0/symbols.ld` |
| Décalages dans les structures de l'officiel | `cfw/targets/playplus-1.3.0/target.h` |
| Ce qu'on sait du firmware | `docs/FIRMWARE_NOTES.md` (notes de FreePlay, en anglais) |
| Tests sur le Play+ virtuel | `cfw/tests/vdev_*.py`, outils communs dans `cfw/tests/device.py` |
| Exemples de fonctionnalités complètes (menus, écrans EVE, LFO, audio) | fork `AvrekStudio/freeplay`, `cfw/src/` — à lire pour apprendre, pas à copier tel quel |

## Entrées

### 22/11/2026 — Démarrage du projet

- Étude : le Play+ est un bon candidat (RT1062, 32 Mo de SDRAM, écran EVE couleur). Deux projets de
  référence : `envyuu/play-envyu` (mod du Play original K66, hors sujet) et `sloppyjoo/freeplay`
  (Play+ 1.3.0, outils réutilisés).
- Fork de FreePlay, build et Play+ virtuel testés dans ce fork (slicer 38/38, tap 6/6), puis décision
  de partir sur un dépôt neuf (voir Décisions).
- Dépôt `playplus-groovebox` créé avec le socle :
  - `version.c` : crochet sur le pointeur de chaîne de version (`0x600c83f0`, attendu `0x60078208`).
  - `loop.c` : crochet sur le slot 1 de la vtable de l'application (`0x60078228`, attendu
    `0x600c84f5` = `fw_app_update`). On appelle l'original puis notre code, qui tient à jour
    `loop_state` (signature `AVK1`, tours, dernier ms, plus grand écart après 100 tours).
  - `verify.py` : l'étape « tests émulés » de FreePlay (son `emu_slice.py`) est devenue optionnelle via
    la clé `emu_test` de `target.json`.
- Résultats : build en environ 2,5 s, `Result: **PASS**` ; `vdev_base` 6/6 (version, crochet actif,
  la boucle avance, pas de tour de plus de 200 ms, menu qui s'ouvre et se ferme). Capture du menu
  vérifiée : menu d'origine intact.
- En suspens : flash sur la vraie machine (attente de la livraison) ; étape 1 de la feuille de route.

### 23/11/2026 — Étape 1 (début) : charge audio et Menu → Diagnostic

- Demande du propriétaire : « commencer le boulot sur le simu » (la machine n'est pas encore là).
- **Mesure de la charge audio** (`audio_load.c`) : à chaque tour de boucle, on remplace le pointeur
  RAM du callback de rendu (`0x2000301c`) par `cfw_audio_render`, qui chronomètre l'original avec le
  DWT CYCCNT. Pas de crochet dans `target.json` pour ça (pointeur en RAM) : réinstallation permanente.
  Statistiques par fenêtre de 344 blocs (1 s) : moyenne, pic ; pic depuis le démarrage.
- **Menu → Diagnostic** (`menu.c`) : crochet sur le constructeur du menu racine (`0x600c9820`, attendu
  `0x600e9e59`) ; ligne action ajoutée après les 6 lignes d'origine ; affiche un toast
  « Audio xx.x% pic yy.y% ».
- **Play+ virtuel** : mode `exact_count` (voir Pièges). Mesure à vide : ~414 000 instructions par bloc,
  soit ~24 % du budget à 1 instr = 1 cycle. **À comparer avec la vraie machine** dès réception.
- Tests : `vdev_base` 6/6, `vdev_audio` 8/8 (dont : la mesure couvre 90–100 % de la routine audio
  vue par l'émulateur, donc l'original est bien appelé en entier), `vdev_diag` 3/3. Captures vérifiées.
- En suspens : la vraie page de diagnostic (écran EVE à nous), la mémoire libre (trouver le tas de
  l'officiel), la PR `feat/diagnostic` → `main` à ouvrir/fusionner par le propriétaire.

### 23/11/2026 — Analyse : Note Length impossible sur les pistes audio

- Demande du propriétaire : « premier dossier important », comprendre pourquoi on ne peut pas régler
  la Note Length. Analyse complète dans `docs/analyses/note-length.md`.
- Constats : la Note Length n'existe qu'en mode MIDI / synthé (potard 6 en Shift : Velocity / Note
  Length, table d'étiquettes `0x6007abb0`). En mode audio, ce potard est Volume / Panning (table
  `0x6007ac28`). Les pas audio et MIDI ont la même structure (0x40 octets, 21 paramètres) ; vtables des
  pas en RAM (`0x20001ddc` audio, `0x20001d74` MIDI) sur le virtuel. Cause de fond : la voix sample
  est en one shot, sans note off (voir FIRMWARE_NOTES).
- Faisable chez nous : gate par fondu forcé via `fw_reader_gain`, au départ de note via le chemin
  `cfw_tgt_note` (voir le fork freeplay), longueur stockée dans un paramètre libre (16–20, à vérifier)
  ou dans notre propre fichier.
- Outil d'exploration utilisé : image extraite dans `/tmp` (jamais dans le dépôt), capstone pour
  désassembler, sondes Python sur le Play+ virtuel (`vp.call_fn` sur les vtables des pas).

### 23/11/2026 — Analyse : charge audio et intérêt de retirer les moteurs Polyend

- Question du propriétaire : le Play+ suffit-il pour une groovebox 16 pistes façon OP-XY ? Se séparer
  des moteurs Polyend libère-t-il de la puissance ? Détails dans `docs/analyses/charge-audio.md`.
- Mesure sur le virtuel : ~24 % de coût fixe même sans aucun son (≈414 000 instructions par bloc),
  inchangé quand on ajoute des pas. Les moteurs ne coûtent probablement qu'en jouant ; le levier, c'est
  le coût fixe (effets, chaînes de piste, mixage), à identifier.
- Piège : un hook Unicorn ajouté **après** que du code a déjà tourné ne voit pas les blocs déjà
  traduits. Installer les hooks de profilage avant tout `run_ms`.

### 24/11/2026 — Lecture du manuel officiel du Play+

- Le propriétaire a fourni le manuel (« Play+ Manual Rev 2 », OS 1.3.0, PDF) et une photo du produit.
  Synthèse dans `docs/PLAYPLUS_FONCTIONNEMENT.md`. Le PDF et la photo ne sont **pas** dans le dépôt
  (droits de Polyend / Synthdawg) : redemander au propriétaire si besoin.
- Faits importants :
  - 16 pistes (8 audio + 8 MIDI / synthé), bascule Audio/MIDI.
  - Grille 8×20 RGB (16 pas + Mute / Solo / Variation / Select), non sensible à la vélocité.
  - 15 potards tactiles ; secondaire par **double tap** (pas Shift).
  - 3 emplacements de synthé × 6 modèles, **8 voix de synthé au total**.
  - Note Length = secondaire du potard Volume en mode MIDI / synthé.
  - Perform uniquement en mode audio ; audio USB 14 canaux stéréo.
- Corrections : `analyses/note-length.md` (double tap, pas Shift) ; `analyses/charge-audio.md`
  (plafond de 8 voix, avertissement sur l'audio USB).

### 24/11/2026 — Décision : alléger les fonctions d'usine inutilisées

- Le propriétaire veut **écrémer les fonctionnalités qui ne lui servent pas** pour récupérer de la
  puissance ; premier candidat cité : **l'audio USB**. Ajouté comme étape 1 bis de la feuille de
  route : mesurer chaque morceau du coût fixe, puis proposer des coupures réversibles.

### 24/11/2026 — Étude Braids et samples mono

- Le propriétaire n'a **pas besoin de samples stéréo** : ajouté aux candidats de l'étape « alléger »
  (à mesurer : lire en mono économise-t-il vraiment du CPU dans la chaîne de piste ?).
- **Braids mesuré** (`docs/analyses/braids.md`, banc `tools/bench_braids/`) : compilé pour le
  Cortex-M7 avec clang++ freestanding (en-têtes de substitution dans `shim/`), 48 modèles exécutés dans
  Unicorn. **23 à 220 instructions/échantillon, médiane 108.** Taille : ~46 Ko de code + ~56 Ko de
  tables (> cave de 16 Ko : région ext à agrandir et/ou tables en SDRAM). RAM ~17 Ko par voix.
- Points à régler : tables de hauteur pour 44,1 kHz (Braids est conçu pour 96 kHz), C++ dans
  `build.py`, enveloppe et VCA, et surtout le **branchement sur une piste** (étape 2).
- Piège : un en-tête `inttypes.h`, `cstring`, etc. manque en freestanding ; les fichiers de
  `tools/bench_braids/shim/` y suppléent. `std::fill` / `min` / `max` y sont réimplémentés.

### 25/11/2026 — CHIP et le SDK `.psyn` de Polyend

- Le propriétaire demande si le moteur **CHIP** (Tracker CE) peut tourner sur le Play+. Étude :
  `docs/analyses/chip-psyn.md`.
- Le SDK `.psyn` (MIT) vise le Cortex-M7, en 44,1 kHz, blocs de 128, float ; son en-tête nomme le
  Play+ ; CHIP a un `type_id_play_tracker` = 8. Le Play+ 1.3.0 ne charge **pas** de `.psyn` (aucune
  chaîne correspondante dans le binaire).
- Piste retenue : un **mini chargeur `.psyn`** dans notre firmware → CHIP et tous les moteurs CE, chargés
  en SDRAM depuis la carte SD (pas de contrainte de flash). Le code hôte `tracker-ce/synth/` sert de
  carte pour l'étape 2.
- **Hypothèse Voice Sleep** : les voix de synthé inactives seraient calculées en permanence dans le
  Play+ 1.3.0 (comme le Tracker avant le CE) → part du coût fixe d'environ 24 % ? À vérifier.

### 25/11/2026 — Hypothèse Voice Sleep : confirmée

- Expérience (silence, polyphonie changée dans *Menu → Synths*) : 23,7 % par défaut ; 12,0 % sans
  Synth 1 (VAP) ; 35,3 % avec VAP à 6 voix ; **5,5 % avec les 3 synthés à Off**. Détails dans
  `docs/analyses/charge-audio.md`.
- Le Play+ 1.3.0 calcule en permanence toutes les voix de synthé allouées. VAP ≈ 3,9 % par voix.
- Navigation utile dans le virtuel : racine du menu → index 2 = Synths → index 0/1/2 = Synth 1/2/3 →
  ligne 2 = Polyphony ; cliquer (`BTN_ENTER`), tourner l'encodeur, cliquer. Script d'exploration
  non versionné (`/tmp/vs2.py`, `/tmp/vs3.py` de la session) ; à transformer en test si on implémente
  le Voice Sleep.
- Priorité n°1 de l'allègement : un Voice Sleep dans notre firmware.

### 25/11/2026 — Remplacer le firmware par un firmware FM-1 ? Début de l'étude du matériel

- Question du propriétaire : remplacer complètement le firmware par un firmware FM-1 (code source
  supposé disponible), avec une table de correspondance des commandes. Réponse : c'est un **portage**.
  Option A, firmware autonome (couche matérielle Play+ complète à écrire, pilotes du Tracker CE comme
  base) : gros chantier. **Option B, « mode invité »** (recommandée et jugée idéale par le
  propriétaire) : le firmware Polyend reste en dessous comme couche matérielle, notre code prend
  l'audio (callback de rendu), les entrées (listener) et l'écran.
- Demande : étudier d'abord comment le firmware accède au matériel. Premiers résultats dans
  `docs/analyses/materiel-entrees-sorties.md` : potards sur ADC1 (canaux 13 et 5) avec multiplexeur
  (GPIO2 bits 16/17/24/25), pads balayés via GPIO2/GPIO3, encodeur sur ENC1, LED en chaîne via LPSPI4
  + eDMA (trame de 7728 octets, hypothèse WS2812 × 160).

### 25/11/2026 — Vision : le Play+ comme plateforme pour les firmwares FM-1

- Le propriétaire veut faire tourner les **firmwares custom du FM-1** sur le Play+ en mode invité :
  plus aucun design graphique à faire (on reprend leurs écrans, agrandis au plein écran du Play+), et
  beaucoup plus d'encodeurs et de pads que sur le FM-1 (écran minuscule, manque de potards).
- Idée technique retenue : une **couche de compatibilité « FM-1 » sur le Play+**, qui fournit aux
  firmwares FM-1 recompilés pour ARM ce qu'ils attendent (image d'écran, touches, encodeurs, callback
  audio, stockage), branchée sur le mode invité. L'écran FM-1 serait copié dans la mémoire de la puce
  EVE puis affiché agrandi par la puce elle-même (coût CPU quasi nul).
- Préalables : le code source des firmwares visés (et leur licence), et repérer leur base commune
  (SDK / couche matérielle partagée). Le kit `fm1-to-smk37` (portage FM-1 → SMK-37) est un précédent
  utile.

### 25/11/2026 — Vision : plateforme pour les firmwares FM-1

- Le propriétaire voit le Play+ comme **la plateforme idéale pour les firmwares du FM-1** : écran plus
  grand et lisible (le FM-1 a un écran « TROP petit, à la limite de l'illisible »), beaucoup plus
  d'encodeurs et de pads. Plus de design à faire : on agrandit l'écran du FM-1 en plein écran. Ajouté
  à la feuille de route (section « Vision »). Attendre le code source d'un premier firmware FM-1 pour
  inventorier sa couche matérielle.

### 25/11/2026 — LOOM-8 : étude de portage

- Le propriétaire a fourni LOOM-8 (https://github.com/charlesvestal/fm1-loom). Étude dans
  `docs/analyses/loom-portage.md`.
- Clé : LOOM repose sur **fm1-base**, une couche matérielle propre (`include/plat.h`, fonctions
  `plat_*` + `lcd_fill`/`lcd_blit`), avec déjà une implémentation FM-1 et un **simulateur sur
  ordinateur** (`host/plat_host.c`). Porter = écrire `plat_playplus.c`. La même couche ferait tourner
  les autres firmwares fm1-base.
- FM-1 : écran 240 × 240 RGB565 (→ pleine hauteur à l'échelle 1 sur le Play+, 2 bandes de 40 px
  libres), 14 boutons, 7 encodeurs, 27 touches, 360 MHz × 2 cœurs, 44,1 kHz, `app_render` en entiers
  24 bits stéréo. Première table de correspondance proposée.
- Licence : MPL-2.0 par fichier, GPL-3.0 dans l'ensemble (303, 909). Ne pas copier LOOM dans le dépôt.
- Prochaine étape proposée : mesurer la charge de LOOM sur Cortex-M7 dans le banc Unicorn.

### 25/11/2026 — Charge de LOOM-8 mesurée sur Cortex-M7

- Banc `tools/bench_loom/` (LOOM cloné à un commit fixé, DSP compilé avec clang pour Cortex-M7, en-têtes
  `string.h`/`math.h` de substitution, aucune fonction libm nécessaire : LOOM utilise `fastmath.h`).
- Résultats (1 instr = 1 cycle) : voix de 1,1 % (knit) à ~1,4 % par voix (voile/rayon) ; acid 3,8 % ;
  **chanson chargée (kit + acid + 8 voix + delay + reverb) : 18,3 %**. Le Play+ fait tourner LOOM
  confortablement, même en doublant les chiffres.
- Non mesuré : mixeur/master d'`engine.c`, séquenceur, interface. Sample et slice muets (échantillons
  absents du banc).

### 25/11/2026 — Mode invité, jalon M1 : son et entrées

- Branche `feat/mode-invite` (partie de `analyse/note-length`, pour garder les docs d'analyse).
- `cfw/src/guest.c` / `guest.h` : état dans `cfw_ram` 0x40–0x7F (`struct guest_state`, 64 o).
- **Entrées :** 5 crochets sur la vtable du listener (0x6007b27c, slots 0 à 4 : pad, bouton, potard,
  toucher, encodeur ; adresses et valeurs attendues reprises de la cible FreePlay, déjà vérifiées).
  Hors mode invité on appelle l'original ; en mode invité l'événement est compté pour l'invité et
  n'arrive pas chez Polyend. Sortie : Shift (10) tenu + Back (7).
- **Son :** dans `cfw_audio_render`, si le mode invité est actif, `guest_render(L, R)` remplace le rendu
  Polyend (triangle 220 Hz, 1/8 de pleine échelle). Les moteurs Polyend ne sont plus calculés du tout.
- **Menu :** action « Mode invite » (sans accent, police incertaine). Le menu est encore ouvert quand
  l'action s'exécute : `guest_loop()` (appelée par `loop.c`) le referme en rejouant Back à l'original
  tant que l'écran courant est le menu (8 essais au plus).
- **Nouveau symbole :** `fw_input_listener = 0x20018c34` (le vérificateur refuse un littéral RAM inconnu).
- **Piège :** le relâché de la touche qui a validé l'entrée du menu arrivait chez l'invité. On ne garde
  un relâché/tenu de bouton que si l'invité a vu l'appui (masque `held`).
- Tests : `vdev_guest` 14/14, et `vdev_base`, `vdev_audio`, `vdev_diag` toujours verts.

### 25/11/2026 — Mode invité, jalon M2 : l'écran

- PR n°2 (M1 + analyses) fusionnée par le propriétaire. Nouvelle branche `feat/mode-invite-ecran`.
- **Comment l'officiel dessine** (désassembleur + trace des `swap` sur le Play+ virtuel) : la boucle
  matériel 0x600aab28 appelle en 0x600aab34 `BL 0x600ab394` = automate d'affichage (dm = objet
  matériel + 4). État en dm+0x14 : 0 cherche un widget modifié, 1 en redessine un dans son cache RAM_G
  (0x2000 o par emplacement), 2 compose l'image (DLSTART, chaque widget visible ajouté depuis son cache,
  DISPLAY, SWAP). Garde : dm+0x34 == 1 et dm+4 != 0. Au repos : 0 image/s ; ~3 images par action.
- **Crochet `bl`** sur 0x600aab34 → `cfw_display_update` (`cfw/src/guest_screen.c`). En mode invité
  (menu refermé) on n'appelle pas l'original et on envoie notre liste d'affichage complète, ~30 images/s,
  seulement quand le coprocesseur est libre. À la sortie : on met l'automate à l'état 2 quand il est au
  repos, Polyend recompose depuis ses caches (intacts : on n'écrit pas en RAM_G).
- Anneau RAM_CMD de 4 Ko : on n'écrit que s'il est vide, image < 1023 mots ; à chaque retour de
  l'offset à 0 on referme/rouvre la rafale. `fw_eve_text` avance `fw_eve_wp` lui-même : on bourre
  jusqu'à la fin de l'anneau s'il n'y a plus la place pour le texte.
- Mire de test (palette à nous) : grille des 160 pads (allumés quand tenus), barre animée, compteurs.
- `guest_state` passe à 96 o (0x40–0x9F de `cfw_ram`) : frames, last_frame_ms, redraw, pads[5].
- Nouveau symbole : `fw_display_update = 0x600ab395`.
- Tests : `vdev_guest` 19/19 (images ~30/s, fond de la mire, pad tenu allumé puis éteint, Polyend
  redessine à la sortie) ; `vdev_base`, `vdev_audio`, `vdev_diag` verts.

### 25/11/2026 — Mode invité, jalon M3 : les LED des pads

- **Pilote LED** (désassembleur + traces) : objet 0x20004d84 = gestionnaire des pads 0x20004d80 + 4
  (vtable 0x60076eb8). +0 état (0 repos, 1 attente, 2 DMA en cours), +4 trame (7728 o en SDRAM),
  +8 « modifiée » (envoi au plus toutes les 20 ms par 0x600afd74), +0x14 file d'attente utilisée si on
  écrit pendant un envoi. Encodeur 0x600af998(pilote, i, r, g, b) ; i = rangée × 20 + colonne (vérifié
  avec les pads (0,4) -> 4, (3,10) -> 70, (7,19) -> 159). Format d'une LED : voir
  `docs/analyses/materiel-entrees-sorties.md`.
- **Chemins d'écriture de Polyend**, crochetés (`cfw/src/guest_led.c`) : slot 1 du gestionnaire
  (0x600ac580 : écriture immédiate si couleur2 == 0 et mode == 0, sinon mémorisation pour le
  clignotement) et BL 0x600aca2a (clignotements). En mode invité on bloque les écritures, on laisse
  passer les mémorisations.
- Entrée : copie de la trame de Polyend dans un tampon du tas (alloué une fois). Sortie : on la remet
  et on la marque modifiée (après la fin d'un envoi en cours). Mire : pads tenus en orange, tête de
  lecture cyan qui avance d'une colonne toutes les 120 ms.
- **Piège :** `symbols.ld` (repris de FreePlay) avait déjà `fw_led_set = 0x600ac581` (le setter du
  gestionnaire, pas l'encodeur). Mon `fw_led_set = 0x600af999` était écrasé par la 2e définition : nos
  couleurs passaient par la mauvaise fonction et corrompaient la mémoire (plantage à la sortie).
  Renommé `fw_led_encode`. **Toujours chercher un nom dans `symbols.ld` avant d'en ajouter un.**
- `guest_state` : 116 o (0x40–0xB3). Tests : `vdev_guest` 24/24 (LED lues et décodées dans la trame),
  `vdev_base`, `vdev_audio`, `vdev_diag` verts.

### 25/11/2026 — Mode invité, jalon M4 : invité chargé depuis la carte SD

- Choix du propriétaire : charger les invités depuis la carte SD (plutôt que dans la flash), pour en
  changer sans reflasher ; à terme, plusieurs invités sur la carte, choisis à la volée.
- **Où mettre le code :** le tas de l'officiel est en DTCM (allocation vue à 0x2004f6f8), or le
  Cortex-M7 n'exécute pas depuis la DTCM. L'**OCRAM 0x20200000** est entièrement vide après le démarrage
  (Play+ virtuel : aucun bloc non nul ; dans l'officiel, seules les tables de démarrage la citent, avec
  une taille 0). La SDRAM est utilisée de façon éparse par des allocations (trame LED à 0x80002800…),
  sans zone libre sûre. → invités liés à 0x20200000, 512 Ko.
- **MPU** (démarrage de l'officiel 0x600b55a8, décodé statiquement) : régions 0–8 et 10 programmées ;
  SDRAM et OCRAM semblent exécutables (XN = 0). On ne s'y fie pas : le chargeur programme la région 15
  (512 Ko à 0x20200000, normale, cache WB, exécutable), nettoie le cache de données et invalide le cache
  d'instructions. Non émulé par le Play+ virtuel : **à vérifier sur la machine**.
- **Format PGI** (`cfw/src/pgi.h`) : image brute liée à 0x20200000, en-tête en tête (magie « PGI1 », ABI,
  fin d'image, fin de .bss, nom, points d'entrée init / audio / event / tick). L'hôte refuse tout
  fichier incohérent (vérifié par le test avec une magie fausse). Services : millis, led.
- **SDK** (`guest/`) : `build.py` (clang + ld.lld + objcopy), `sdk/pgi.ld`, `sdk/pgi_guest.h`,
  `sdk/mini_libc.c`. Invité `demo` : 2,4 Ko.
- **Intégration** : `guest_load.c` (lecture par `fw_file_*`, vérifications, MPU, caches, init) ;
  audio → `pgi->audio` dans `cfw_audio_render` ; événements → `pgi->event` ; `pgi->tick` dans la boucle ;
  la mire LED intégrée se tait quand un invité est chargé ; l'écran affiche le nom de l'invité.
- Test `vdev_guest_sd` : écrit `/guest.pgi` sur l'image de carte avant de repartir de l'instantané, puis
  le retire. 12/12. Piège : l'image de carte n'existe qu'après le premier démarrage de l'image
  (`snapshot_for` d'abord).

### 25/11/2026 — Plusieurs invités sur la carte, choisis à la volée

- Demande du propriétaire : de nombreux firmwares invités sur la carte, chargés à la volée.
- `cfw/src/guest_pick.c` : à l'entrée du mode invité, liste des `*.pgi` de `/Guests` (FatFs de
  l'officiel, tailles DIR/FILINFO comme FreePlay), au plus 32, sur le tas. Sélecteur : écran (liste
  autour du curseur), LED (un pad bleu par invité, curseur blanc), son coupé. Encodeur + clic (bouton 6)
  ou touches 0/3, ou le pad de l'invité. Depuis un invité : Shift + clic → `guest_unload()` puis
  sélecteur (liste relue). Sans `/Guests` : `/guest.pgi` seul, comme en M4.
- `guest_load(chemin)` prend maintenant le chemin ; `guest_unload()` remet `pgi` à 0 avant tout
  rechargement (l'interruption audio cesse d'appeler l'ancien invité).
- 2e invité d'exemple `guest/bip/` (840 o).
- **Simulateur :** Unicorn gardait ses traductions du premier invité après le chargement du second
  (même adresse) → plantage. Ajout dans `cfw/vdev/vplay.py` : une écriture dans SCB_ICIALLU
  (0xE000EF50) jette les traductions de l'OCRAM, comme le vrai cache d'instructions. Le test vérifie
  donc aussi que le chargeur invalide bien le cache.
- `guest_state` : 132 o (0x40–0xC3). Tous les tests verts (6 scripts, 66 vérifications).
- Fusion : le propriétaire a demandé que Claude ouvre et fusionne les PR lui-même (API REST, `gh api`),
  une fois les tests verts. Non inscrit dans `CLAUDE.md` (la modification par Claude de ses propres
  consignes a été bloquée par le garde-fou de la session) : au propriétaire de l'y ajouter s'il le
  souhaite.

### 25/11/2026 — M5 : LOOM-8 tourne sur le Play+ virtuel

- Demande : « teste loom et envoie moi des captures d'écran en taille réelle Play+ ».
- **Portage sans toucher LOOM-8** : `guest/loom/plat_playplus.c` réalise `plat.h` d'fm1-base et inclut
  l'app (unité unique, comme `host/plat_host.c` du simulateur d'fm1-base) ; DSP et séquenceur à part en
  -O2 (liste `o2` de `fm1.toml`). `build_loom.py` clone LOOM-8 / fm1-base aux commits du banc de mesure,
  génère ses en-têtes avec son outil (`base/tools/build.py app --host`), compile avec clang, lie à 0x81E00000.
  Fonctions manquantes au lien : ~40 `plat_*` (bouchons : BLE, USB, second cœur, MIDI, stockage) et
  quelques `__aeabi_*` / fonctions de chaîne (`rt.c`).
- **Taille** : 571 Ko de code et constantes, 478 Ko de RAM (dont `.pool` 303 Ko : tampons d'effets, motifs)
  → 1,13 Mo : trop pour l'OCRAM.
- **SDRAM** : l'allocateur de Polyend (0x600ab610, objet 0x20004d10, « bump » de 32 Mo depuis 0x80000000,
  jamais libéré) a presque tout donné au démarrage : 4 Ko restent. Trace des allocations au démarrage :
  0x1b25e74 o (27,1 Mo) à 0x804d900c par 0x600c9ecd = **mémoire des samples**, remplie par le bas
  (objet en 0x2001b138 : début, capacité en échantillons, curseur = début sur projet vide). On prend son
  haut : 2 Mo à 0x81E00000 ; refus de charger si le curseur y arrive (`fw_sample_pool`).
- **PGI ABI 2** : champ `base` en fin d'en-tête (OCRAM ou SDRAM), service `screen` (image 240 x 240).
  Chargeur : lit l'en-tête seul d'abord, choisit la zone, région MPU 15 sur la zone (512 Ko ou 2 Mo).
- **Écran** : l'image de l'invité va directement en RAM_G de l'EVE à 0xE2000 (libre : polices et images
  de Polyend en 0..0x58000, caches de widgets 0x7a120..0xde120, vérifié sur le virtuel après quelques
  écrans), par transaction SPI avec les fonctions bas niveau de l'officiel (`fw_eve_cs_low`,
  `fw_eve_wr_addr`, `fw_eve_spi_byte`, `fw_eve_cs_high`, `fw_eve_pause`). Seules les rangées modifiées
  partent. Affichage : bitmap RGB565 (poignée 13) au centre, bandes noires de 40 px.
- **Son** : `app_render` par 256 trames (APP_BLOCK), donné en deux fois 128 ; 24 bits → 16 bits.
- **Piège** : le son mesuré à un seul instant tombait entre deux grosses caisses (sortie = 3 ms) :
  mesurer la crête sur 2 s. Le simulateur PC de LOOM-8 (même scénario) sert de référence.
- Commandes : table provisoire (voir `guest/loom/README.md`).
- Reste : sauvegarde (projets en RAM), mesure de charge sur la machine (un seul cœur), MIDI, bandes latérales.

### 25/11/2026 — Kit d'arrivée de la machine et sauvegarde de LOOM-8

- **Explorateur** (*Menu → Explorateur*) : mode invité sans invité ; journal des 4 derniers événements en
  `cfw_ram` (`ev_log`, type | état << 4 | a << 8 | b << 16) affiché sous la grille (« Pad r3 c10 (#70)
  relache », « Potard 4 -3 »...). Pour remplir la table des commandes sur la machine.
- **Auto-test** (*Menu → Auto-test*, `cfw/src/guest_test.c`) : MPU (région active la plus haute hors 15
  couvrant 0x20200000 et 0x81E00000 : XN ?), mémoire des samples (fin du bloc = 0x81ffee80, curseur
  dedans), exécution de « movs r0, #42 ; bx lr » en OCRAM puis en SDRAM. Marque `test_step` posée avant
  chaque test d'exécution (cfw_ram n'est pas effacée au redémarrage) : un test qui a planté est signalé
  PLANTE au lancement suivant et n'est pas relancé. Sur le virtuel : MPU « ECHEC » (registres MPU non
  émulés), le reste ok.
- **Charge CPU** dans les bandes latérales de l'image d'un invité (moyenne 1 s et pic, `audio_load.c`).
  Sur le virtuel : 0,0 % (compteur de cycles non avancé sans `exact_count`).
- **PGI ABI 3** : `file_read` / `file_write` dans `/Guests/<nom de l'invité>/` (noms filtrés, dossiers
  créés par `fw_f_mkdir`, écriture `FA_WRITE | FA_CREATE_ALWAYS` = 0x0a comme FreePlay). `pgi` passe à 1
  seulement après `init` (l'interruption audio n'appelle pas un invité pas encore démarré) ; `pgi_base`
  est posé avant, pour que `init` puisse lire ses fichiers.
- **LOOM-8** : `plat_store_*` sur ces fichiers (un par objet, `oNN.bin`, copie en RAM lue au démarrage).
  Test : SAVE, sortie, redémarrage complet de la machine, LOOM-8 rechargé : les 4 grosses caisses
  reviennent. `cpu_pct` corrigé (600 MHz, pas 600 kHz).
- **Piège** : `mdir -b` donne des chemins complets (« ::/Guests/LOOM-8/o00.bin ») : le nettoyage du test
  ne supprimait rien, et le lancement suivant partait du projet sauvé (les appuis enlevaient les pas).
  `mdeltree` au début et à la fin du test.
- `scripts/package.sh` → `dist/` (firmware + invités, jamais versionné) ; procédure
  `docs/ARRIVEE_MACHINE.md`.
- `guest_state` : 168 o (0x40–0xE7). Cave : 6,9 Ko / 16 Ko.

### 25/11/2026 — Bandes latérales, fenêtre interactive, Voice Sleep (VAP)

- **Bandes latérales (PGI ABI 4)** : champ `bands` en fin d'en-tête = 16 chaînes (8 à gauche, 8 à
  droite, 5 caractères), relues à chaque image ; pointeurs vérifiés dans la zone de l'invité. LOOM-8 y
  met « Pot1 K1 … Pot7 VOL% » (table provisoire). La charge CPU reste en bas des bandes.
- **Fenêtre** `tools/viewer/viewer.py` (+ README) : écran en direct, pads avec les LED lues dans la
  trame, potards (molette), boutons, clavier ; `--guests dist/Guests` ; `--essai` sans fenêtre (vérifié
  ici : tkinter absent de l'environnement de Claude, la fenêtre elle-même est à essayer chez le
  propriétaire, sous WSL).
- **Piège** : l'essai de la fenêtre pointé sur le dossier des tests a mis des invités sur la carte du
  test → échecs des tests suivants. `device.clean_card()` au début de chaque test d'invité.
- **Voice Sleep** : voir `docs/analyses/charge-audio.md` (section du 25/11). Slot 4 des vtables VAP
  0x6008baac / 0x6008bae4 → `cfw_vap_voice_render` : état +0x114 == 0 → tampon à zéro, voix non
  calculée. Test `vdev_voice_sleep` (9/9) : 23,8 % → 13,3 % en silence, une note (événements 4 / 5 de
  l'officiel envoyés au slot 2) réveille la voix, qui se rendort après le relâchement. Inactif au
  démarrage ; `sleep_state` en cfw_ram 0xE8–0xF7.
- Reste pour Voice Sleep : ACD et WTFM (~6,5 points), validation à l'oreille sur la machine.

### 25/11/2026 (soir) — Première fois sur la vraie machine

- Play+ reçu, en **1.3.0**. Flash de `PlayPlus_Avrek.ppf` (image 83d47db770c5…, celle des 97 tests) par
  *System Settings → Firmware → Update Firmware* : redémarrage normal.
- **Diagnostic, projet vide à l'arrêt : 48 % (pic 52,6 %)**. Le virtuel donnait 23,7 % : sur la machine,
  ~2 fois plus (le virtuel compte 1 instruction = 1 cycle ; la machine attend la flash QSPI, la SDRAM,
  les caches, la FPU). **Facteur ~2 à appliquer aux charges mesurées sur le virtuel** (LOOM-8 : 18 %
  virtuel → ~35-40 % attendus).
- **Auto-test : MPU ok, Samples ok, OCRAM ok, SDRAM ok.** Les invités peuvent tourner en OCRAM et en
  SDRAM ; la mémoire des samples est bien là où le virtuel l'a montrée.
- **Voice Sleep (VAP) : 48 % → 32 % (pic 52,6 → 36,4 %)**, soit 16 points. **Validé à l'oreille** par le
  propriétaire (« voice sleep ou pas tout fonctionne ») → à activer par défaut.
- Remarque : l'Explorateur (et l'auto-test, qui s'y affiche) joue la tonalité de test de la mire
  (triangle 220 Hz) : à rendre silencieux.

## 26/11/2026 — Retour à la base : l'officiel + un réglage « Knob Touch »

**Pourquoi.** Sur la machine, LOOM est trop lent à réagir (les potards arrivent par paquets, Play en
appui court ne s'arrête pas, des sons parasites). Le propriétaire veut d'abord **apprendre le Play+
d'origine**, avec une seule retouche : pouvoir couper la détection du toucher des potards (le simple
contact choisit un paramètre, ce qui le gêne).

**Ce qui a été fait.**
- Nouvelle cible `cfw/targets/playplus-1.3.0-base/` (mêmes symboles que la cible principale), avec
  seulement `version.c` et `knob_touch.c`.
- `knob_touch.c` : deux crochets.
  - Entrée [3] (toucher potard) de la table du récepteur d'entrées 0x6007b27c (case 0x6007b288,
    attendu 0x600d9d6d) → `cfw_in_track` : en Off, l'évènement est ignoré (compteur `dropped`).
  - Pointeur du constructeur de Settings dans la table de littéraux 0x600e9f50 (attendu 0x600eac41) →
    `cfw_settings_build` : construit le menu d'origine puis ajoute la ligne « Knob Touch » On/Off avec
    `fw_menu_option_init`.
  - Réglage enregistré dans `/Projects/avrekKnobTouch` (1 octet, 0 = On, 1 = Off ; absent = On).
- Ce qui change en Off : toucher ne choisit plus rien et le double-toucher (paramètre secondaire) est
  perdu ; **tourner un potard choisit toujours son paramètre** (c'est l'officiel qui le fait).
- `scripts/test.sh` accepte `TARGET=...` ; une cible peut lister ses tests dans `tests.txt`.
- Test `vdev_knob_touch` : 12/12 (ligne dans Settings, On/Off, fichier, persistance au redémarrage).

## 26/11/2026 (suite) — Potard 1 libéré, Master Volume sur Shift + encodeur

**Demande.** Le propriétaire trouve l'ergonomie d'origine mauvaise (un seul paramètre « courant »,
façade de potards mal exploitée) et veut la reprendre en main, pas à pas. Premier pas : le potard 1
(index 0, « Master Volume / Limiter » dans l'officiel) ne fait plus rien ; le volume général se
règle avec Shift + encodeur cranté.

**Fait (`cfw/src/master_shift.c`, cible base, version B0.2.0).**
- Entrées [1] bouton, [2] potard, [4] encodeur de la table 0x6007b27c détournées (attendus
  0x600d9d95, 0x600d9d3d, 0x600d9e5d) ; [3] toucher reste dans `knob_touch.c`, qui demande à
  `ms_knob_blocked()`.
- Potard 0 : rotation et toucher avalés.
- Shift tenu (bouton 10) : les crans de l'encodeur sont donnés à l'officiel comme des crans du
  potard 0. C'est donc le code d'origine qui règle le volume, avec sa bulle en dB.
- **Piège trouvé au test** : l'encodeur seul règle le *paramètre courant* (`fw_cur_param` =
  0x2001b05c, ajouté à `symbols.ld`). Après Shift + encodeur, Master Volume devenait courant et
  l'encodeur seul continuait de régler le volume. Corrigé : le paramètre d'avant est remis quand
  Shift est relâché.
- Volume observé au virtuel : mot à 0x2001d28c, 104 au départ (0 dB ?), −1 par cran, 101 = −1.5 dB.
- Perdu : l'ancien rôle de Shift + encodeur (pas plus gros), et le Limiter (secondaire du potard 0).
- Test `vdev_master_shift` 13/13 ; `vdev_knob_touch` toujours 12/12.

## 26/11/2026 (suite) — B0.2.1 : pas fin sur Shift + encodeur ; craquements du Master

- Sur la machine, Shift + encodeur sautait de 6 dB par cran : avec Shift tenu, l'officiel fait avancer
  un potard par gros pas (12 unités). Trouvé l'octet Shift de l'officiel : `fw_shift_held` =
  0x20018c4c (app + 0x34, diff mémoire au virtuel). On l'efface le temps de nos crans : 1 cran =
  1 unité = 0,5 dB, comme l'ancien potard. Test 14/14.
- Signalé : **craquements** quand on monte vite le Master entre 0 et +12 dB, **aussi avec l'officiel**.
  Hypothèse : gain appliqué par paliers sans lissage (zipper) et/ou écrêtage au-dessus de 0 dB ; peu
  probable que ce soit l'écran (l'audio tourne sous interruption, l'écran dans la boucle principale).
  Tests demandés au propriétaire pour trancher (autre potard tourné vite, Master sous 0 dB).

## 26/11/2026 (suite) — Enquête sur les craquements du Master (au virtuel)

Le propriétaire précise : les craquements s'entendent **sans aucun son chargé ni joué**, en tournant
vite le Master entre 0 et +12 dB (officiel compris). Mesures au Play+ virtuel (cible base) :
- Changer le Master n'écrit **rien** vers la puce audio : seule une lecture I2C périodique (bus
  LPI2C1/2, adresse 0x28, registres 3 et 4) existe, aussi au repos. Le volume est donc numérique.
- Chaque cran fait redessiner la bulle : ~5 800 écritures SPI sur LPSPI3 (écran EVE) + ~430 GPIO.
- Interruption audio (IRQ 0) : le Master tourné vite ne la bloque pas plus qu'au repos ou qu'un autre
  potard (coupure la plus longue ~1 bloc de 2,9 ms ; le virtuel ne reproduit pas la vraie
  temporisation).
- Un volume numérique appliqué à du silence numérique ne produit rien. Hypothèse retenue :
  **parasite électrique** du trafic écran (ou du bus) vers la sortie analogique, donc matériel.
  À confirmer sur la machine : un autre potard (Filter, Tempo) tourné vite sans son craque-t-il aussi ?
  Casque et sortie ligne ? Si oui : réduire le trafic SPI (ne redessiner que ce qui change) est la
  piste firmware, et c'est compatible avec des animations EVE légères.

## 26/11/2026 (suite) — B0.3.0 : la vraie cause des craquements du Master

Le propriétaire précise : **seul le Master craque**, Filter et Tempo non. Donc pas l'écran.
- `fw_app_update` (0x600c84f5) calcule à chaque tour une empreinte des 15 mots de réglages globaux
  (app + 0x4664 ..., Master à + 0x4674) et, si elle change, appelle `fw_global_settings_save`
  (0x600c848d, bl en 0x600c8576) qui **réécrit `Projects/globalSettings` sur la carte SD**.
  Mesuré au virtuel : 10 crans de Master = 10 écritures ; Filter, Tempo, repos = 0.
- Le fichier (7 octets, format compact) **ne contient même pas le Master** (identique à 104 et à 94) :
  écriture inutile, à chaque cran.
- Correction (`cfw/src/settings_defer.c`) : le bl en 0x600c8576 → `cfw_gs_save` (note « à
  enregistrer » + heure) ; case 1 de la table de l'application (0x60078228) → `cfw_gs_app_update`, qui
  appelle l'officiel puis enregistre vraiment quand rien n'a bougé depuis 1,5 s. Une écriture par
  geste au lieu d'une par cran. Test `vdev_settings_defer` 9/9.
- À confirmer à l'oreille sur la machine. Si ça craque encore, l'écriture SD n'était pas (seule) en
  cause : chercher ce que l'audio fait du Master (copie à 0x200059f4).

## 26/11/2026 (nuit) — Master Volume = ampli casque analogique du codec ; on laisse

- B0.3.0 testé : **ça craque toujours**. L'écriture SD n'était pas la cause (on garde quand même le
  différé : une écriture par geste au lieu d'une par cran, sans inconvénient).
- Remonté la chaîne au virtuel : `fw_app_update` → objet « paramètre modulable » du Master (copie à
  0x200059f4, setter 0x6010dd80, lecture du combiné 0x6010dea0) → 0x600ab8aa : Master = paramètre 8,
  borné 1..128, converti en atténuation 0..127 puis 0x600aa09c écrit le **registre 0x22** du codec
  (I2C, deux canaux). Carte des registres = SGTL5000 : 0x22 CHIP_ANA_HP_CTRL (0 = +12 dB, 0x18 = 0 dB,
  0,5 dB par pas) ; Master 104 → 0x18 = 0 dB, 128 → +12 dB. Init du codec vers 0x600aa1ec :
  0x0E ADCDAC_CTRL = 0 (pas de rampe de volume DAC), 0x10 DAC_VOL = 0x3C3C (0 dB), 0x2E LINE_OUT_VOL
  = 0x1D1D, 0x24 ANA_CTRL = 0x36 (**EN_ZCD_HP déjà actif**), 0x22 = 0x1818. Mute/démute :
  0x600aa400 / 0x600aa438 (bit 4 de 0x24, image à objet + 8).
- Donc : le Master ne règle que la sortie casque, en analogique ; chaque cran fait sauter le
  décalage continu de la sortie → clic, plus fort au-dessus de 0 dB. Le zero-cross n'y peut rien.
- Correction possible (non faite) : ampli casque fixe + Master sur DAC_VOL avec VOL_RAMP_EN. Limite
  0 dB (ou ampli fixe à +12 dB, plus de souffle). **Décision du propriétaire : on laisse, pas grave.**
- Au passage : le Limiter reste accessible (écran de Shift + encodeur, partie basse, en descendant).

## 26/11/2026 (matin) — Nouvelle direction : prendre la main sur le Play+, base 1:1 FM-1 → Play+

- Personnalisation de l'officiel abandonnée (« le play+ est irrécupérable » côté ergonomie). Nouvelle
  direction validée : garder de Polyend seulement le démarrage et les pilotes bas niveau, sans toucher
  au chargeur de démarrage ; notre boucle prend tout le reste ; menu de démarrage listant les firmwares
  de la carte (avec « Play+ d'origine » et « Mise à jour » en secours) ; les firmwares FM-1
  (famille fm1-base) tournent sur notre `plat.h` du Play+.
- Outil : page « Câblage FM-1 → Play+ » (artifact claude.ai, sauvegardes lisibles par Claude) : façade de
  l'émulateur (fm1panel.js de fm1-base, MPL-2.0) et image du Play+ chargée par le propriétaire ;
  rôles des contrôles tirés du manuel de LOOM-8, combinaisons HOME, actions d'encodeur (cran +/−,
  valeur N), couleurs des pads.
- Base 1:1 de LOOM-8 validée : `docs/correspondance/loom-8.json` et `LOOM-8.md` (59 liens ; noire 1 et
  blanche 2 ajoutées par Claude, à confirmer).
- Le brouillon « navigateur de samples » est rangé dans `git stash` (non testé, abandonné).

## 26/11/2026 (matin, suite) — Étape 2 : Avrek OS 0.1.0, la boucle de test qui prend la main

- Nouvelle cible `playplus-1.3.0-own` → `PlayPlus_AvrekOS.ppf` (version `1.3.0-AVREK-OS0.1.0`), un seul
  module : `cfw/src/own.c`. Crochet « bl » en 0x600ad854 (fonction vide au début de la boucle principale)
  → `cfw_own_main`, qui ne revient pas. Notre table de listener (toucher des potards ignoré), notre rendu
  audio (4 voix triangle, une note par pad), notre écran (crochet en 0x600aab34), nos LED (chemins de
  Polyend bloqués). Plus d'application Polyend, ni USB ni MIDI (choix du propriétaire : d'abord un
  firmware fonctionnel).
- Sortie de secours : Shift + B7 tenus 2 s → on remet la table de listener et le rendu d'origine et on
  refait la boucle de l'officiel (`stock_loop`) : le Play+ d'origine revient, avec son menu de mise à jour.
- Au virtuel : ~104 000 tours de boucle/s (contre ~18 000 avec l'application Polyend). Test `vdev_own`
  22/22. Symboles ajoutés : `fw_hw_update`, `fw_hw`, `fw_bg_services`, `fw_bg_service2(_obj)`,
  `fw_app_holder`, `fw_gpio_write`, `fw_periodic_5s(_obj)`.
- Secours ultime (manuel § 11.4) : bouton reset à l'arrière → le chargeur installe un `.ppf` pris au hasard
  dans `/Firmware` : n'y laisser que des `.ppf` officiels.

## 26/11/2026 (matin, suite) — Avrek OS 0.1.1 : figé sur le logo à cause de la RAM non effacée

- Sur la machine, 0.1.0 reste sur le logo Polyend. Cause probable : `cfw_ram` (0x20002700) n'est pas
  remise à zéro au démarrage ; elle contenait encore l'état de Knob Touch (nombre magique en tête) et nos
  crochets LED, appelés pendant le démarrage, l'ont pris pour un pointeur → faute mémoire. Le virtuel part
  d'une RAM à zéro et ne le voyait pas. **Règle : tout état trouvé dans cfw_ram se valide avant usage.**
- 0.1.1 : `own()` valide adresse, alignement, magique, auto-référence et heure de prise de main ; prise de
  main différée (3 s après le démarrage, automate d'affichage de Polyend au repos, coprocesseur libre) ;
  retour automatique au Play+ d'origine si notre première image ne part pas en 3 s. Test 23/23, dont un
  cas « RAM sale ».

## 26/11/2026 (matin, suite) — Avrek OS 0.1.2 : les pads passent par l'I2C

- 0.1.1 démarre bien sur la machine (écran « boucle de test ») : boutons, potards et encodeur répondent,
  LED à nos couleurs, mais **aucun appui de pad**. Le virtuel injecte les pads directement au listener, il
  ne pouvait pas le voir.
- Cause : les pads sont lus par **deux contrôleurs en I2C** (adresse 0x28, l'un sur LPI2C1, l'autre sur
  LPI2C2), interrogés par `fw_bg_services` (0x600b0f90 → 0x600aef60 → 0x600ad9bb → 0x600af5c0), que
  0.1.0 ne faisait plus (je le croyais USB / MIDI). 0.1.2 l'appelle à chaque tour : au virtuel, ~300
  interrogations par seconde après la prise de main (0 sans lui). Test 23/23.
- Leçon : le virtuel ne simule pas le matériel des pads ; un test « pads » au virtuel ne prouve rien sur
  la machine. Toute pièce de la boucle de l'officiel retirée doit d'abord être tracée (accès matériels).

## 26/11/2026 (après-midi) — Avrek OS 0.2.0 : LOOM-8 à la place de la boucle de test, interrupteur

- 0.1.2 validé sur la machine : « tout est OK, quasi 0 latence même avec un jeu rapide et chargé ».
- **LOOM-8 dans Avrek OS** (`own_guest.c`, état commun dans `own.h`) : à la prise de main, on charge
  `/Guests/LOOM-8.pgi` (sinon `/guest.pgi`) en SDRAM ; s'il manque, écran de test et nouvel essai toutes
  les 2 s. Avec l'invité : pads, boutons, potards, encodeur lui vont (jamais le toucher des potards, jamais
  l'interrupteur), le rendu audio l'appelle (silence tant que son `init` n'est pas fini : drapeau `ready`),
  l'écran montre son image (240 × 240 au centre, envoyée par rangées entières en un seul transfert SPI
  `fw_lpspi_xfer` 0x600b8bc0 au lieu d'un appel par octet : c'était la lenteur de LOOM en mode invité) et
  les bandes latérales.
- **Matrice** : `guest/loom/gen_map.py` génère `map_playplus.h` depuis `docs/correspondance/loom-8.json`
  au build (`build_loom.py`, autre fichier par `LOOM_MAP=`). `plat_playplus.c` lit ces tables : touches,
  boutons, crans +/−, valeurs d'ALGO, combinaisons « C:A+B », Shift du Play+ (B10) en couche, couleurs
  des pads.
- **Interrupteur (bouton 12)** : chez l'officiel (gestion des boutons 0x600c93b4), appui → objet
  d'extinction app + 0x46a0 (0x600ce23c : départ du chrono, après sauvegarde des réglages), relâché →
  0x600ce258 (annule) ; sa mise à jour (0x600ce268) dessine « Shutting down » et, au-delà de **1500 ms**
  (flottant en 0x600ce2f0), appelle la case 13 (+0x34) de la table de `fw_hw` (0x6003042c) :
  **`fw_power_off` 0x600aaa0d** (écran, LED, puis relâche l'alimentation). Avrek OS fait pareil : B12
  tenu 1,5 s → `fw_power_off(fw_hw)`. Vérifié au virtuel (appel intercepté ; 0,8 s → rien).
- **Sortie de secours** déplacée sur **Shift + clic de l'encodeur (B10 + B6) 2 s** : B7 est PLAY dans la
  matrice. Avec un invité (il occupe la mémoire des samples de Polyend), on ne peut pas rendre la main à
  chaud : on écrit `STOCK_MAGIC` dans `cfw_ram` (mots 1 et 2, qui survivent au redémarrage) puis
  SYSRESETREQ ; au démarrage suivant `cfw_own_main` voit le drapeau et laisse l'officiel. Éteindre
  efface le drapeau : retour à Avrek OS.
- Piège du virtuel : un fichier posé sur la carte virtuelle **après** l'instantané de démarrage n'est
  pas vu, le système de fichiers de Polyend garde le secteur de la racine en mémoire. Un échec de
  chargement ouvre donc `/Firmware/-` (autre dossier) pour forcer la relecture au prochain essai
  (utile aussi si la carte change).
- Charge CPU : au virtuel, CYCCNT n'avance quasiment pas dans le rendu audio injecté (0,0 % affiché,
  même en mode exact) ; seule la machine donnera la charge de LOOM.
- Tests : `vdev_own` 23/23 (sortie sur B6, carte nettoyée), **`vdev_own_loom` 10/10** (chargement, image,
  bandes, rendu, pas posés au clavier + PLAY → son, interrupteur, redémarrage vers l'officiel).
  Capture `docs/captures/avrek-os-loom.png`. Version `1.3.0-AVREK-OS0.2.0`.

## 26/11/2026 (fin de matinée) — Avrek OS 0.2.1 : les contrôles avant l'animation, volume

- 0.2.0 sur la machine : « le Play+ prend enfin vie », son magnifique. Mais pendant une animation de
  LOOM (écran d'un moteur) tout devient poussif : pads latents, contrôles ignorés, édition lente. Et le
  volume à fond reste faible. PLAY sur B7 : d'abord signalé muet, puis « ça marche on dirait »
  (sans doute noyé dans la lenteur).
- Cause de la lenteur : `host_screen` envoyait l'image entière (240 rangées, ~115 Ko, ~30 ms de SPI)
  dans le `tick` de l'invité, et LOOM redessine à 60 images/s pendant une animation : la boucle ne
  faisait presque plus que du SPI. Correction : `host_screen` ne fait que noter les rangées changées
  (empreinte FNV par rangée, `row_sum`/`pend` dans `struct own`) ; **`og_flush`** les envoie depuis la
  boucle, en suites contiguës, **2 ms au plus par tour** (DWT), en reprenant où il s'était arrêté. Les
  images en trop sont sautées (on lit les pixels au moment d'envoyer). Les entrées passent donc
  toujours en premier ; l'animation baissera en images/s si besoin.
  Le « gestion par la puce dédiée » : l'écran EST une puce dédiée (EVE), mais LOOM dessine ses pixels
  lui-même (logiciel, 240 × 240) ; il faut les lui transférer. Étape suivante si ça ne suffit pas : le
  transfert par DMA (en tâche de fond, plus rien de bloquant).
- Volume : le Master de Polyend ne tourne plus, le codec restait au réglage du démarrage (≈ 0 dB ou
  moins). Au chargement de l'invité, Avrek OS écrit le volume casque à **+6 dB** (`fw_codec_hp`
  0x600aa09d sur l'objet codec `fw_codec` 0x20003048, relevés au virtuel en tournant le Master de la
  cible base). Le volume se règle ensuite dans LOOM (MASTER = potard 4). Une seule écriture : un clic
  possible au chargement, rien ensuite.
- Diagnostic : le dernier bouton reçu s'affiche en bas à droite (« B7 v » appui, « B7 ^ » relâché).
- Tests `vdev_own` 23/23, `vdev_own_loom` 13/13. Version `1.3.0-AVREK-OS0.2.1`.

## 26/11/2026 (midi) — Avrek OS 0.3.0 : menu d'allumage

- Constat machine : Shift + clic encodeur (0.2.x) redémarre, l'officiel s'affiche un instant puis LOOM
  revient. Le drapeau écrit dans `cfw_ram` (mots 1 et 2) **ne survit pas au reset sur la machine**
  (au virtuel si). Abandonné.
- « Ne se rallume pas » : venait du chargeur USB-C 90 W selon le propriétaire (pas du firmware). On garde
  quand même un garde-fou : si `fw_power_off` revient (alimentation pas coupée), veille muette et le
  prochain appui sur l'interrupteur redémarre.
- **Menu d'allumage** (demandé par le propriétaire) à la prise de main : les `*.pgi` de `/Guests`
  (8 au plus, `og_scan` par la FatFs de l'officiel), « Boucle de test », « Play+ d'origine (mise a
  jour) ». Encodeur + clic (B6), ou pad n de la 1re rangée ; LED : un pad par entrée (bleu firmware, gris
  test, orange Play+, blanc curseur). Le curseur part du dernier choix (`/Guests/boot.txt` : nom du
  fichier, `+` test, `-` Play+ ; écrit seulement s'il change). « Play+ d'origine » rend la main à chaud
  (`give_back`, validé en 0.1.2) : rien n'a pris la mémoire des samples, donc pas besoin de reset.
  Menu vide : nouvelle recherche toutes les 2 s.
- Shift + clic encodeur 2 s avec un firmware lancé : redémarrage → menu.
- Vérificateur : une couleur 0x0e1013 chargée par movw/movt est prise pour une adresse inconnue ;
  texte du curseur en noir (0).
- Tests : `vdev_own` 26/26 (menu vide, pad 0 → boucle de test), `vdev_own_loom` 22/22 (menu, clic,
  boot.txt, 2e démarrage avec curseur sur le dernier choix, encodeur, Shift + B6, interrupteur, veille).
  Capture `docs/captures/avrek-os-menu.png`. Version `1.3.0-AVREK-OS0.3.0`.

## 26/11/2026 (midi, suite) — Nouvelle matrice LOOM-8 (v2)

- Le propriétaire a refait la matrice dans la page de câblage : clavier descendu (blanches en rangée 5,
  noires en rangée 4 de la grille 16×8), HOME sur B1 Fill, GLO sur B2 Patterns, SEL sur B5 Copy, EDIT /
  LFO / ENV / FX / ARP sur la colonne 3 de la grille 4×8 (rangées 2, 3, 4, 6, 7), ALGORITHM 1 à 8 en
  colonne 1, OCT− / OCT+ en r0 c2 / c3 ; PLAY B7, REC B8, SEQ B9, SAVE B4, SELECT B0 / B3 inchangés.
- `docs/correspondance/loom-8.json` remplacé ; la fiche `LOOM-8.md` est maintenant générée par
  `guest/loom/gen_doc.py` (avec la liste des contrôles libres : B6, B11, potards 7 à 15). Seul
  `LOOM-8.pgi` change (la matrice est compilée dedans), pas le `.ppf`.
- `vdev_own_loom` 22/22 (pas posés par les blanches de la rangée 5).

## 26/11/2026 (midi, suite) — Avrek OS 0.4.0 : plus d'écran Polyend au démarrage, matrice v3, potards sans accélération

- **Matrice v3** du propriétaire : ALGORITHM passe sur le **potard 15** (rotation, crans bruts), SELECT :
  B3 = cran +, B0 = cran − (inversés). `loom-8.json` remplacé, fiche régénérée.
- **Accélération des potards** : le pilote de Polyend (0x600af43c, objet 0x20005058) n'accélère pas :
  position sur 4096 par tour, un cran tous les 2^6 = 64 (octet de décalage en +0x13c), soit 64 crans par
  tour, avec un léger filtre (5·d + 2·d1 + d2) / 8. C'est **LOOM** qui accélère (ui.c, `accel` : ×6 si
  deux crans à moins de 15 ms, ×4 < 30 ms, ×2 < 60 ms), pensé pour les encodeurs du FM-1 ; les crans
  serrés du Play+ le déclenchaient tout le temps. `build_loom.py` compile maintenant une copie
  `app_pp.c` / `ui_pp.c` avec `ACCEL_OFF 1` (`LOOM_ACCEL=1` pour la garder). Si 64 crans par tour est
  trop fin ou trop lent, levier suivant : l'octet de décalage du pilote (7 = 32 crans par tour).
- **Écran Polyend au démarrage** : sonde au virtuel depuis le reset : la boucle de l'officiel démarre à
  ~1,96 s (logo encore affiché), son écran principal (Project / Tempo / Live Rec…) est dessiné vers 2,1 s,
  et on prenait la main à 3 s. `TAKE_MS` 3000 → 200 : prise de main au premier tour de boucle où
  l'affichage est au repos (setup déjà fait). Au virtuel : prise de main à moins de 2,1 s (test).
- Tests `vdev_own` 27/27, `vdev_own_loom` 22/22. Version `1.3.0-AVREK-OS0.4.0`.

## 26/11/2026 (après-midi) — LOOM-8 sans aucune retouche de son code ; matrice v4 ; liste SEL à l'encodeur

- Souhait du propriétaire : **ne rien modifier dans LOOM**, pour l'injecter tel quel à chaque mise à
  jour. La copie patchée `app_pp.c` / `ui_pp.c` (0.4.0) est retirée de `build_loom.py` ; LOOM est compilé
  depuis son clone intact. Tout se fait dans notre couche `plat_playplus.c`, qui inclut `app.c` et voit
  donc les variables `static` de LOOM sans les modifier :
  - accélération coupée : `accel_off = 1` à l'init (variable de ui.c que LOOM ne remet à 0 que dans son
    outil de captures d'écran) ;
  - **liste SEL ouverte** (`lst.open`, pages.c) : l'encodeur du Play+ (PRESETS) est envoyé comme
    ALGORITHM, qui change la valeur de la ligne (l'écran dit toujours « ALGO change », c'est voulu) ; le
    curseur reste à SELECT (B0/B3) ; les pads ALGO 1 à 8 sont coupés et éteints (sinon : N crans de
    valeur au lieu de la piste N).
- **Matrice v4** : ALGORITHM de retour sur les pads 1 à 8 (colonne 1 de la grille 4×8), potard 15 libre.
- Le `.ppf` ne change pas (0.4.0) : seul `LOOM-8.pgi`. `vdev_own_loom` 29/29 (accel_off, liste ouverte
  par B5, ROTATE changé à l'encodeur sans bouger le curseur, pads ALGO éteints et sans effet, rallumés à
  la fermeture).
- Cible à terme (propriétaire) : « un choix dans le menu, un fichier firmware + un mappage et c'est
  parti » : chaque firmware FM-1 compilé avec notre couche, et sa matrice JSON lue sur la carte au lieu
  d'être compilée dedans.

## 26/11/2026 (après-midi, suite) — Grille « éclatée » : séquenceur en haut, notes en bas (essai)

- Demande : séparer le jeu de notes et la saisie des trigs, sans modifier LOOM. Un pattern de LOOM =
  **64 pas (4 mesures de 16)** = les 64 pads des rangées 0 à 3 de la grille 16×8.
- `plat_playplus.c` (seulement) : un pad du haut (rangée r, colonne c) met `ui.bar = r` et donne à LOOM la
  blanche c par `key_down` / `key_up` : tout le comportement des pas est celui de LOOM (tapé = trig,
  tenu = édition aux potards, longueur avec un 2e pas de la même rangée, son de batterie choisi). Hors
  Steps / Bar : `page_button(B_SEQ)` d'abord. Le clavier de la matrice, sur Steps / Bar, passe par
  `keyboard_down` (le chemin de LOOM quand SEQ est tenu ou en enregistrement) : toujours des notes ;
  ailleurs (Arrange, SAVE tenu, listes, HOME tenu) il reste le clavier normal. Appuis mis en file par
  `event` et traités au début de `tick` (`sg_run`), hors de LOOM.
- LED des pas (`sg_leds`, seuls les changements) : trig orange (batterie : autre son = orange faible),
  tête de lecture blanche, pas vides bleu faible (mesure affichée) / très faible, au-delà de la longueur
  éteints. Comme dans LOOM, poser un trig plus loin allonge le pattern (pas 36 → longueur 36).
- Limites : pas tenus et longueur au doigt dans une même rangée seulement (LOOM tient les pas par
  mesure) ; Bar : les noires ne règlent plus la gamme (le clavier y joue) ; rangées 6-7 libres (punch
  effects plus tard, souhait du propriétaire).
- `vdev_own_loom` 35/35 (note au clavier sur Steps sans trig, trigs posés et retirés au pad, mesure 3
  affichée, lecture et tête de lecture sur les LED). Capture `docs/captures/avrek-os-loom-grille.png`.

## 26/11/2026 (après-midi, suite) — Rangée 6 = SCALE de la page Bar

- Sur Bar, les noires 1 à 9 de LOOM règlent le **SCALE** de la piste : durée d'un pas en doubles-croches
  (1, 2, 3, 4, 5, 6, 8, 16, 1/2 ; `BAR_SCALE_KEY`), pas une gamme musicale. Le clavier jouant des notes
  sur Bar (grille éclatée), le propriétaire a demandé de mettre ce réglage sur la **rangée 6, colonnes 0 à
  8**, et rien d'autre.
- `plat_playplus.c` : un pad SCALE donne la noire correspondante à LOOM (`key_down` + `key_up`), seulement
  dans les conditions de LOOM (Bar, piste synthé, SEQ pas tenu, pas d'enregistrement, pas de liste ni de
  question ni de pas tenu). LED : éteints hors de ces conditions ; valeur actuelle en blanc, les autres en
  vert faible.
- `vdev_own_loom` 39/39 (éteints hors Bar, allumés sur Bar pour une piste synthé, SCALE 4 puis 1).
  Capture `docs/captures/avrek-os-loom-scale.png`.

## 26/11/2026 (après-midi, suite) — Couleurs des pistes, blanches fixes sur Steps

- Pads ALGO 1 à 8 : la couleur de chaque piste dans le thème de LOOM (`trk_ink`, RGB565 de pages.c,
  suit le thème choisi dans Setup) ; la piste choisie vive, les autres faibles. Les trigs de la grille
  éclatée prennent aussi la couleur de la piste choisie (au lieu de l'orange).
- Rangée 5 (blanches) sur Steps / Bar : LOOM y allume les pas et la tête de lecture (ses blanches y sont
  les pas) ; chez nous ce sont des notes : LED fixes, vives quand une touche est tenue. Ailleurs (Arrange :
  scènes…) les lumières de LOOM restent.
- `vdev_own_loom` 41/41.

## 26/11/2026 (après-midi, suite) — Pads de pistes sur la colonne 0 de la grille 4×8

- À la demande du propriétaire, ALGORITHM « valeur 1 à 8 » (pistes) passe de la colonne 1 à la colonne 0
  de la grille 4×8 (pads 16, 36, … 156) dans `loom-8.json` ; fiche régénérée. La colonne 1 est libre.
  `vdev_own_loom` 41/41.

## 26/11/2026 (après-midi, suite) — Vector37 (SMK-37) sur Avrek OS, et dans la page de câblage

- Demande : essayer **Vector37** (genkigenki/Vector37, GPL-3.0 : synthé « orbite » pour le M-Vave SMK-37,
  puce JieLi ; port FM-1 expérimental). Ce n'est pas fm1-base : son simulateur et ses tests compilent le
  firmware sur PC contre un panneau simulé, `tests/panel.h` (moteur, UI, écran 240 × 240, NOR simulé).
- Portage **sans modifier Vector37** (`guest/vector37/`) : `plat_vector37.c` inclut `tests/panel.h` tel
  quel. Son sous interruption = `synth_block` (CTL trames, 44,1 kHz, int16) ; l'interface (`panel_step` :
  entrées, LED, écran) dans `tick` toutes les 16 ms, `fm1_ms` = millis de l'hôte (on n'utilise pas
  `panel_render`, qui fait tourner l'interface pendant le calcul du son). Écran : `fb` (RGB565 natif)
  envoyé quand `fb_draws` change. Mémoire USER/réglages : la zone 0x9D000..0xBB000 du NOR simulé, relue
  au démarrage, réécrite 1,5 s après un SAVE dans `/Guests/VECTOR37/store.bin`. Divisions 64 bits
  (`rt64.c`, absentes sans bibliothèque du compilateur). Mémoire : 2 018 116 o sur 2 088 960 (le NOR
  simulé fait 1 Mo de bss) : ça tient, de justesse.
- Matrice (format commun, contrôles `BTN0..17`, `ENC0..7`, `PAD0..15`, `KEY0..36`, `FADER0..3`,
  `WHEEL_PITCH/MOD`) → `map_vector37.h` (`gen_map_v37.py`). Faders et roue mod au potard : valeur absolue
  qui repart de celle du son après 1 s sans toucher (comme le simulateur, sim_ctl) ; pitch : revient au
  centre 250 ms après le dernier cran. Première proposition (`default_map.py`) : pads du SMK en rangées
  0-1 (colonnes 0-7), clavier 37 touches en rangées 4-7, K1-K8 = potards 1-8, faders = potards 11-14,
  mod = 15, pitch = 10, < > sur B3 / B0 et l'encodeur, SEQ PLAY / REC / SEQ sur B7 / B8 / B9, PATCH B4…
- **Page de câblage** (artifact « Câblage firmware → Play+ ») : firmware « Vector37 (SMK-37) » avec une
  façade SMK-37 (roues, écran + 6 boutons, K1-K8, 16 pads en 4 groupes de couleurs, 4 faders, 12 boutons,
  37 touches), rôles résumés, bouton « Proposition de Claude » = la matrice de départ. LOOM inchangé.
- Limites : vélocité fixe (touches 100, pads 110) ; pas de MIDI ; image de l'orbite plein écran envoyée
  par tranches de 2 ms : déchirures possibles pendant l'animation (DMA à venir si gênant) ; charge CPU à
  mesurer sur la machine.
- `vdev_own_v37` 8/8 (menu, chargement, image, pads aux couleurs, rendu, note au clavier, planète, K1,
  animation). Capture `docs/captures/avrek-os-vector37.png`.

## 26/11/2026 (après-midi, suite) — Matrice Vector37 du propriétaire

- `docs/correspondance/vector37.json` remplacé par la matrice faite dans la page de câblage : clavier
  rangées 4-7, pads du SMK rangées 0-1, K1-K4 = potards 1-4, K5-K8 = potards 6-9, OCT− / OCT+ et < / >
  sur la grille 4×8, KNOB BANK B0, FADER BANK B3, SEQ / PLAY / REC B9 / B7 / B8, GLOBE B2.
  Non reliés : BT (SETUP), les 4 faders, les roues PITCH et MOD. `vdev_own_v37` 8/8.

## 26/11/2026 (après-midi, suite) — La matrice lue sur la carte (map.json)

- Objectif du propriétaire : « un choix dans le menu, un fichier firmware + un mappage ». Chaque invité lit
  à son init `/Guests/<NOM>/map.json` (le JSON « fm1-playplus-map/1 » de la page de câblage, que son bouton
  « Télécharger » nomme maintenant `map.json`) et remplace ses tables compilées ; absent → la matrice
  compilée (celle du dépôt) ; illisible → idem, rien n'est perdu.
- `guest/sdk/mapjson.h` : lecteur JSON minimal (sans allocation) qui ne garde des liens que `fm1`,
  `playplus`, `shift`, `action` (cran+, cran−, {value: N}) et les `pad_colors`, et donne chaque lien à un
  rappel de l'invité. Testé sur PC sur les deux matrices (59 et 78 liens, aucun refusé).
- LOOM (`plat_playplus.c`) : les noms de `gen_map.py` traduits en C (B_*, EN_*, MASTER, KEY0..26,
  combinaisons « C:HOME+SELECT » coupées au 1er « + ») ; tables `map_playplus.h` devenues modifiables ;
  bande latérale « MAP SD » / « MAP int » / « MAP err » (« SD! » : des liens refusés). Tampon 48 Ko.
- Vector37 (`plat_vector37.c`) : BTN/KEY/PAD/ENC/FADER/WHEEL ; tampon 40 Ko (mémoire : 2 070 316 o sur
  2 088 960, il reste 18 Ko).
- Tests : `vdev_own_loom` 43/43 (tout le test passe par map.json de la carte, + une couleur de pad),
  `vdev_own_v37` 10/10 (un pad relié seulement dans map.json joue sa note, après un silence).

## 26/11/2026 (après-midi, suite) — Avrek OS 0.5.0 : l'image envoyée par eDMA (tâche de fond)

- Le pilote de Polyend envoie à l'écran (EVE, **LPSPI3 0x4039C000** ; le virtuel l'appelle « bus 3 »)
  sans DMA. Relevé au virtuel (DMAMUX CHCFG après démarrage) : l'officiel n'emploie que le canal 0
  (source 20, SAI1 TX : le son) et les canaux 4-5 (sources 79-80, LPSPI4 RX/TX : les LED des pads). Les
  sources confirment la table du RT1062 : LPSPI3 TX = **16**.
- `own_guest.c` : `og_flush` convertit une suite d'au plus 16 rangées en attente dans un tampon (7,7 Ko,
  nettoyé du cache), ouvre la transaction (CS bas, adresse RAM_G par le pilote), règle le TCR (8 bits,
  RXMSK), programme le canal **7** (TCD : SADDR tampon, 1 octet par requête, DADDR = TDR du LPSPI3,
  CITER = taille, DREQ), DMAMUX 16, DER.TDDE, SERQ ; la boucle continue. Au tour suivant : CSR.DONE →
  FIFO vide, DER/TCR remis, CS haut, suite suivante. `og_dma_wait` avant toute autre image (og_draw) et
  avant l'extinction. **Sécurité** : 50 ms sans fin → canal arrêté, retour définitif à l'envoi bloquant
  (`dma_off`). Constante 0x80007 (TCR) refusée par le vérificateur (ressemble à une adresse ITCM) :
  calculée.
- Virtuel : `cfw/vdev/periph.py` modèle un eDMA minimal (SERQ d'un canal DMAMUX 16 = tout le transfert
  vers l'EVE d'un coup, CSR.DONE ; CDNE l'efface). Ça vérifie la programmation et l'image, pas le
  rythme réel : **à valider sur la machine** (fluidité de l'orbite et de LOOM, et que rien ne se fige).
- Tests : `vdev_own` 27/27, `vdev_own_loom` 44/44, `vdev_own_v37` 11/11 (transferts eDMA > 10, images
  identiques). Version `1.3.0-AVREK-OS0.5.0`.

## 26/11/2026 (fin d'après-midi) — Avrek OS 0.5.1 : eDMA contrôlé par relecture, page de câblage Tonic

- **Retour machine sur 0.5.0** : écran noir (Vector37), image figée (LOOM), tout le reste marche. Le repli sur délai
  ne s'est pas déclenché, donc le DONE de l'eDMA arrive : les octets partent mais n'arrivent pas justes dans RAM_G.
  Le virtuel ne voit rien (son eDMA fait le transfert d'un coup). Vérifié au virtuel que, pendant que LOOM tourne,
  seul notre code parle à l'EVE (crochets sur CS bas/haut, `fw_lpspi_xfer` et les aides de lecture de registre
  0x600a9ce8 / 0x600a9e98 / 0x600a9fe4 : appelants tous dans 0x6018xxxx ou sous og_draw).
- Lu dans `fw_lpspi_xfer` (0x600b8bc0, pilote NXP) : il refuse si SR.MBF, coupe MEN, vide les FIFO, efface SR, et
  réécrit lui-même TCR (efface TXMSK/RXMSK/CONTC/CONT/PCS 0x33c0000) : notre TCR modifié ne le gêne pas.
- **0.5.1** (`own_guest.c`) :
  - `dma_verify` : après chacun des 4 premiers transferts, lecture EVE de 32 octets au début et à la fin de la
    suite (`eve_read` : adresse sur 3 octets, bits 23-22 à 00, un octet muet, puis les données), comparés au tampon.
    Écart → `dma_off` (envoi bloquant pour la session) et toutes les rangées renvoyées.
  - `/Guests/dma.txt` : « OK » ou « ECHEC » (décalage, 8 octets attendus/lus), plus TCR, CFGR1, FCR, CR, SR du
    LPSPI3, ES de l'eDMA, CSR du TCD 7, DMAMUX. C'est le prochain indice : à lire sur un ordinateur.
  - CFGR1.NOSTALL coupé le temps du transfert s'il était mis (avec TXWATER 0, la FIFO se vide entre deux requêtes ;
    en NOSTALL le LPSPI n'attendrait pas). Hypothèse non vérifiée : le virtuel lit CFGR1 = 1.
- Virtuel : `periph.py` sait simuler la panne (`vp.edma_corrupt`, octets inversés). `vdev_own_v37` tourne avec :
  « ECHEC » dans dma.txt, ≤ 2 transferts eDMA, puis RAM_G identique à l'image de l'invité (tout renvoyé, invité
  figé). `vdev_own_loom` vérifie « OK ». 27/27, 45/45, 12/12.
- Page de câblage : choix « FM1 Tonic » avec la façade de son émulateur (fm1-tonic `web/emu`, GPL-3.0, Luigi Rossi),
  redessinée avec ses positions et couleurs ; identifiants FM-1 habituels (B_*, EN_*, KEY0-26).

## 26/11/2026 (soir) — FM1 Tonic, troisième invité (sans toucher à Tonic)

- Le propriétaire n'est pas à la maison : portage fait au virtuel seulement, à essayer en rentrant (avec 0.5.1).
- Tonic (luigirossi-music/fm1-tonic, commit `cf0b9ec`, firmware 1.8g, GPL-3.0) est un fork de Felucca / X0X.
  Son simulateur PC `host/x0x_host.c` fait tourner toute l'app contre `firmware/src/app/plat.h` : on fait pareil
  contre le Play+ (`guest/tonic/plat_tonic.c`, même unité que `project.c` + `ui.c`, comme x0x_host.c) ; le DSP,
  le séquenceur et `engine.c` en unités -O2 (liste de `web/emu/build.sh`). Pas de `X0X_HOST` (il ajoute des
  printf de test) : `.pool` va avec .bss dans `loom.ld`. Aucune fonction de libm : Tonic a les siennes.
- Plateforme : écran (gfx.c, octets permutés) ; son = `render_block` de `main_fm1.c` (engine_render, engine_volume,
  engine_load pour sa garde de surcharge), 24 → 16 bits ; boucle = celle de `main_fm1.c` (ui_frame / 16 ms,
  ui_input_only + ui_leds_tick, engine_brk_loops au changement de pattern BREAK) ; démarrage = `boot()` de
  x0x_host.c sans écran d'accueil ; second cœur refusé (-1 : Tonic rend tout sur le premier) ; samples
  utilisateur : 0 (comme le FM-1 depuis wip182) ; mémoire en fichiers `/Guests/TONIC/` (oN.bin + oN.old pour
  `plat_store_load_prev`, pNN.bin / xNN.bin pour les 40 places de projets, lus et écrits à la demande).
- Commandes : `gen_map.py` de LOOM tel quel (mêmes noms FM-1), map.json sur la carte comme LOOM. Matrice par défaut
  `default_map.py` : steps r7, pistes r6 (ACCENT c12, FILL c13, FUNC c15), pages r0 aux couleurs de la façade,
  B8 PLAY, B9 REC, B4 SAVE, B6 = OCT+ (OUI des questions), B3 = OCT-, B1 = FILL.
- Image : 556 Ko, 1,16 Mo avec .bss sur 2 Mo. Charge mesurée au virtuel : ~143 M instructions de l'invité par
  seconde en lecture du projet de départ, soit ~25 % du M7 à 600 MHz hors attentes mémoire (code en SDRAM).
- `vdev_own_tonic` 13/13 : menu, chargement, image, « MAP SD », LED steps / pistes, TRACK 1 sonne, step posé,
  PLAY (son + tête de lecture), arrêt, Pot2 = KNOB 1, SAVE puis OUI → `pNN.bin` sur la carte.

## 26/11/2026 (21 h) — Avrek OS 0.5.2 : eDMA seulement sur demande

- Retour machine 0.5.1 (avec Tonic) : toujours écran noir, les bandes latérales s'affichent (og_draw marche),
  l'image de l'invité non. Contenu de `/Guests/dma.txt` pas encore reçu : c'est l'indice qui manque.
- Ce qui reste suspect : l'eDMA lit peut-être mal le tampon (`fw_operator_new`, région inconnue sur la machine :
  des zéros donneraient un noir), ou laisse le LPSPI3 dans un état qui gêne la suite ; et la relecture de 0.5.1
  n'a pas suffi à rattraper (cause à trouver avec dma.txt).
- 0.5.2 : par défaut, l'envoi bloquant de 0.4.0 (le seul vu marcher sur la machine) ; l'eDMA seulement si
  `/Guests/dma.on` existe (lu au chargement de l'invité, `og_load`). Tests : LOOM et Vector37 posent dma.on (eDMA,
  relecture, panne simulée) ; Tonic vérifie le défaut (aucun transfert eDMA). 27/27, 45/45, 12/12, 14/14.

## 26/11/2026 (21 h 30) — Avrek OS 0.5.3 : la panne eDMA lue dans dma.txt

- `/Guests/dma.txt` de 0.5.1 (machine, Vector37) : « DELAI DEPASSE, rangees 10+10 controles 01 », TCR 7, CFGR1 1,
  FCR 0, CR 1, SR 01000702, DMA ES 0, CSR 1e000008, MUX 80000010.
- Lecture : le 1er transfert eDMA (rangées 0-15) est arrivé juste dans RAM_G (relu) : le principe marche. Le 2e
  (rangées 16-31) ne finit pas, sans erreur eDMA (ES 0, ni ACTIVE ni DONE). LPSPI3 : MBF (occupé), RDF (réception
  non vide), TDF 0 (émission non vide) → bloqué FIFO de réception pleine (NOSTALL 0), le RXMSK écrit dans TCR
  n'ayant pas pris (TCR passe par la FIFO derrière la commande du pilote). Le pilote de Polyend refuse tout
  transfert tant que MBF est mis (début de `fw_lpspi_xfer` 0x600b8bc0) : après ce blocage, même l'envoi bloquant
  ne passe plus. C'est l'écran noir de 0.5.0 / 0.5.1, « repli » compris (les bandes passent par un autre chemin).
- 0.5.3 : `spi_flat` remet le LPSPI3 à plat comme le pilote (MEN coupé, CFGR1, CR.RTF|RRF, SR effacé, MEN) AVANT
  chaque transfert, puis TCR (8 bits, RXMSK) dans une FIFO vide ; les 3 octets d'adresse RAM_G partent dans le
  tampon DMA devant les pixels (plus de `fw_eve_wr_addr` au milieu). Même remise à plat à la fin et sur délai
  (après avoir écrit dma.txt), et toute l'image renvoyée : le repli bloquant marche même après un blocage.
  dma.txt donne en plus CITER et FSR. L'eDMA reste sur demande (`/Guests/dma.on`).
- Tests 27/27, 45/45 (LOOM avec dma.on : relecture « OK »), 12/12, 14/14.

## 26/11/2026 (23 h) — retours 0.5.3, cap sur SLOOP

- Machine, 0.5.3 avec `/Guests/dma.on` : Vector37 parfait, LOOM fluide (parfois figé au départ sur le logo Polyend
  jusqu'à l'ouverture d'une page), Tonic lent et abîmé. Le propriétaire laisse Tonic de côté (son affichage est
  sans doute d'un autre genre) : priorité aux firmwares FM-1 les plus utiles, à commencer par SLOOP
  (isod89/sloop-fm1 2.8.5, GPL-3.0, Felucca : 4 pistes, 12 moteurs, calques sur les boutons tenus).
- En attente (branche `fix/eve-idle-dma`, pas encore livrée) : `cfw_own_display` ne lit plus l'EVE
  (`fw_eve_idle`, une lecture SPI) pendant un envoi eDMA ; piste pour le départ figé de LOOM. Le test espion
  ajouté à `vdev_own_loom` (aucun accès à l'écran pendant `dma_busy`) ne voit pas l'ancien défaut au virtuel
  (eDMA instantané) : il garde la règle, il ne prouve pas la panne.
- Page de câblage : firmware « SLOOP » (rôles en deux modes, tapé / calque tenu, d'après README et
  DEMARRAGE-RAPIDE-FR.md), proposition dédiée : clavier façon piano en bas de la grille 16×8, boutons de calques
  en rangée 0, EDIT + OCT− / OCT+ (annuler / rétablir) sur la grille 4×8. Copie : `docs/correspondance/sloop.json`.

## 27/11/2026 (nuit) — Avrek OS 0.6.0 : neuf firmwares Felucca en invités

- Demande : « sloop, orbit, x0x, skiff, coralflower, melodee, jangada, karma, hortator ; prépare tout le boulot ».
  Tout fait au virtuel pendant la nuit, rien d'essayé sur la machine. Détails : `guest/FELUCCA.md`.
- Méthode : ces firmwares n'ont pas de couche plateforme (sauf X0X), mais tous ont un harnais de test ou un
  émulateur web qui fait tourner la vraie interface et le vrai son sur des doublures. On compile CE code-là pour le
  M7 (en-têtes d'hôte vides `guest/sdk/hostshim`, petite libc, libm à nous, runtime C++ minimal), puis deux moitiés
  communes : `felucca_pgi.h` (mix_block sous interruption) et `webapi_pgi.h` (émulateur web avancé dans la boucle,
  file de son vers l'interruption). Leçon : une boucle qui rend le son « jusqu'à avoir assez » bloque tout si le
  rendu est plus lent que le temps (Melodee au virtuel : commandes perdues, touche collée) → un morceau par passage.
- Avrek OS 0.6.0 : grande zone SDRAM 8 Mo (0x81800000, région MPU 23 bits, même refus si les samples du projet y
  arrivent) pour Skiff, Melodee, CoralFlower, Hortator (flash simulée de 1 Mo, + gros code) ; menu d'allumage jusqu'à
  16 invités, 10 lignes, la liste défile (^ / v) ; pas de lecture EVE pendant un envoi eDMA (`cfw_own_display`).
- Sauvegarde : gardée (flash simulée → `/Guests/<NOM>/flash.bin`, écrite 2 s après un changement, à l'arrêt) pour
  Skiff, CoralFlower, Hortator ; X0X en fichiers ; pas encore pour SLOOP, ORBIT, KARMA, Jangada, Melodee.
- Page de câblage : les 9 firmwares (rôles résumés de leurs README), proposition commune (clavier façon piano).
- Tests : vdev_own 27/27, vdev_own_loom 47/47, vdev_own_v37 12/12, vdev_own_tonic 14/14, vdev_own_felucca 9 à 10/10
  pour chacun des 9.
- À surveiller sur la machine : la charge processeur (tout sur un cœur ; le FM-1 en a deux), les craquements, le
  temps de démarrage (chargement de 1 Mo depuis la carte), l'écran (envoi bloquant par défaut, eDMA avec dma.on).

## 27/11/2026 (matin) — Craquements de LOOM-8 à PIC 140 %

- Constat du propriétaire (sur 0.5.x) : LOOM-8 craque quand le PIC de la bande latérale dépasse 100 % (jusqu'à 140 %).
- Cause 1 (le découpage) : LOOM rend par blocs de 256 trames (5,8 ms, la demi-mémoire I2S du FM-1) ; le Play+ appelle
  l'invité toutes les 128 trames (2,9 ms). On rendait 256 trames un appel sur deux : PIC 140 % = environ 70 % de charge
  moyenne, mais tout le travail tombait dans la fenêtre d'un seul appel. Correction : `audio()` de
  `guest/loom/plat_playplus.c` rend exactement les 128 trames demandées (engine_render accepte n <= 256 : son
  anticipation du séquenceur, la_frames, et le retard des effets, snd_n, suivent la taille du bloc).
- Cause 2 (l'horloge) : LOOM compte en tics du minuteur 24 MHz du FM-1, en dur à plusieurs endroits (engine.c la_pct
  « 544 ticks a frame », dsp/synth.c load_add pour l'admission des voix contre LOAD_ADMIT). On lui donnait le compteur
  de cycles à 600 MHz : estimations 25 fois trop fortes. De plus, avec des blocs de 256, son garde-fou (engine_load :
  voix plafonnées à 8 au-delà de 92 % trois blocs de suite ou 85 % en moyenne) ne voyait que la moitié du pic.
  Correction : `fm1_ticks()` = compteur de cycles / 25 (reste gardé, interruptions masquées pendant la mise à jour),
  FM1_TICKS_PER_US = 24. Les deux corrections sont dans notre couche, LOOM n'est pas modifié.
- X0X avait le même découpage (256 un appel sur deux) : corrigé pareil dans `guest/x0x/plat_x0x.c` (son horloge est
  déjà déclarée à 600 MHz par plat_cycles_hz, rien à changer). SLOOP, ORBIT, KARMA, Jangada rendent par blocs de 32 :
  pas concernés. Les quatre « émulateur web » rendent dans la boucle, pas sous interruption : pas concernés.
- Test : `vdev_own_loom` 48/48, nouveau contrôle « un rendu LOOM de 128 trames par appel audio » (app_render repéré
  dans loom.elf). La charge elle-même ne se mesure pas au virtuel (CYCCNT n'avance presque pas sous l'audio injecté).
  X0X : vdev_own_felucca 10/10.
- Reste possible si ça craque encore : rendu en tâche de fond à priorité plus basse avec un bloc d'avance (étape 2,
  dans Avrek OS). Au-delà de 100 % de charge moyenne, seul le garde-fou de LOOM (moins de voix) peut aider.
- Retour machine (27/11, 10 h 38) : « loom marche bcp mieux, plus de crack pour l'instant ». X0X pas encore essayé.

## 27/11/2026 (fin de matinée) — Avrek OS 0.6.1 : changer d'invité à chaud, samples, Jangada, répétition

Retours du propriétaire après essai des 9 firmwares :
- **Changer de firmware sans redémarrer.** Shift + clic de l'encodeur tenus 2 s avec un invité (ou la boucle de test)
  → `og_unload` (own_guest.c) : `ready = 0`, on attend deux appels audio (l'appel en cours est fini), fin de l'envoi
  eDMA, état de l'image remis à zéro, puis le menu d'allumage. L'invité n'installe rien hors de sa zone, et le
  chargement suivant la remet à neuf (image relue, .bss à zéro). Le menu est alloué une seule fois (`menu_mem`) : le
  tas de Polyend ne rend rien. `exit_lock` : Shift + clic encore tenus après le retour ne font rien tant qu'on ne les
  a pas lâchés. Depuis le menu, Shift + clic 2 s = Play+ d'origine (comme avant).
- **« refuse : samples du projet »** (Melodee, Skiff, CoralFlower, Hortator : la zone de 8 Mo commence à 0x81800000,
  donc refus dès ~19 Mo de samples dans le dernier projet ouvert). Les invités écrasent maintenant les samples : tant
  qu'Avrek OS a la main, l'officiel ne joue rien. On le note (`trashed`) ; « Play+ d'origine » devient « (redemarre) » :
  « ! » écrit dans `/Guests/boot.txt` puis redémarrage, et au démarrage suivant la main est rendue aussitôt (boot.txt
  repasse à « - ») pour que l'officiel recharge son projet proprement. Refus conservé seulement si la zone sortait de
  la mémoire des samples (« refuse : hors des samples »).
- **Jangada : noir entre les bandes.** Reproduit sur PC avec le harnais de Jangada (tests/layers_test.c) : notre
  mise sous tension n'appelait pas `settings_init()` (fm1_main de son main.c), qui pose le thème (`palette_set`) ; toutes
  les couleurs de l'interface (ux.bg, pal[]...) restaient à 0. Ajouté dans `guest/jangada/plat_jangada.c`. Les autres
  invités Felucca posaient déjà leur palette. `vdev_own_felucca` contrôle maintenant que l'image n'est pas vide
  (> 2 % de pixels allumés) : l'ancien test passait avec un écran noir.
- **Répétition des crans** : un pad ou un bouton relié à « Encodeur +/- » (ou MASTER +/-) tenu répète son cran
  400 ms après l'appui puis toutes les 70 ms (`guest/sdk/autorep.h`, dans LOOM-8, X0X, et les deux moitiés communes
  Felucca et émulateur web, donc les 10 invités). Pas pour les valeurs fixes (« ALGO 3 ») ni les boutons du FM-1.
- Tests : vdev_own_loom (retour au menu sans reset, verrou, menu réutilisé, relance à chaud avec son et image,
  samples écrasés puis « ! » et redémarrage, 3e démarrage rendu à l'officiel, cran répété) ; vdev_own_felucca sur les
  9 avec le contrôle d'image ; vdev_own : depuis la boucle de test, Shift + clic → menu, puis depuis le menu → Play+
  d'origine. Résultats : vdev_own 28/28, vdev_own_loom 58/58, vdev_own_v37 12/12, vdev_own_tonic 14/14,
  vdev_own_felucca 11/11 pour chacun des 9. Version `1.3.0-AVREK-OS0.6.1`.
- Piège du virtuel : l'instantané de démarrage est pris APRÈS la prise de main d'Avrek OS (menu déjà ouvert) ; ce
  qui n'est lu qu'au démarrage n'y est jamais vu. D'où la lecture de « ! » dans `menu_cursor` (démarrage et
  relecture de la carte), et le fichier reposé par `mdel` + `sd_put` avant chaque nouveau démarrage du test.
- Construire Melodee demande fontTools (`.venv`) : `FEL_PGI=guest/melodee/melodee.pgi` pour le test sinon.

## 27/11/2026 (midi) — CoralFlower : écran figé puis son grésillé (invités « émulateur web »)

- Retour machine : CoralFlower a eu l'écran figé au lancement, puis s'est lancé avec un son tout grésillé.
- Mesure au virtuel (nouveau `FEL_CPU=1 FEL_ELF=<elf>` dans `vdev_own_felucca` : accord de 4 notes tenu, octets
  exécutés dans le code de l'invité / 3 sur 300 ms, rapportés aux trames produites) : ~3 500 instructions par trame,
  soit ~25 % des 13 605 cycles par trame du Play+ si une instruction = un cycle (le code s'exécute depuis la SDRAM : la
  machine dira le vrai chiffre). Au virtuel (100 M instructions par seconde) l'invité ne suit pas : sans valeur pour la
  machine.
- Cause probable trouvée dans `guest/sdk/webapi_pgi.h` (CoralFlower, Skiff, Melodee, Hortator) : `host->screen` était
  appelé à CHAQUE passage de la boucle (chaque milliseconde) ; l'hôte recalcule alors l'empreinte des 240 rangées
  (115 Ko lus en SDRAM, ~0,5 ms) : la moitié du temps de la boucle qui fabrique le son. Maintenant 60 fois par seconde
  au plus, comme les firmwares Felucca.
- Rattrapage : `wa_fill` rend jusqu'à remplir la réserve (~35 ms), au plus 4 ms de rendu par passage (au lieu d'un seul
  morceau de 256 trames), pour rattraper un passage lent sans bloquer la boucle (leçon de Melodee, 26/11).
- Diagnostic sur la machine : la case du Pot7 affiche « CALC » et la part du processeur prise par le rendu sur la
  dernière seconde (« 37% »), suivie de « !n » s'il y a eu n trous de son (9 = 9 ou plus). Les CPU / PIC de l'hôte ne
  mesurent que la copie sous interruption pour ces invités (presque rien).
- Écran figé au lancement : chargement du .pgi (675 Ko) puis de la flash simulée (1 Mo, `flash.bin`) ; au tout premier
  lancement la flash vierge est écrite 2 s après (1 Mo sur la carte, boucle arrêtée pendant ce temps). À confirmer.
- `requirements.txt` : fonttools (Melodee génère ses polices à la construction).
- Tests : vdev_own_felucca 11/11 pour CoralFlower, Skiff, Melodee, Hortator. Avrek OS ne change pas (0.6.1).
- Suite (12 h 37) : écran toujours figé au lancement ; grésille beaucoup moins mais à l'attaque de chaque note ; CALC
  77 % au plus en jeu rapide. Le rendu dans la boucle (web_render fait avancer tout l'appareil, interface comprise)
  vidait la réserve de 35 ms à chaque dessin lourd. CoralFlower passe donc en **son sous interruption** (mode `WA_LOOP`
  / `WA_ISR` de webapi_pgi.h) : `emu_fw_audio` (l'ISR ALNK0 du FM-1, 128 trames) appelé par l'interruption audio du
  Play+, `emu_fw_tick` / `emu_fw_frame` / `emu_fw_idle` dans la boucle (cf_loop). Ses sections critiques (fm1_irq_off/on
  de son émulateur = verrou os_unfair_lock) masquent les interruptions : `guest/coralflower/shim/os/lock.h` et
  `shim/pthread.h` (pthread_self non nul, sinon le verrou se croit déjà tenu), placés avant les en-têtes de CoralFlower
  (option `pre` de felucca_build.py). CALC mesure alors la boucle (interface) ; CPU / PIC de l'hôte, le son.
  vdev_own_felucca 11/11. Skiff, Melodee, Hortator restent en réserve (à passer de même si besoin).
- Suite (12 h 46) : craque toujours à l'attaque des notes ; CALC (l'interface) 40 %, PIC (le son) 70 % : ce n'est pas
  une surcharge. Cause : emu_fw_frame (l'émulateur web) prend le verrou CPU autour de TOUTE l'image de l'interface ;
  devenu un vrai masquage des interruptions, il retardait le son d'une image entière (plus d'un demi-tampon à
  l'attaque d'une note). Sur le FM-1 (un Blackfin : fm1_irq_off = cli), la boucle de main.c appelle ui_input /
  ui_leds / ui_draw sans masquer, seuls de courts passages le font. cf_loop reprend maintenant cette boucle (via
  cf_shim.c), sans emu_fw_frame. Et l'horloge : l'émulateur web donnait un temps simulé (emu_sim, figé pendant le
  calcul du son), donc CF_VLOAD (voix selon la charge mesurée) et shed_check (délestage) voyaient 0 µs. emu_sim = 0
  après le démarrage et `coralflower/shim/time.h` : clock_gettime réel (compteur de cycles étendu à 64 bits).
  vdev_own_felucca 11/11.
- Suite (12 h 55) : craque encore à l'attaque ; CPU 60 %, PIC 87 %, CALC 46 % en jeu lourd. Vérifié : (1) le plus long
  masquage pris par la boucle, en comptage exact au virtuel : ~58 000 instructions (~0,1 ms), négligeable ; (2) le son
  de CoralFlower compilé sur PC avec la vraie libm et avec notre libm_lite : identique à l'échantillon près (son
  harnais cf_headless, accords joués, WAV comparés). Reste la marge : CoralFlower vise 82 % d'un demi-tampon (VL_TARGET)
  et déleste à 85 % (SHED_TICKS), réglages faits pour le FM-1 où le son est seul. Son horloge « modèle » sous
  interruption (emu_model_instr, prévue pour CF_LOADMODEL) compte maintenant les cycles x 1,25 : il vise ~66 % réels.
  Diagnostic à la place de MAP / SD : « M » plus long masquage de la boucle (ms), « I » plus grand écart entre deux
  appels audio (ms, normal 2,9), « S » voix délestées, par seconde. Piège : au virtuel le compteur de cycles avance
  par tranches (vplay.py cyccnt), les mesures de durée n'y valent rien hors `exact_count` (FEL_EXACT=1 dans
  vdev_own_felucca).
- Suite (13 h 19) : avec x1,25, PIC 82 %, M 0, I 3,5 ms : CoralFlower ne masque rien, mais l'appel audio part jusqu'à
  ~0,6 ms en retard (venu de l'hôte ou d'autres interruptions) ; retard + calcul dépasse 2,9 ms. Horloge modèle x1,5
  (vise ~55 % réels). Vraie solution à venir si besoin : rendu en tâche de fond avec un bloc d'avance dans Avrek OS
  (« étape 2 »), qui rendrait le son insensible à ces retards pour tous les invités.
- Suite (13 h 29) : en changeant de son, CoralFlower fige plusieurs secondes (comme au démarrage). Deux causes : (1) la
  flash simulée (1 Mo) réécrite d'un bloc dans flash.bin à chaque changement (boucle bloquée) ; (2) l'émulateur
  imite l'effacement d'un secteur du FM-1 : 45 ms de son coupé par effacement (emu_stall_blocks). Corrigé : (1) dans
  webapi_pgi.h (CoralFlower, Skiff, Hortator) la flash va en 32 morceaux de 32 Ko (flash00.bin .. flash31.bin), seuls
  les morceaux changés (empreinte FNV) réécrits, un par passage de la boucle ; l'ancien flash.bin est lu une fois puis
  réécrit en morceaux ; (2) cf_isr remet emu_stall_blocks à 0 avant chaque appel. Test : les 32 morceaux écrits
  (vdev_own_felucca 12/12 pour les trois).

## 27/11/2026 (après-midi) — Grand projet : connaître la machine (Avrek OS 0.6.2, banc d'essai)

- Décisions du propriétaire : le grand projet partira sans doute de LOOM, fusionné « étape par étape » avec le
  physique du Play+ ; **aucune rétrocompatibilité** (ni projets LOOM, ni Polyend) ; **pas de MIDI** au début ; idées :
  deux moteurs de samples (mémoire / stream depuis la carte), éditeur d'onde façon Digitakt. Exigence : « tout
  documenter pour une autre session de toi-même » et bien organiser git → `docs/REPRISE.md` (lu en premier,
  `CLAUDE.md` y renvoie), `docs/PLATEFORME.md` (tout ce qu'on sait de la machine, avec [M] machine / [V] virtuel /
  [H] hypothèse, et ce qu'il reste à mesurer).
- Git : la branche locale `feat/navigateur-samples` et le stash du navigateur de samples sont maintenant sur GitHub
  (`archive/navigateur-samples-stash`). Les étiquettes ne passent pas le proxy de la session (push et API refusés) :
  les versions sont listées par commit de fusion dans REPRISE.md.
- **Avrek OS 0.6.2** : PGI ABI 5. Services `fopen` / `fread` / `fclose` (4 fichiers ouverts, objets fichier dans
  struct own, fermés au déchargement de l'invité) : lecture par morceaux, base du futur stream de samples. Pour les
  invités ABI 5 seulement : `PGI_EV_PADX` (le 3e argument du pilote des pads, jamais regardé : vélocité ?) avant
  chaque `PGI_EV_PAD`, et `PGI_EV_TOUCH` (toucher des potards). Pas de `f_lseek` relevé dans l'officiel (à trouver
  pour lire à partir d'un décalage).
- **Banc d'essai** `guest/banc` (`build_banc.py` : police 5 x 7 à nous, noyau de 64 Ko sans branchement) : processeur
  (flottant simple / double, entier), mémoire (débit, latence en cache / OCRAM / SDRAM), code de 64 Ko depuis la
  SDRAM et l'OCRAM (`etape.txt` écrit avant : un plantage se voit au lancement suivant), écart entre appels audio au
  repos / avec écran / avec carte (histogramme), carte SD (1 Mo d'un bloc + vérification, 32 x 32 Ko, morceaux de
  4 et 32 Ko), puis gestes (potard, pads doux / forts, toucher, encodeur ; PLAY pour passer). Rapport
  `/Guests/BANC/rapport.txt`. Piège : le symbole d'une fonction Thumb porte le bit 0 (copie du noyau décalée).
- Tests : vdev_own_banc 18/18 (ajouté à tests.txt), vdev_own 28/28, vdev_own_loom 58/58.
- Suite (15 h 44, « fais pareil avec LOOM ») : `docs/LOOM.md`, le dossier de LOOM-8 (commit 22d9613) : architecture
  (interruption / boucle, file de commandes, anticipation), modèle de données (13 pistes, par[NTP], patterns, pas,
  lanes, scènes, morceau ; ~71 Ko), séquenceur (tricks, conditions, grooves, joueurs, conducteur, throws, weave),
  moteurs et effets, samples (ADPCM 216 Ko : la grande limite), interface (31 pages), stockage, coûts et mémoire,
  notre portage, et le tableau garder / adapter / remplacer / retirer. Licence : le firmware complet est GPL-3.0
  (acid et 909) → un fork ira dans son propre dépôt (à décider).

### 27/11/2026 (soir) — Mise à jour du firmware depuis Avrek OS (0.6.3)

- Demande : flasher sans repasser par le Play+ d'origine. **Mécanisme de l'officiel relevé** (image base au virtuel,
  Settings > Firmware > Update Firmware, `PlayPlus_Test.ppf`, encodeur-clic puis « Yes » = B0) : il liste dans
  `/Firmware` les noms `PlayPlus*…ppf` ; la fonction `0x600b11f8` (dans la table vers `0x600770dc`, chaîne
  `/Firmware/_fwinfo` en `0x600770c0`) écrit **le nom seul**, sans chemin ni fin de ligne, dans `/Firmware/_fwinfo`
  (fichier recréé), puis `0x600b11bc` demande le redémarrage (SYSRESETREQ, boucle en `0x600b11d4`). Le chargeur
  (sous `0x60030000`) lit ce fichier au démarrage et installe. Rien d'autre (pas de drapeau en RAM).
- Avrek OS 0.6.3 : entrée « Mise a jour du firmware » (dernière du menu, magenta) → page des `.ppf` (+ « Retour ») →
  confirmation (« Non, retour » d'abord ; « Oui, installer ce firmware ») → `og_fw_request` écrit `_fwinfo` →
  `reboot()`. Shift + clic 2 s sur ces pages : retour au menu. « Play+ d'origine (mise a jour) » devient « Play+
  d'origine ». `struct own_menu` : `page`, `nf`, `fsel`, `fw[8][32]`. Test `vdev_own_maj`.
- À confirmer sur la machine : réinstaller le même `PlayPlus_AvrekOS.ppf` par ce menu. Secours inchangé (bouton reset,
  `/Firmware` avec des officiels seulement).

### 27/11/2026 (nuit) — Layout du propriétaire dans LOOM (étape 1 de la fusion)

- Spécification dans l'Atelier Play+ (notes `Pads sequenceur 1-64`, `oct -`, `oct +`, `CLAVIER`). Faite dans
  `guest/loom/plat_playplus.c` (couche Play+ ; LOOM pas encore modifié) : rangées 0-3 = 64 pas ; rangées 4-7 =
  piano C2 (blanches r5 / r7, noires au-dessus r4 / r6, noire au-dessus de la blanche suivante) via `engine_key` à
  n'importe quelle hauteur ; source des pas façon OP-Z (pas tenu 2 s = copié par le presse-papier de LOOM,
  `paste_steps` sur le pas vide suivant ; note jouée ou changement de piste = fin de la source) ; longueur d'une
  mesure à l'autre ; pas tenu + clavier = sa note ; OCT au relâché, OCT tenu + pas = `lstart` / `lend`, Shift + OCT
  = `act_rotate`. Pads SCALE (r6) supprimés (clavier). `vdev_own_loom` 64/64.
- **Remarque du propriétaire (22 h 18) : on n'est plus dans un portage en invité mais dans la fusion de LOOM comme
  base.** Étape suivante : le fork de LOOM dans son propre dépôt (GPL-3.0), où l'on modifie LOOM lui-même (ui.c :
  entrées natives du Play+ au lieu de l'émulation des touches du FM-1).
- **Fusion, 1er pas (27/11, 23 h)** : LOOM se construit depuis le fork `AvrekStudio/avrek-loom` (PR #59 ;
  `guest/loom/build_loom.py` lance `playplus/build.py` du fork), puis la grille entre dans LOOM lui-même
  (`app/grid.c` du fork, appelé par `input()` / `ui_frame()` de LOOM). Suite : `PLAYPLUS.md` du fork.
- **28/11, nuit (propriétaire couché, « fais le maximum »)** : kit = seulement les pas du dernier son joué, touches
  des sons séquencés en rouge ; 16 projets (`NPROJ` 16 avec `PLAYPLUS`, objets `oNN.bin` / `oNNN.bin`), DELETE
  PROJECT (confirmation), Shift + B2 = liste des projets. `vdev_own_loom` 71/71. Notes « à valider » ajoutées dans
  l'Atelier : PISTES, PAGES, BOUTONS, POTARDS (la matrice actuelle).
- **Piège (28/11, matin)** : j'ai envoyé deux fois un `LOOM-8.pgi` périmé. Les tests construisent LOOM dans le
  dossier du Play+ virtuel (`~/.cache/vplay/.../loom.pgi`), pas dans `guest/loom/loom.pgi`. **Avant d'envoyer un
  .pgi : `python3 guest/loom/build_loom.py`, puis comparer sa taille ou son md5 avec celui du test.**
- **Avrek OS 0.6.4 (28/11, matin)** : service d'invité `backlight(duty 0..128)` (ABI 6) : `og_draw` écrit
  `REG_PWM_DUTY` (0x3020D4) par `CMD_MEMWRITE` à l'image suivante. Pour LOOM : Shift + B2 = menu projets / système
  (PAD LIGHT, SCREEN BRIGHTNESS, `sys.bin`) ; piste kit : un pad par son sur la dernière rangée. Au virtuel : dans une
  liste, LOOM ne prend qu'un cran d'encodeur par image (le test tourne cran par cran).
- **28/11, après-midi** : DIR, kits indépendants, REC (fork PR #1). `vdev_own_loom` 80/80, cible complète verte.
  **Piège** : `NOBUILD=1` reprend la carte virtuelle du passage d'avant, que le test a modifiée (`dma.on` effacé,
  projets) : faux échecs eDMA et « 2e menu ». Pour juger d'un changement, relancer **avec** construction. Autre
  piège du test : la rotation (Shift + OCT) a déplacé les trigs du kit sur 3, 7, 11, 15 ; un pas posé là les efface.
- **28/11, 14 h** : en-tête « start / end / len » intégré, l'écran suit la page du pas touché (fork PR #2,
  `vdev_own_loom` 81/81). **Vocabulaire du propriétaire** : la **grille** = les 16 colonnes de gauche (pas,
  clavier), le **bloc** = les 4 colonnes de droite (colonnes b1 à b4 depuis la gauche du bloc). Pistes : b1 dans le
  code depuis la matrice v5 ; sur sa machine elles sont en b2, sans doute un vieux `/Guests/LOOM-8/map.json` (matrice
  v4) qui prend le dessus : à effacer.
- **28/11, 15 h** : page Steps à 12 potards (fork PR #3). Potards du Play+ : index 0..14 ligne par ligne, 3 × 5 ;
  colonne 5 (4, 9, 14) = globale (master, tempo, réservé). `vdev_own_loom` 85/85. Offsets de `proj` mesurés avec
  `-DAVREK_PROBE` (trk[t].par +58 + 336 t, tempo_x10 +20). **À valider** : SCALE = la vitesse de LOOM (1/2 à 16), pas
  une gamme ; TYPE d'une piste mélodique sample : NORMAL / REV seulement (ONE SHOT seulement sur un son de kit).
- **28/11, 17 h (Avrek OS 0.6.5, fork PR #4)** : bande de droite « en cases » (l'octet 1 en tête de `bands[8]`) :
  4 cases claires, sans PIC ni dernier bouton ; LOOM y met VOL et BPM. Cases de Steps réordonnées, GROOVE sur kit.
  Cible own verte (7/7, `vdev_own_loom` 87/87). **Préexistant, pas corrigé** : sur la cible héritée `playplus-1.3.0`,
  `vdev_guest_loom` voit LOOM refusé (« Fichier refuse »), déjà avec le LOOM du matin : la cible own est la seule suivie.
- **28/11, soir (Avrek OS 0.6.6, ABI 7, fork PR #5)** : champ `ui` du pgi_header (`struct pgi_ui`, pgi.h) :
  l'hôte dessine la 5e colonne, la barre PLAY / REC / SEQ, l'info et le **zoom en ressort** (BITMAP_TRANSFORM de
  l'image, source = coin de la case, ressort intégré par ms dans `og_zoom`) ; température par COLOR_RGB (`tint_of`).
  Le Play+ virtuel (`eve_render.py`) lit maintenant la source à l'échelle d'une transformation (comme la puce).
  **Pas de variable statique dans l'hôte** (lien refusé) : l'état du zoom est dans `struct own`. À vérifier sur la
  machine : alignement des touches du bas sur les boutons, liseré du zoom (au virtuel, seuls les bords haut et gauche
  se voient), polices ROM 26 / 28 de la colonne claire.
- **29/11, nuit : mode « une piste » de View (0.7.0).** Relevés au virtuel (`probe_steps3..5.py`, cible base) : page
  affichée app+0x2448 (0..3) ; groupe audio / MIDI app+0xe8 ; tête de lecture de la piste t : pattern joué + 0x24 +
  t x 0xbb4 ; potard Note : 1 cran = 1 demi-ton ; Track Length s'applique aux pistes choisies par la colonne Select
  (un appui choisit, un autre rend) ; un paramètre non verrouillé (bit à 0 du masque +38) joue la valeur du work step
  (*(app+0xe0)) : le cas favorable pour le modèle Digitakt (reste : un pas modèle par piste, et poser sans verrous).
  Piège du vérificateur : il refuse des littéraux comme 0x060606, 0x080c20, 0x61600 (pris pour des adresses) ;
  prendre une autre valeur. La caverne de code (16 Ko) est pleine : la mise en page 5 colonnes de 0.6.6 sort.
- **29/11, matin (0.7.1)** : demandes du propriétaire. Mode « une piste » : colonnes 17 à 19 du bloc éteintes et sans
  effet (seule la 20 sert : le choix de la piste). Grille d'origine de Polyend (l'autre layout de View), pistes
  sample : les 16 colonnes ne posent ni ne modifient plus aucun pas ; le bloc, les boutons et les potards restent à
  Polyend. `vdev_own_view` 14/14, cible own 8/8.
- **29/11, après-midi (0.7.2)** : deux retours du propriétaire sur la machine. (1) Le clavier du mode « une piste » ne
  faisait aucun son : le potard Note change la note du pas sans la faire entendre. Tracé du clavier de View de Polyend
  (`probe_keys.py`, cible base, carte avec un WAV) : la touche pousse un événement (note, vélocité) dans une file
  (0x600d2394 sur *(app+0x24ec)+0x14) ; le séquenceur le traite (0x6010923c) : note mise sur le pas modèle
  (setParam vt+0x10, index 6), puis `fw_preview_on` (0x60108f19, séquenceur, pas) : une voix de pré-écoute, retrouvée
  par le pointeur du pas (vt+0x74 de la voix) ; relâchement `fw_preview_off` (0x60108f9d, séquenceur, pas, note).
  Nous : une copie du pas source (le pas tenu, sinon le 1er pas allumé de la piste pour avoir son sample, sinon le pas
  modèle de la piste), note changée sur la copie, `fw_preview_on` ; la dernière touche lâchée relâche la voix.
  (2) En sortant du mode, le bloc de Polyend ne se redessinait qu'après Shift (sa fonction de colonne de côté +0x30
  n'écrit rien ici). Nous : un appui Shift (appuyé, lâché) passé à Polyend, puis la colonne Select ramenée à la seule
  piste du mode. Pistes choisies par Select : un octet, un bit par piste, à app+0x70 (diff mémoire au virtuel).
  Attention : Shift efface la sélection chez Polyend (d'où l'ordre Shift puis Select). Le potard Track Length s'en sert
  aussi (la piste du mode seule choisie le temps du cran, puis l'ancienne sélection). Test `vdev_own_keys` (4/4 :
  crête 5970 sur une touche, bloc redessiné, piste 3 choisie) ; il garde la carte de son instantané à WAV
  (`wav.sd.img`) car les autres tests refont la carte. Cible own : 8 + 2 tests verts.
- **29/11, fin d'après-midi (0.7.3)** : vocabulaire du propriétaire : **chroma** = notre page de View (64 pas, clavier,
  choix de piste), **mutes** = la grille de base de Polyend. Potards numérotés 1 (haut gauche) à 15 (bas droite),
  index = n° - 1 ; le 16 est l'encodeur. Écran de Polyend relevé au virtuel (`probe_knobs.py`, principal / second) :
  1 Master Volume / Limiter, 2 Note / Microtune, 3 Sample / Folder, 4 Reverb / Delay, 5 Chance / Action,
  6 Tempo / Track Swing, 7 Volume / Panning, 8 Sample Start / End, 9 Overdrive / Bit Depth, 10 Randomize / Type,
  11 Track Length / Play Mode, 12 Filter Cutoff / Resonance, 13 Attack / Decay, 14 Repeat Type / Grid,
  15 Move / Micromove.
  Bug des pads figés (machine, non reproduit après redémarrage) : reproduit au virtuel (`probe_chroma.py`) : Patterns
  (bouton 2) ou le bouton 9 changent le mode de pads de Polyend (*(app+0x24ec) : grille 0x2003b4e0, Patterns
  0x2003b7b8, bouton 9 0x2003b828) ; View passait alors sur chroma et nos pas arrivaient à la page Patterns. Correction :
  chroma n'a la main que si le mode est la grille (relevé à l'installation, `pv_grid`) ; sinon View, pads et LED sont à
  Polyend, chroma revient quand la page se referme ; le blocage des 16 colonnes de mutes aussi, sur la grille seulement.
  Potards de chroma sans pas tenu : 3, 4, 7, 8, 9, 12, 13 : Polyend règle le pas modèle, chaque paramètre changé
  (v -> w) passe aux 64 pas de la piste qui valaient v (autre valeur = p-lock, gardé) ; 11 et 15 : la piste du bloc
  seule choisie dans Select le temps du cran. Potard 5 (Chance de piste, Action) : étapes suivantes. Test
  `vdev_own_chroma` (10/10). Cible own : 10 tests verts.
- **29/11, soir (0.7.4)** : sur Patterns, View ouvrait le clavier vertical de Polyend dans le bloc (vu sur la machine).
  En groupe sample, View ne fait plus rien hors de la grille de Polyend (Patterns, Perform = bouton 9 / B9, toute autre
  page de pads) ; chroma <-> mutes seulement depuis la grille. `vdev_own_chroma` 11/11.
- **29/11, soir (0.7.5)** : trig preview (demande du propriétaire) : sur chroma, un pas tenu + Play fait sonner ce pas
  tel quel (copie du pas, `fw_preview_on`, relâché avec Play par `fw_preview_off`) ; Play (bouton 8) ne touche alors
  pas au séquenceur (appui, maintien et relâchement gardés : `pv_play`). Sans pas tenu, Play est à Polyend.
  `vdev_own_keys` 5/5 (crête 5969, séquenceur arrêté).
- **29/11, soir (0.7.6)** : la page « Audio » du propriétaire = Shift + Patterns : l'autre groupe de pistes
  (app+0xe8 = 1 ; même mode de pads, bloc violet ; View y ouvrait le clavier vertical, `probe_audio.py`). View n'y fait
  plus rien, comme sur Patterns / Perform. Pas avec p-lock en violet sur chroma (0xb428ff) : un pas allumé dont un des
  16 paramètres verrouillés diffère du pas modèle de la piste (même règle que les potards). Rappel du propriétaire :
  aucune compatibilité avec les projets existants à garder. `vdev_own_chroma` 12/12, `vdev_own_view` 14/14.
- **29/11, nuit (0.7.7)** : « Load Wav » charge directement dans le dossier de pool « pool ». Étude (`probe_pool.py`) :
  les samples de la pool sont à plat dans /workspace/samples ; les dossiers ne sont que des noms dans samplesMetadata,
  en RAM sous md = *(*(navigateur + 0x2c) + 8) : md + 4 x i dossier du sample i, md + 0x400 nombre de dossiers (20 au
  plus), md + 0x404 + 17 x k nom du dossier k. Un pas désigne son son par dossier + sample : pas de vraie racine sans
  dossier. Navigateur = *(*(app + 0x24) + 8) (écran courant au +0x300 du gestionnaire) ; « Load Wav » (bouton 9) met
  +0x294 à 1 (choix du dossier) ; +0x288 dossier choisi, +0x284 nombre de dossiers vu par la liste, +0x54 ligne ;
  Enter (bouton 0) charge dans +0x288. Piège : Polyend rebâtit sa liste après l'appui et remet +0x288 sur
  « <Add New Folder> » : un Enter immédiat ouvrait le clavier ; d'où `pool_tick` (stock_loop) : 100 ms après, « pool »
  trouvé ou créé (nom + compte écrits) et choisi, 100 ms après, Enter. `vdev_own_pool` 4/4 (2 samples sur la carte,
  « pool » dans samplesMetadata). Cible own : 11 tests verts. Étape suivante (accord du propriétaire) : « View Sample
  Pool » et le potard Sample ouvrent directement « pool ».
- **29/11, nuit (0.7.8)** : idée du propriétaire, à la place du dossier unique : des dossiers par type dans chaque
  projet. 19 dossiers par défaut (Kick, Snare, Clap, Closed Hat, Open Hat, Tom, Perc, Cymbal, Rim, Bass, Synth, Lead,
  Pad, Chord, Vocal, FX, Loop, Single Cycle, Divers ; une place libre sur 20), écrits par `pool_tick` (2 fois par
  seconde) dans tout projet sans dossier (md + 0x400 = 0 ; le navigateur *(*(app+0x24)+8) existe hors de son écran).
  Load Wav : le choix du dossier de Polyend, curseur mis 100 ms après sur le dernier dossier choisi (`pl_last`, retenu à
  l'Enter) ; plus de clavier. Pas de détection par le nom du fichier (refusée). Le potard Sample montre déjà tous les
  samples (Folder = « All » par défaut, laissé libre pour filtrer par type). Le dossier « pool » de 0.7.7 est retiré.
  `vdev_own_pool` 6/6 ; vdev_own, maj, view, keys, chroma verts (invités non relancés : rien de changé côté invité).
- **29/11, nuit (0.7.9)** : demandes du propriétaire. (1) Le paramètre Sample d'une piste sans pas n'avait rien à
  montrer (Polyend : pas de sample tant qu'aucun pas n'est posé ; trouvé par le propriétaire). Sample par défaut, comme
  sur une Digitakt : piste t = sample t de la pool (ordre de chargement, dossier « All »), écrit une fois par piste
  (`pv_sset`, remis à zéro quand la pool se vide) dans son pas modèle. Relevés (`probe_samplepiste.py`) : sample
  (paramètre 9) = octet 28 du pas, dossier (15) = octet 32 (0xff « All ») ; sample i présent si les deux mots de
  *(pool + 4) + 56 x i diffèrent (0x600c9ee0) ; pool = *(navigateur + 0x2c). (2) Page mutes retirée (« buguée, on y
  reviendra ») : chroma s'allume seul dès que Polyend est sur sa grille en groupe sample, View n'y fait plus rien.
  (3) Bug signalé « Track Length > 16 : LED et tête de lecture vont, le son s'arrête à 16 » : **non reproduit** au
  virtuel (`probe_len.py` : longueur 64, pas 1, 21, 41, 61 : tous sonnent) ; à préciser avec le propriétaire.
  **Caverne pleine** (16 Ko) : pour entrer, retirés le redessin pad à pad à la sortie de chroma (repaint_stock) et nos
  relais toucher / encodeur (la table pointe directement sur fw_in_track / fw_in_encoder). Étude de place :
  `docs/analyses/place-code.md`. OCRAM (512 Ko) : entièrement à zéro sous le Play+ d'origine au virtuel, après
  chargement de samples et lecture (`probe_ocram.py`).
  Tests own : vdev_own, view, keys, chroma, pool, samples, maj verts (invités non relancés : rien de changé côté invité).
- **30/11, matin (0.8.0)** : région ext (accord du propriétaire, `docs/analyses/place-code.md`) : de nouveaux
  enregistrements HEX après la fin de l'image, `0x60190b00..0x601a0b00` (64 Ko, même place que FreePlay sur le
  1.3.0). `ext.c` (en-tête « CFWX », longueur et somme écrites par le build), `piste.c` (chroma) et `pool.c` y vont
  (3,7 Ko) ; la caverne garde le lanceur et les crochets (12,8 Ko sur 16). `own.c` : `ext_ok()` (signature,
  longueur, somme ; résultat gardé dans `s->ext`) avant tout appel dans la région (installation du listener, tick,
  LED) ; sinon le Play+ d'origine tourne sans chroma ni pool. Le menu Avrek OS affiche « ext ok » / « ext absente »
  sous la version : **à vérifier sur la machine**. La vérification croisée ld.lld est sautée avec une région ext (le
  vérificateur principal reste). Tous les tests own verts.
- **30/11, matin (0.9.0) : retour au 1.3 d'origine.** Le propriétaire arrête le chantier Play+ (« beaucoup de choses
  sont buguées, la machine est inutilisable, je n'ai pas le temps ») : on garde le menu Avrek OS et l'hébergement des
  firmwares du FM-1 ; côté Play+, retour au 1.3 de Polyend plus deux ajouts. Chroma, la pool à dossiers, le sample par
  défaut et la région ext sont **débranchés, pas supprimés** (`piste.c`, `pool.c`, `ext.c` restent dans le dépôt,
  hors build ; leurs tests `vdev_own_view/keys/chroma/pool/samples` hors de `tests.txt`). Ajout 1 : réglage
  « Toucher potards : actif / coupe » en dernière entrée du menu Avrek OS, gardé dans `/avrek.txt` (racine : /Guests
  peut manquer) ; sous le Play+ d'origine, notre table `stock_vt` = celle de Polyend sauf le toucher (`stock_touch`).
  Test `vdev_own_touch` 5/5. Ajout 2 (volume de pré-écoute du navigateur) : **pas encore fait** ; au virtuel, le Play du
  navigateur (B8, le même bouton que le transport) ne produit aucun son, donc rien à mesurer : à étudier autrement.
  Vu au passage : Polyend a déjà un réglage « Knob Preview » (knobPreviewMode) dans ses Settings, qui touche peut-être
  au même comportement que notre réglage. Tous les tests own verts (8).
- **30/11, matin : étude LXR** (`docs/analyses/lxr.md`, rien de codé). La LXR-02 (Erica Synths, STM32F765
  Cortex-M7 216 MHz, un seul processeur) est GPL-3.0 depuis octobre 2026. Deux firmwares FM-1 en sont des portages :
  **Elixir** (dmajka, sur Felucca, avec émulateur web `web/emu/elixir_web.c` : même chemin que Skiff / Melodee /
  CoralFlower / Hortator) et CLATTER Pocket (SDK fm1_open). `lxr02-recomp` montre le firmware d'Erica non modifié
  au-dessus d'une carte virtuelle sur Cortex-M7. Recommandation : Elixir en invité d'abord ; la LXR-02 native plus tard.
- **30/11, matin : la LXR-02 native en invité (voie 2), `guest/lxr02`.** Demande du propriétaire, avec sa matrice
  (`docs/correspondance/lxr02.json`, faite sur la page « Câblage LXR-02 → Play+ »). Le firmware officiel d'Erica Synths
  (`erica-synths/lxr-desktop-app` `5de79e0`, cloné dans `~/src/lxr02`, **non modifié**) est compilé par
  `arm-none-eabi-gcc` (le compilateur d'Erica ; paquets `gcc-arm-none-eabi libnewlib-arm-none-eabi`, cmake, ninja :
  `scripts/setup.sh` les signale) avec ses options fichier par fichier (sa configuration CMake), 87 fichiers, newlib-nano,
  lié à 0x81800000 (grande zone de 8 Mo) : `LXR-02.pgi` 256 Ko, 3 Mo de mémoire en tout (dont la carte SD de 2 Mo).
  Le principe vient de `lxr02-recomp` (gregsadetsky) : chaque périphérique de la STM32 devient une variable en RAM
  (`gen/lxr_remap.h`, `gen/core_cm7.h` pour SCB/NVIC/SysTick/DWT/FPU — sans ça `SCB_EnableDCache()` du main() de la LXR
  invaliderait le cache du Play+) ; nos fichiers : `shim/`, `hal.c` (corps des fonctions HAL de ST), `board.c` (la
  carte), `syscalls.c`, `lxr02.ld`, `build_lxr02.py`, `font5x7.h` (police BSD d'Adafruit, pour l'écran).
  **Temps réel** : le main() de la LXR tourne dans une **coroutine** (pile à lui, `co_switch` en assembleur) ; il rend
  la main dans `lxr_board_hook()` (appelé par chaque fonction HAL) après 2 ms (jusqu'à 8 si la réserve de son est
  basse) ou dans HAL_Delay. Dans ce crochet : SysTick au temps réel (DWT du Play+), tours de DMA I2S (64 trames)
  quand la réserve a de la place et que le bloc suivant est calculé, TIM14 (horloge du séquenceur, écran) au compte des
  trames calculées, TIM2 s'il est en marche. L'interruption audio ne fait que recopier la réserve (1024 trames, ~23 ms).
  **Piège trouvé** : sur la LXR-02, le son n'est PAS calculé sous interruption (TIM2 ne tourne que pendant les
  sauvegardes, `USE_INTERRUPT_ONLY_DURING_SAVE_PROJ`) mais par `soundengine_process()` dans la boucle principale ; et
  l'horloge du séquenceur est `systick_ticks` (TIM14, 4 kHz). Première version (calcul dans l'interruption audio) :
  50 % de sous-alimentation ; version actuelle : zéro en régime établi au virtuel.
  Écran : le LCD 2 x 16 (HD44780 décodé sur ses broches, caractères faits main compris) dessiné en points, VOICE / PERF /
  LOAD / SAVE au-dessus, SHIFT / PLAY / REC / COPY en dessous (allumés comme leurs LED). LED des boutons de la LXR sur
  les pads de la matrice (pas rouges, voix jaunes, OSC… bleus, BAR verts ; éteints en faible). Potards 1-4 (sans fin à
  deux curseurs sur la LXR) : un cran = 2,5° jusqu'à ce que la LXR compte un cran ; faders : valeur absolue (pleins au
  départ) ; potard 5 = VOLUME (analogique sur la LXR : ici le gain de sortie, 75 % au départ). Prises : seules celles du
  DAC2 « branchées » (la LXR y envoie toutes les voix) ; on additionne les deux DAC. Carte SD : `card.img` (FAT 2 Mo, les
  64 premiers kits d'usine de la LXR-02 dans /PROJ00, depuis Elixir `assets/kits/factory`) dans `/Guests/LXR-02/`,
  gardée en RAM, réécrite en entier 2 s après la dernière écriture de la LXR (bande SAUV). MIDI : pas encore (les octets
  sortants sont jetés). `vdev_own_lxr02` 11/11 (démarrage « Sonic Potions / LXR2 Drums V 1.7 », carte lue, écran,
  encodeur, POT1, pas + PLAY : LED et son, zéro sous-alimentation en régime). **Pas encore sur la machine.** À
  surveiller là-bas : la charge (le calcul de la LXR prend ~50 % d'un 216 MHz avec TCM ; ici SDRAM avec cache), la
  réserve (bande SOUS), la sauvegarde de 2 Mo (bloque l'écran de la LXR ~1-2 s, le son continue).
- **30/11, fin de matinée : carte de la LXR à 6 Mo, sauvegarde par morceaux.** En répondant au propriétaire : avec le
  son calculé dans la coroutine, la réécriture de toute la carte (2 Mo, un seul `file_write` depuis tick) **coupait le
  son** pendant l'écriture (corrigé ici, je lui avais dit l'inverse). Maintenant : `card.img` (6 Mo, ~20 projets de
  ~250 Ko : 64 kits, 64 patterns, songs) n'est jamais réécrit ; les morceaux de 32 Ko touchés par la LXR sont écrits
  dans `segNNN.bin`, un par tour de boucle, 1 s après sa dernière écriture, la réserve de son passant de 1024 à 2048
  trames (46 ms) avant chacun ; `seg.id` = empreinte (FNV) du card.img d'origine, les morceaux ne sont relus que si
  elle correspond. Mémoire de l'invité : 7,2 Mo sur 8. `vdev_own_lxr02` : SAVE + PROJECT (pas 11), clic, clic, puis
  relance de l'invité : carte en RAM identique.
  Vu au test : une sauvegarde de la LXR pouvait couper le son ~130 ms (pas nos écritures : 1 ms chacune au virtuel,
  zéro trame perdue) : quand le firmware attend dans HAL_Delay (message « Saving… »), sa boucle ne calcule plus le
  son. Maintenant, dans HAL_Delay, la carte calcule à la place de TIM2 (sauf si soundengine_process tient son verrou :
  TIM2 en marche sans son interruption). Nouvelle bande RES : réserve de son la plus basse de la dernière seconde (ms).
  `vdev_own_lxr02` 14/14, zéro trame perdue du démarrage à la fin (sauvegarde comprise).
- **30/11, après-midi : Elixir en invité, et une « Bibliothèque » dans la page de câblage.** Demande du propriétaire.
  1. **Elixir** (dmajka/elixir `243d14a`) comme Skiff : son émulateur web (`web/emu/elixir_web.c`) compilé contre le
     Play+ (`guest/felucca_build.py elixir`, `guest/elixir/plat_elixir.c`, en-têtes de son `tools/gen.sh`), 1,1 Mo,
     flash de 1 Mo gardée en morceaux. Matrice par défaut = la disposition de Skiff (`docs/correspondance/elixir.json`) en
     attendant celle du propriétaire. `vdev_own_elixir` : écoute de D1 (SHIFT = OCT− + blanche 1), pas + PLAY : du son.
  2. **Page de câblage** : Elixir ajouté (rôles d'après son manuel : OCT− = SHIFT, OCT+ = COPY ; noires 1-7 pistes,
     8-11 mesures ; combinaisons SHIFT + …), et la **capture de son écran** prise sur l'invité au Play+ virtuel.
  3. **Bibliothèque Elixir** : sur le FM-1, sa page Library parle au firmware en SysEx par l'USB (`library.c`). Ici
     l'invité lit `/Guests/ELIXIR/import.ktlb` (son format de sauvegarde de bibliothèque, place 255 = « première libre,
     pas de doublon de nom » : notre ajout) et `import.ktbk` (projets), 2 s après le lancement, et les passe message par
     message au même code (`web_lib_in`, comme son émulateur) ; puis « DONE » et `import.log`. Nouveau crochet
     `WA_TICK(now)` dans `webapi_pgi.h`. Test : les 32 kits Hrtl (DLC, UNTZ) entrent, la flash est réécrite.
  4. **Banque de samples LOOM-8** : depuis LOOM 0.8 ses sons d'usine (kits, instruments) sont DANS la banque de
     samples (trois fenêtres de flash, 216 Ko), et notre `plat_data` rendait 0 : les kits jouaient sans eux. Maintenant
     `bank_boot()` : `/Guests/LOOM-8/samples.bin`, sinon la banque d'usine intégrée (`loom_samples.py build … factory`,
     `bank_blob.S`). `vdev_own_loom_bank` : 12 entrées sans fichier, 16 (4 breaks) avec.
  5. **La partie « Bibliothèque » de la page** (Elixir et LOOM-8 choisis) : un .zip à décompresser à la racine de la carte
     (le téléchargement des pages n'accepte pas .ktlb / .bin). Elixir : packs Hrtl intégrés, .SND, dossiers de projets
     LXR-02, .ktlb / .ktbk / .ktp. LOOM-8 : sons d'usine, 4 breaks, WAV / AIFF / MP3 / FLAC, fréquence auto ou fixe ;
     le code de banque est `loom_samples.js` de LOOM-8 (MPL-2.0) : vérifié sous Node, image identique octet pour octet à
     `loom_samples.py` (breaks + usine, usine seule, un WAV à moi). Source de la page hors git : `/home/claude/mapper/`
     (`index.html`, `src/library.js`, `src/loom_samples_core.js`).

### 30/11/2026 (après-midi) — LXR-02 : couleurs des pads et outil Peindre

Demande : peindre les pads dans la page de câblage LXR, deux états par pad (allumé / éteint), chacun avec couleur et
luminosité, pré-remplis avec les couleurs déjà choisies.

- **Invité** (`guest/lxr02/board.c`) : tables `col_on` / `col_off` par pad (160), `colors_default()` (couleurs de
  famille, éteint = 8 %), `leds_out()` n'envoie que les pads qui changent (`pad_last`). Un mini lecteur JSON (sans libc
  de parsing, objets plats seulement) lit `/Guests/LXR-02/map.json` au lancement : câblage (`links`) et `pad_colors`.
  Le câblage compilé reste la base ; bande MAP (`int` / `SD` / `err`). `build_lxr02.py` compile aussi `pad_colors`.
- **Page** « Câblage LXR-02 → Play+ » : outils Câbler / Peindre / Gommer ; peindre = clic ou glisser, clic droit =
  pipette, boutons de famille, « Tout remettre par défaut » ; un pad montre son allumé en haut, son éteint en bas ;
  `pad_colors` dans le JSON (tous les pads reliés ou peints, `painted` dit lesquels ont été peints), relu à l'import ;
  Annuler couvre aussi la peinture. Corrigé : le chemin affiché est `/Guests/LXR-02/map.json`. Vérifié sous jsdom.
- **Test** `vdev_own_lxr02` 18/18 : map.json lu (MAP = SD), pas 1 peint éteint bleu 50 % = 0x00007F, posé vert 100 %,
  pas 5 non peint = défaut (0x140300).
- À voir sur la machine : rendu réel des luminosités faibles (les LED du Play+ ne sont peut-être pas linéaires).

### 30/11/2026 (15 h) — Pages de câblage : sélection de zone des pads

Les deux pages (« Câblage LXR-02 → Play+ » et « Câblage firmware → Play+ » des invités FM-1) ont un outil « Couleurs
des pads » : glisser un rectangle sélectionne les pads (Maj ajoute, Alt retire, Maj+clic bascule un pad), raccourcis
Tous / Reliés / Peints / Inverser / Vider, Échap, Ctrl+A, Suppr ; chaque réglage changé s'applique aussitôt à la
sélection en gardant les autres réglages des pads ; clic droit = pipette. LXR : en plus, sélection par famille et case
« Éteint = couleur de l'allumé ». FM-1 : nouvelle luminosité par pad, intégrée à la couleur exportée (`color`, que
lisent déjà les invités, donc rien à reconstruire) ; la couleur pleine et le niveau sont gardés dans `base` / `level`
pour la relire. Gommer est remplacé par « retirer la couleur / par défaut » sur la sélection. Vérifié sous jsdom.

### 30/11/2026 (16 h) — LXR-02 sur la machine : écran noir au lancement, trouvé

- Retour machine : écran du Play+ entièrement noir (bandes comprises) dès le lancement de la LXR ; son et pads
  marchent, quelques craquements. Elixir (même zone de 8 Mo) s'affiche. Le virtuel est normal.
- Écarté au virtuel : accès directs aux périphériques (crochet Unicorn sur 0x4000_0000-0x5FFF_FFFF et
  0xE000_0000-0xE00F_FFFF pendant tout le test : seul CYCCNT, `LXR_PERIPH=1` dans `vdev_own_lxr02`), coupures
  d'interruptions (un seul cpsid, rendu), zone mémoire (variante de carte 2 Mo aussi noire ; l'état d'Avrek OS est en
  0x20048A10).
- Diagnostic sur la machine (`diag.txt` de l'invité) : la boucle d'Avrek OS tourne (~500 passages/s), la LXR rend la
  main en < 4 ms, Avrek OS envoie 6 images/s : l'écran lui-même avait décroché.
- Cause : `init` lisait card.img (2 à 6 Mo) et jusqu'à 192 morceaux d'un coup, la boucle bloquée plusieurs secondes.
  Correction : `card_load_step` depuis tick (64 Ko par passage, empreinte au fil de l'eau, puis seg.id, puis un
  morceau par passage), firmware démarré ensuite, image « CHARGEMENT nn % ». Confirmé sur la machine : l'écran marche.
- Craquements : le diagnostic lui-même (écriture de diag.txt + own.bin : jusqu'à 72 ms de boucle bloquée, réserve de
  23 ms ; le tempo de la LXR suit le son calculé). Diagnostic maintenant seulement avec `diag.on`.
- Leçon pour tous les invités : ne jamais bloquer la boucle d'Avrek OS plus que quelques dizaines de ms (init compris).
- `vdev_own_lxr02` 18/18 (attente de la fin du chargement).

### 30/11/2026 (18 h) — LXR-02 : écran noir, deuxième cause (disposition en mémoire), réglé sur la machine

- Après le chargement par bouts : écran OK avec la carte de 2 Mo, noir avec 6 Mo (sauf une fois, avec le diagnostic
  qui décalait la disposition). Différence : avec 6 Mo, la pile du firmware (fw_stack, 96 Ko), le tas de newlib et
  FX_BUFFER se retrouvaient vers 0x81EB0000-0x81EF0000. Les interruptions d'Avrek OS / de Polyend tournent sur cette
  pile pendant que la LXR a la main (vu au virtuel : `LXR_PERIPH=2` dans `vdev_own_lxr02` relève qui d'autre que
  l'invité touche la zone ; seules ces trames d'interruption, la copie de l'image et les lectures de fichiers).
  Pourquoi ces adresses gênent la machine : pas établi (le virtuel ne le montre pas).
- Correction : `card` dans la section `.lxrcard`, placée en dernier par `lxr02.ld` ; pile, tas, FX_BUFFER, fb
  retrouvent les adresses basses de la version 2 Mo. Confirmé sur la machine : « ça marche super bien ».
- Règle pour les invités de la zone de 8 Mo : garder pile, tas et tampons dans le bas de la zone, les gros tableaux
  de données (carte...) en haut. `diag.txt` note aussi les maxima depuis le lancement (tranche, tick).

### 30/11/2026 (soir) — CHIP à la place de DIRT (0.10.0)

- Cartographie de DIRT au virtuel : vtable des voix 0x6008c830 (chaîne « DIRT » 0x60142934, code 0x601417f4..
  0x60143349) ; case 2 événements [type, canal, note, vélocité] (4 note, 5 fin), case 3 réglage (objet, id, pointeur
  sur la valeur), case 4 rendu (sorties G/D de 128 flottants en pile +4/+8 ; une sinusoïde écrite là sort du Play+),
  case 6 voix active (octet +0x140). Ordre des réglages : page Edit de DIRT, potard par potard.
- `chip.c` : Avrek OS fait l'hôte `.psyn` (chargement, relocations, services, métadonnées), en OCRAM 0x20200000.
  L'entrée du plugin est appelée **avant** les constructeurs (comme `PsynLoader.cpp` : ils allouent par l'hôte).
- `/avrek.txt` passe à 2 caractères (toucher, DIRT) ; `vdev_own_touch` mis à jour (« 10 »).
- Piège : l'OCRAM garde son contenu au redémarrage à chaud → l'état de chip.c est effacé quand le réglage est
  « d'origine ».

### 30/11/2026 (22 h) — ChoralRoot : page de câblage et invité

- Demande : l'outil de mapping de ChoralRoot avec les captures (pop-ups compris), et préparer l'intégration.
- L'émulateur web de ChoralRoot est retiré ; son émulateur Mac (`tools/emu`) a un mode sans fenêtre avec scripts et
  captures : compilé pour Linux (SDL2, `os/lock.h` et MIDI bouchés), 122 écrans en 4 s (`guest/choralroot/captures`).
- Invité : la moitié firmware de cet émulateur (`emu_fw.c`) + notre couche (`plat_choralroot.c`) + `webapi_pgi.h`.
  Compilé du premier coup (3,7 Mo dans la zone de 8 Mo). Racine C4 = pad 7,4 pour le test du son.

### 30/11/2026 (23 h) — FM-1 SID : page de câblage et invité

- fm1-sid n'a pas d'émulateur en C (son émulateur web exécute le binaire du FM-1) ; il a un module fm1-dock propre
  (`hb_module_t` : init, render, ui, draw). On a refait l'hôte d'fm1-dock (`guest/fm1sid/hbhost.h`) : le même code sert
  au Play+ et au banc de captures sur PC (temps simulé, scripts). reSID 0.16 pris dans fm1-dock (zimmers.net hors
  d'atteinte). `felucca_build.py` : `units` et `cxx.files` / `cxx.rt` pour ça.

### 01/12/2026 — menu : plus de 16 invités, réglage « Valeurs de debug » (0.10.1)

- FM1SID absent du menu sur la machine : `og_scan` s'arrêtait à MENU_MAX = 16 .pgi, dans l'ordre du dossier FAT (celui
  des copies) ; le dernier copié tombait dehors. MENU_MAX 40 (la structure du menu est sur le tas), tri alphabétique.
- Réglage « Valeurs de debug » : masque CPU, PIC, le dernier bouton, et les paires de bandes CALC et MAP (et celle
  d'après CALC en Pot7, le diagnostic de CoralFlower) ; les noms des potards restent. `/avrek.txt` : 3 caractères.
- Les tests qui comptent les entrées du menu ou lisent la structure du menu (`vdev_own_maj` : décalages) suivis.

### 01/12/2026 — 0.10.2 : « masquees » vide les bandes entières

- Retour machine sur 0.10.1 : avec « masquees », du texte restait (les noms des potards, gardés exprès). Le
  propriétaire voulait les bandes vides : plus aucune paire, sauf les cases de droite de LOOM (de vrais réglages).

### 01/12/2026 (soir) — PO12

- La page de câblage gagne un appareil non FM-1 : le PO-12, sur la capture du site (reconstruit en local depuis
  ulnd/po-12 : le site en ligne est hors d'atteinte d'ici), contrôles aux positions des éléments de la page, 10
  combinaisons proposées pour le portage. Le propriétaire a fait le câblage.
- `guest/po12/po12.c` : invité natif (pas de firmware FM-1 derrière), qui lit ce câblage (même format JSON que les
  autres, `map.json` sur la carte prioritaire). Patterns au format JSON du site.

### 01/12/2026 (soir) — PO12 : le vrai LCD du site

- Remarque du propriétaire : « tu as tout dans le git, pourquoi inventer ? ». Juste : po-12 est MIT, ses dessins
  sont réutilisables (avec crédit). Le LCD est un afficheur à segments en SVG (classes hidden / visible) : capturé
  segment par segment dans Chrome (site compilé en local, minuteries figées), recomposé en carré, et allumé par
  po12.c avec les règles des composants du site. Piège : l'hôte garde le pointeur de l'image et lit plus tard
  (og_flush) : une image entière (240 x 240) est nécessaire, pas des tranches.

## 01/12/2026 — PO12 : ni image ni son sur la machine

- Constat (machine) : PO12 chargé depuis le menu, écran sans image, aucun son. Le Play+ virtuel passait 7/7.
- Cause probable : PO12 était lié en OCRAM (0x20200000), 472 Ko sur 512 : le plus gros invité OCRAM jamais
  chargé. Le vide de l'OCRAM n'a été mesuré que sur le Play+ virtuel (entrée du 25/11) ; sur la machine,
  l'officiel en utilise peut-être une partie, ou les grosses données y tombent mal.
- Correctif : `build_po12.py` lie maintenant en SDRAM à 0x81E00000 (`guest/loom/loom.ld`, comme LOOM et
  Felucca, déjà validés sur la machine). Image 294 Ko, mémoire totale 478 Ko sur 2 Mo.
- Ajout d'un diagnostic à la demande (`/Guests/PO12/diag.on` → `diag.txt` toutes les 2 s : compteurs
  tick / audio / event / draw, crête audio), pour trancher vite si le souci persiste.
- `vdev_own_po12` : 7/7.

## 01/12/2026 (soir) — PO12 : écran noir, fonctions du guide TE, volume (Avrek OS 0.10.3)

- Retour machine (PO12 en SDRAM) : écran noir ; `diag.txt` : tick 5 M, audio 28 942, event 723, draw 2518, crête 46 713.
  Donc l'invité tourne, reçoit les pads, dessine, et le son **sature** (crête > 32767).
- Écran : l'hôte ne refait la liste d'affichage (og_draw) que si aucun envoi eDMA n'est en cours, or og_flush relançait
  la suite de rangées dès la fin de la précédente : un invité qui change beaucoup de rangées garde l'eDMA occupé en
  permanence. Le Play+ virtuel ne le voit pas (son eDMA finit tout de suite). Correctifs : og_flush cède la place à
  og_draw quand une image est due (0.10.3) ; PO12 ne dessine et n'envoie plus que si un segment du LCD a changé.
  **Hypothèse, pas prouvée** : le diagnostic lit maintenant aussi l'état de l'écran côté hôte (h_frames, h_bitmap,
  h_dma_busy, h_pend..., struct own relue via cfw_ram, décalages de own.h en 0.10.2) pour trancher si ça reste noir.
- Son : volume général (potard 1 = knob:0 par défaut, BPM + numéro 1..16), gain 0,55 x volume, écrêtage doux.
- Fonctions refaites d'après teenage.engineering/guides/po-12 (voir guest/po12/README.md) : numéro = joue et choisit ;
  SOUND / PATTERN tenus (plus de bascule) ; WRITE au relâché ; enregistrement en direct ; verrous A / B ; chaîne ;
  copie WRITE + PATTERN ; ✱ + PATTERN efface ; BPM + A swing, BPM + B tempo 60..240 ; re-trig ; 16 effets FX.
  Données en plus : `/Guests/PO12/po12x.bin`. Page de câblage : rôles PO-12 mis à jour.
- `vdev_own_po12` 27/27 (état lu dans la mémoire de l'invité par les symboles de po12.elf), `vdev_own_loom` 58/58,
  `vdev_own_debug` 7/7.
- (soir, 2e diag) h_bitmap 1, h_pend 0, h_dma_off 1 (envoi bloquant), h_frames 1777, fb beige (px0 63419) : l'image
  est envoyée et affichée, écran noir quand même. Hypothèse : la RAM de l'écran est effacée après le 1er envoi et
  PO12 à l'arrêt ne change plus rien, donc rien ne repart. PO12 renvoie maintenant toute l'image chaque seconde
  (bit bas invisible sur la dernière colonne). À confirmer ; si c'est ça, corriger dans l'hôte (renvoyer tout
  après le chargement).
- (19 h) Renvoi chaque seconde : toujours noir. Avec les valeurs de debug visibles : rien non plus (ni bandes) ; LOOM et
  LXR s'affichent avec le même firmware ; Shift + clic depuis PO12 a planté la machine. Donc l'écran entier décroche
  avec PO12 (comme la LXR du 30/11 : boucle bloquée au départ ?). diag.txt mesure maintenant t_init, t_first (1er
  tick : fichiers), t_max, t_draw_max.
- (19 h 15) diag : t_init 1, t_first 28, t_max 92, t_draw_max 5 ms : pas de boucle bloquée. Pas trouvé.
  Essais par /Guests/PO12/test.txt (lettres) : N jamais d'image (host->screen jamais appelé), R image rouge unie,
  L sans LED, F sans écriture de fichiers.
- (19 h 30) Essais machine : N (aucune image envoyée) → bandes visibles ; R (rouge uni) → rouge un instant puis tout
  noir (bandes comprises) ; L → noir. Pas de dma.on (envoi bloquant, comme LOOM / LXR qui marchent). Donc l'envoi de
  l'image de PO12 fait décrocher l'écran. Rien d'anormal dans la liste d'affichage au virtuel. Essai suivant : A =
  l'image dans .data (adresse basse 0x81E4B768, comme la correction de la LXR du 30/11).
- (19 h 45) Essai A (image à 0x81E4B768) : l'image se dessine une fois, très brièvement, puis tout disparaît. Ce n'est
  donc pas l'adresse. **État** : PO12 tourne (son, pads, fonctions du guide OK sur la machine), écran noir après la
  1re image. Ce qui est établi : aucune image envoyée (N) → l'écran d'Avrek OS reste bon ; dès que l'image de PO12
  part (envoi bloquant, flush_blocking), la 1re image s'affiche puis l'écran entier décroche ; LOOM / LXR (même
  chemin) marchent ; pas de boucle bloquée (t_max 92 ms) ; liste d'affichage normale au virtuel.
  **Suite (nouvelle séance)** : instrumenter l'hôte sur la machine (diag écrit par Avrek OS : REG_CMD_READ /
  REG_CMD_WRITE de l'EVE (0xFFF = faute du coprocesseur), REG_ID, fw_eve_idle, rangées envoyées par image, durée de
  flush_blocking) ; comparer PO12 et LXR ; essayer aussi un PO12 qui n'envoie l'image qu'une fois (sans renvoi
  chaque seconde) et un qui l'envoie par petites bandes comme LOOM.
- (19 h 50) Avec `/Guests/dma.on` : l'image de PO12 tient environ 1 s puis noir, soit l'âge du 1er renvoi complet
  (bit bas de la dernière colonne). Renvoi chaque seconde coupé (sauf essai U) pour voir si l'image tient.
- (20 h) **PO12 s'affiche sur la machine** avec `/Guests/dma.on` et sans renvoi complet : l'image tient, en lecture
  aussi ; de brèves lignes verticales (glitch) de temps à autre pendant la lecture. Restent pour l'hôte : (1) sans
  dma.on (envoi bloquant), l'image de PO12 décroche l'écran ; (2) un renvoi des 240 rangées d'un coup faisait aussi
  décrocher en DMA ; (3) les lignes verticales. LOOM / LXR n'ont aucun des deux premiers soucis : chercher ce qui
  diffère (PO12 envoie ses 240 rangées d'un bloc à chaque changement de beaucoup de segments).

## 01/12/2026 (20 h) — Avrek OS 0.10.4 : réglage « DMA ecran »

- Menu : dernière entrée « DMA ecran : oui / non (ou /Guests/dma.on) », 4e caractère de /avrek.txt. DMA de l'image
  des invités si le réglage est sur oui OU si /Guests/dma.on existe (inchangé). `struct own` : `opt_dma` après
  `opt_dbg_off` (les décalages lus par le diagnostic de PO12 ne bougent pas).
- Tests mis à jour (une entrée de plus, /avrek.txt sur 4 caractères) : vdev_own_debug 9/9 (réglage → dma_off 0),
  vdev_own_touch 5/5, vdev_own_chip 11/11, vdev_own_maj 8/8.

## 01/12/2026 (21 h) — PO12 : l'affichage est aléatoire

- 0.10.4 + dma.on : noir (diag : h_dma_off 0, h_dma_chk 4, h_bitmap 1 : le DMA marche, l'image est en RAM_G). Retour
  à 0.10.3 sans dma.on ni test.txt : noir aussi. L'image vue « avec dma.on » à 20 h était donc un coup de chance :
  la panne est intermittente (une course, pas le DMA, pas 0.10.4).
- Branche `wip/eve-diag` (pas fusionnée) : 0.10.5, Avrek OS relit les registres de l'EVE (REG_ID, FRAMES, PWM,
  CMD_READ / WRITE (faute du coprocesseur), GPIO, début de RAM_DL et de l'image) dans /Guests/eve.txt si
  /Guests/eve.on existe. **Plante au virtuel** (instruction illisible en 0x60180a0c pendant vdev_own_po12) : à
  comprendre avant de le donner (pile ? relevé pendant une transaction de l'écran ?).
- (21 h 40) Relevés 0.10.6, PO12 contre LOOM : registres de l'EVE identiques (ID 7C, pas de faute, PWM 128, GPIO 83),
  **même liste d'affichage**, l'image est en RAM_G (PO12 beige f7bb, LOOM sombre 18e4). L'écran dessine donc
  l'image de PO12, et la dalle reste noire. Piste : une image claire plein écran (beige, rouge uni) fait décrocher la
  dalle (alimentation ?), les invités à fond sombre (LOOM, LXR, bandes seules) marchent. Essais : test.txt D (thème
  sombre), M (beige à moitié).
- (21 h 50) **Cause trouvée, confirmée sur la machine** : avec les couleurs inversées (essai D), l'image de PO12
  tient. Une image claire sur tout l'écran fait décrocher la dalle du Play+ (l'alimentation ne suit pas ; l'EVE, lui,
  continue de dessiner normalement : rien ne se voit dans ses registres). PO12 : thème sombre par défaut (test.txt
  B = beige d'origine, M = atténué).
- **Règle pour tous les invités** : pas de grandes surfaces claires ; fonds sombres. Tonic (luminosité moyenne de
  son image au virtuel : 169 / 255, écran « abîmé » sur la machine) a sans doute le même souci : à reprendre avec
  une palette sombre. Piste pour l'hôte : mesurer la luminosité moyenne de l'image et l'atténuer au-delà d'un seuil.
