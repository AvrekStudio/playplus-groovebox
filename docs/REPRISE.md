# Reprendre le projet sans mémoire (pour une autre session de Claude)

*Écrit le 27/11/2026, à tenir à jour à chaque séance (avec `JOURNAL.md`). Si tu lis ceci sans souvenir des
échanges : tout ce qu'il faut est ici ou pointé d'ici. Lis dans l'ordre : ce fichier, `CLAUDE.md`, l'« État actuel » de
`JOURNAL.md`, puis `PLATEFORME.md` et `LOOM.md` pour le grand projet.*

## Le propriétaire et la façon de travailler

- AvrekStudio, francophone : **réponds et documente en français**. Il teste sur sa vraie machine (Polyend Play+) et
  rapporte ce qu'il voit (chiffres de la bande latérale, photos). Il n'est pas développeur : explique simplement.
- Il veut le travail fait, pas des questions : agir, tester au virtuel, livrer les fichiers, puis dire quoi essayer.
- Rien ne doit se perdre : **tout passe par git** (branche → PR → fusion), le journal est mis à jour à chaque étape.

## Où sont les choses

| Quoi | Où |
|---|---|
| Le dépôt | `AvrekStudio/playplus-groovebox` (**public**). Cloner dans `~/playplus-groovebox`, puis `scripts/setup.sh` |
| Fil rouge, décisions, pièges | `docs/JOURNAL.md` (entrées datées, les plus récentes en bas ; « État actuel » en haut) |
| La plateforme (matériel, mémoire, son, écran…) et le grand projet | `docs/PLATEFORME.md` |
| LOOM-8 en détail (architecture, données, séquenceur, moteurs, coûts ; garder / adapter / remplacer) | `docs/LOOM.md` |
| Avrek OS (l'hôte qui remplace l'appli Polyend) | `cfw/src/own.c` (boucle, menu, retour au menu), `cfw/src/own_guest.c` (chargeur, services, écran, son), `cfw/src/pgi.h` (format des invités, ABI) |
| Cible et version | `cfw/targets/playplus-1.3.0-own/` (`target.h` : `CFW_VERSION_STRING`) ; image produite `cfw/build/playplus-1.3.0-own/PlayPlus_AvrekOS.ppf` |
| Les firmwares invités | `guest/` : `loom/` (LOOM-8), `vector37/`, `x0x/`, `tonic/`, la famille Felucca (`felucca_build.py`, `FELUCCA.md`), `banc/` (banc d'essai), `elixir/` (Elixir : sa bibliothèque par `import.ktlb`), `lxr02/` (la LXR-02 d'Erica Synths, compilée par arm-none-eabi-gcc : `guest/lxr02/README.md`) |
| Couches communes des invités | `guest/sdk/` : `felucca_pgi.h` (son sous interruption), `webapi_pgi.h` (émulateurs web ; mode `WA_LOOP`/`WA_ISR`), `mapjson.h` (map.json), `autorep.h` (crans répétés) |
| Matrices de commandes (FM-1 → Play+) | `docs/correspondance/<firmware>.json` ; sur la carte : `/Guests/<NOM>/map.json` |
| La page de câblage (éditeur de matrices) | **artifact claude.ai** « Câblage firmware → Play+ », slug `addd99c8-0ec7-44fe-8103-32bd5e26fee4` (`read_artifact` pour la relire, `publish_files` pour la republier). **Pas dans git** (dépôt public, elle contient des dessins et captures de firmwares GPL). Source : `/home/claude/mapper/` (`index.html` ; partie « Bibliothèque » d'Elixir et LOOM-8 : `src/library.js`, `src/loom_samples_core.js`, insérés dans la page avec les packs Hrtl et la banque d'usine de LOOM en base64) |
| Sources des firmwares tiers | clonés dans `~/src/<dépôt>` à des commits fixés par les scripts de build (LOOM `22d9613` + fm1-base `7337375`, X0X/Tonic `6515e77`, SLOOP `bac9c05`, ORBIT `1dbb77d`, KARMA `1d67ab9`, Jangada `b546675`, Skiff `392c1df`, Melodee `165d177a`, CoralFlower `46790b9`, Hortator `44c9ad4`, LXR-02 `5de79e0`, Elixir `243d14a` pour les kits d'usine). **Jamais modifiés, jamais commités** |
| Firmware officiel | `PlayPlus_v1.3.0.ppf` à la racine du dépôt (fourni par le propriétaire, **jamais dans git**) |

## Règles absolues

- Jamais de firmware Polyend dans git, jamais de `.ppf` patché publié, jamais de code ou de sortie de
  décompilateur de l'officiel recopiés (adresses et notes de comportement : oui).
- Les `.pgi` des invités (GPL / MPL) : **usage personnel**, jamais commités (`guest/.gitignore`), envoyés au
  propriétaire seulement. On ne modifie pas le code des firmwares tiers : toute adaptation va dans nos couches.
- `main` toujours vert ; le build finit sur `Result: **PASS**` ; tout nouveau comportement a un test `vdev_*`.
- Commits : fin de message avec `Co-Authored-By` et `Claude-Session` (lignes données par la session) ; PR créées et
  fusionnées par `gh api` (le GraphQL et l'écriture des étiquettes sont refusés par le proxy de la session).

## Versions (les étiquettes ne peuvent pas être poussées d'ici : les voici par commit de fusion)

| Version | Commit (main) | Statut |
|---|---|---|
| Avrek OS 0.5.3 (envoi écran eDMA réparé) | `35fc67f` (PR #38) | validé sur la machine (avec `/Guests/dma.on`) |
| Avrek OS 0.6.0 (9 firmwares Felucca, zone 8 Mo, menu 16) | `9abcb56` (PR #39) | sur la machine |
| LOOM-8 / X0X rendu 128 trames (fin des craquements) | `eb3f5e3` (PR #40) | validé sur la machine (« plus de crack ») |
| Avrek OS 0.6.1 (retour au menu à chaud, samples écrasés, Jangada, crans répétés) | `334c56a` (PR #42) | **sur la machine du propriétaire** (étiquette locale `v0.6.1-os`) |
| Invités web : écran 60 /s, CALC ; CoralFlower son sous interruption, marge x1,5, flash par morceaux | `b07cfed`..`337fa30` (PR #43 à #48) | livrés, essais en cours |
| Avrek OS 0.6.2 (ABI 5 : fopen/fread, PADX, TOUCH) + banc d'essai | PR #49 (`feat/banc-abi5`) | livré, banc à faire tourner sur la machine |
| Avrek OS 0.6.3 (mise à jour du firmware depuis le menu) | PR #55 (`feat/maj-firmware`) | à confirmer sur la machine |
| Avrek OS 0.6.4 (service backlight, ABI 6) | PR #65 (`feat/systeme`) | à confirmer sur la machine |
| Avrek OS 0.6.5 (bande de droite en cases) | `feat/steps-colonne-globale` | à confirmer sur la machine |
| Avrek OS 0.6.6 (ABI 7 : 5 colonnes, zoom, température) | `feat/layout-5-colonnes` | à confirmer sur la machine |
| Avrek OS 0.7.0 (View : mode « une piste », Play+ d'origine) | `feat/view-piste` | à confirmer sur la machine |
| Avrek OS 0.7.1 (bloc 17-19 éteint ; grille d'origine sans édition des pas) | `feat/view-bloc-eteint` | à confirmer sur la machine |
| Avrek OS 0.7.2 (clavier sonore ; bloc redessiné en sortie, piste gardée) | `feat/clavier-son` | à confirmer sur la machine |
| Avrek OS 0.7.3 (chroma : bug des pads figés, potards sur la piste) | `fix/chroma-fige` | à confirmer sur la machine |
| Avrek OS 0.7.4 (View sans effet hors de la grille : Patterns, Perform...) | `fix/view-pages` | à confirmer sur la machine |
| Avrek OS 0.7.5 (trig preview : pas tenu + Play sur chroma) | `feat/trig-preview` | à confirmer sur la machine |
| Avrek OS 0.7.6 (p-locks en violet ; View sans effet sur la page Audio) | `feat/plock-couleur` | à confirmer sur la machine |
| Avrek OS 0.7.7 (Load Wav directement dans le dossier « pool ») | `feat/pool-racine` | à confirmer sur la machine |
| Avrek OS 0.7.8 (pool : 19 dossiers par type, Load Wav sur le dernier dossier) | `feat/pool-vue` | à confirmer sur la machine |
| Avrek OS 0.7.9 (sample par défaut par piste ; page mutes retirée) | `feat/sample-piste` | à confirmer sur la machine |
| Avrek OS 0.8.0 (région ext : chroma et pool après la fin de l'image ; « ext ok » au menu) | `feat/region-ext` | à confirmer sur la machine (« ext ok ») |
| Avrek OS 0.9.0 (**retour au 1.3 d'origine** + réglage « Toucher potards » ; chroma, pool, ext débranchés) | `feat/retour-1.3` | à confirmer sur la machine |
| Avrek OS 0.10.0 (**CHIP à la place de DIRT**, réglage du menu ; `/Synths/CHIP.psyn` ; `docs/analyses/chip-psyn.md`) | `feat/chip` | à confirmer sur la machine |
| Invité **LXR-02** (firmware officiel d'Erica Synths, non modifié, sur notre carte Play+ : `guest/lxr02`) | `feat/lxr02` | à essayer sur la machine |

## Le fork de LOOM (fusion) — GELÉ depuis le 28/11

**Gelé** : LOOM est de nouveau construit depuis l'original (`guest/loom/build_loom.py`, `~/src/fm1-loom`). Le fork reste
pour mémoire ; on n'y revient qu'avec le document de conception du firmware Play+ (voir JOURNAL, 28/11 22 h 15).


**`AvrekStudio/avrek-loom`** (privé, GPL-3.0, créé le 27/11/2026) : LOOM-8 avec son historique (`upstream` =
charlesvestal/fm1-loom, commit `22d9613`) + notre couche Play+ dans `playplus/` + `PLAYPLUS.md`. C'est là qu'on
modifie LOOM lui-même (fusion, plus d'émulation du FM-1). Ce dépôt-ci reste l'hôte (Avrek OS), les outils, le
Play+ virtuel et la doc. `guest/loom/build_loom.py` construit LOOM depuis le fork (`$AVREK_LOOM`, `../avrek-loom` ou `~/src/avrek-loom`, sinon clone).

## Branches à connaître (hors `feat/...` déjà fusionnées)

- `feat/navigateur-samples` et `archive/navigateur-samples-stash` : un navigateur de samples pour l'appli Polyend,
  abandonné (non testé) ; gardé pour mémoire.

## Où on en est (27/11/2026, fin d'après-midi)

- Le propriétaire utilise Avrek OS 0.6.1 avec LOOM-8 et les invités. Retours en attente :
  - **CoralFlower** : craquements à l'attaque des notes ; dernière version livrée = marge x1,5 + flash par morceaux.
    Ses bandes : CALC (interface), « M » (masquage, ms), « I » (écart entre appels audio, ms ; normal 2,9), « S »
    (voix délestées). Dernières mesures : PIC 82 %, M 0, I 3,5 → l'appel audio part jusqu'à 0,6 ms en retard (vient
    de l'hôte). Si ça craque encore : faire le **son en tâche de fond avec un bloc d'avance** dans Avrek OS.
  - Gel au changement de son (sauvegarde de 1 Mo) : corrigé (morceaux de 32 Ko), à confirmer.
  - Les autres invités (Skiff, Melodee, Hortator, Jangada, X0X…) : pas encore tous essayés.
- **Grand projet** (décisions dans `PLATEFORME.md` §0) : base LOOM (probablement), fusion avec le Play+, aucune
  rétrocompatibilité, pas de MIDI pour commencer, deux moteurs de samples (mémoire / stream), éditeur d'onde.
  Étape 1 en cours : connaître la machine → **banc d'essai** (`guest/banc`, Avrek OS 0.6.2) à faire tourner sur la
  machine, puis remplir `PLATEFORME.md` avec les vrais chiffres.

## Pièges qui coûtent cher (détails dans JOURNAL.md)

- Le Play+ virtuel : premier démarrage d'une image ~10 min ; son compteur de cycles avance **par tranches** (mesures
  de durée sans valeur, sauf `exact_count`) ; l'instantané est pris **après** la prise de main d'Avrek OS ; un fichier
  posé sur la carte après l'instantané n'est vu qu'en le reposant (`mdel` + `sd_put`).
- Les charges mesurées au virtuel sont ~2 fois trop basses.
- Les tests longs dépassent 10 min : les lancer en arrière-plan et attendre leur fin avant de répondre.
- Construire Melodee demande `fonttools` (dans `requirements.txt`).

## Atelier Play+ (doc graphique des fonctions voulues)

Page claude.ai (artifact) où le propriétaire colorie et annote les commandes du Play+ :
slug `70a34878-c0c0-4c00-a65d-4acdafe7a6b9`. Pour lire ses demandes : `db_list` sur ce slug,
collection `notes` (une note = `{ctx, ids, color, title, text, t, maj}` ; ids : `pad:<rangée>:<colonne>`
avec colonnes 16-19 = pads de côté, `knob:0..14`, `btn:<n>` (numéro B du pilote), `enc`, `clic`, `screen`,
`power`, `zone:<id>`), `loom` = liste `{id, com}` des fonctionnalités de LOOM liées avec le commentaire du
propriétaire (ids et descriptions : `loom.js` de la page, tableau `LOOM`)  ; `gest` = gestes cochés (`press` appui, `hold` maintien, `dbl` double appui, `rel` relâchement ; `turn` rotation,
`touch`, `dtouch` double touch pour potards et encodeur), une commande peut avoir une note par geste ; `acts` = liste `{g, fx}` (geste en texte libre → effet), la forme à lire en priorité ; `led` = lumière d'un pad ou d'un bouton (`on` allumé de la couleur, `dim`
faible, `blink` clignote, `off` éteint) ; collection `zones` = rectangles tracés sur
les captures d'écran de LOOM (`{screen, x, y, w, h}` en pixels d'une image 240 × 240, `screen` = nom de
`screens/<nom>.jpg`, captures du manuel de LOOM) ; et le document `meta/contextes` (`list` des contextes ; `partout` = valable dans tous).
Source de la page hors git (dépôt public, captures de LOOM) : `/home/claude/atelier/` (`index.html`, `loom.js`, `screens/`).
