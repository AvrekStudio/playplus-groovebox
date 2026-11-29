# Place pour notre code sur le Play+ d'origine (étude du 29/11/2026, nuit)

Demandée par le propriétaire après 0.7.9 : la caverne de 16 Ko est pleine. Rien n'est codé ici : c'est l'étude
avant de choisir.

## Où on en est

- Notre code va dans la **caverne** `0x6018CA40..0x60190A40` (16 Ko de zéros dans l'officiel). Elle est pleine :
  0.7.9 n'y est entré qu'en retirant le redessin pad à pad de la sortie de chroma et nos relais toucher / encodeur.
- Ce qui l'occupe (tailles du build 0.7.9, `.text`) : `own.c` 6,4 Ko (boucle, menu d'allumage, retour au menu),
  `own_guest.c` 6,8 Ko (chargeur et services des invités : LOOM...), `piste.c` 3,6 Ko (chroma), `pool.c` 0,6 Ko.
  Les fonctions du Play+ d'origine (chroma, pool) ne pèsent donc que ~4 Ko : c'est le lanceur qui prend la place.
- Ce qui attend : volume de pré-écoute, option potards tactiles, lignes du menu Settings, Action et Chance de piste,
  plus tard les moteurs de son (Braids : ~102 Ko de code et de tables, `docs/analyses/braids.md`).

## Les trois voies

### 1. Du code mort de l'officiel (~13 Ko)

`cfw/tools/deadcode.py PlayPlus_v1.3.0.ppf 0x60030000` trouve `0x6017a250..0x6017d77c` (13,6 Ko) et
`0x60176268..0x6017682c` (1,5 Ko). **Mais** ces deux plages sont dans la zone `0x6017625C..0x6018A74C` que
l'officiel recopie en ITCM au démarrage (code rapide, exécuté à `0x8 + ...`, pas depuis la flash) : les appels y
visent l'adresse ITCM, que l'outil ne voit pas forcément. À vérifier fonction par fonction avant d'y écrire, et il
faudrait aussi écrire à l'adresse ITCM. **Dépannage seulement.**

### 2. La région ext, après la fin de l'image (64 Ko tout de suite)

- De nouveaux enregistrements HEX après la fin de l'image (`0x60190a64`). Notre outil le gère déjà
  (`target.json`, clé `ext` : `at`, `limit`, `after`, `magic`, `sources`) ; le code de la caverne vérifie un en-tête
  et une somme (`cfw_ext_ok()` chez FreePlay) avant d'appeler quoi que ce soit dedans : si un jour les
  enregistrements manquaient, on retombe sur le comportement d'origine au lieu de planter.
- **Déjà éprouvé sur de vraies machines** : FreePlay (`~/freeplay`, cible `playplus-1.3.0`) met la plupart de ses
  fonctions dans une région ext à `0x60190b00..0x601a0b00` (64 Ko) sur le même firmware 1.3.0, chargée par le
  chargeur de Polyend comme le reste du `.ppf`. Le risque « le Play+ refuse » est donc faible ; une vérification
  sur la machine du propriétaire reste à faire (un octet de la région ext lu et affiché au menu Avrek OS).
- Plafond : 64 Ko est le choix de FreePlay, pas une limite connue. La flash fait 8 Mo [H] et l'image finit vers
  1,6 Mo : bien plus est sans doute possible, à confirmer (taille réelle de la flash, ce que le chargeur accepte).
- Inconvénients : chaque nouvelle version demande toujours de flasher le `.ppf` ; la vérification croisée `ld.lld`
  est sautée quand il y a une région ext (le vérificateur principal reste).

### 3. Un module chargé depuis la carte SD en mémoire vive

- Nos fonctions du Play+ d'origine dans un fichier sur la carte (comme les `.pgi` des invités), chargé au démarrage
  par un petit chargeur dans la caverne, appelé par une table de fonctions (installer le listener, tick, LED,
  boutons...) et appelant l'officiel par une table de services.
- **Où le mettre** : pas en SDRAM (sous le Play+ d'origine, elle porte la mémoire des samples, 27 Mo, et le tas de
  Polyend). L'**OCRAM** (`0x20200000`, 512 Ko, exécutable : auto-test « exécution OCRAM ok ») : **entièrement à
  zéro sous le Play+ d'origine** au virtuel, après démarrage, chargement de samples et lecture
  (`cfw/tests/probe_ocram.py`). À confirmer sur la machine (l'USB audio, non simulé, pourrait s'en servir).
- Avantages : 512 Ko, et une mise à jour de nos fonctions = remplacer un fichier sur la carte, sans reflasher.
- Inconvénients : un vrai chantier (format, chargeur au démarrage, table de services, que faire si le fichier
  manque), et la carte doit être lue avant que nos crochets servent.

## Recommandation

1. **Tout de suite : la région ext (voie 2).** Éprouvée par FreePlay sur la même version, déjà dans l'outil,
   64 Ko (4 fois la caverne) sans nouveau mécanisme. On y déplace `piste.c` et `pool.c`, puis les réglages et le
   reste ; la caverne garde le lanceur et les crochets. Première livraison : une version qui affiche au menu
   Avrek OS « ext ok » pour vérifier sur la machine.
2. **Plus tard, pour les gros morceaux (moteurs de son)** : la voie 3 (OCRAM depuis la carte), ou une région ext
   plus grande si la flash le permet. À décider quand on y sera, avec la mesure de vitesse OCRAM / flash / SDRAM
   (`docs/PLATEFORME.md`, « à mesurer »).
3. La voie 1 reste un dépannage.

Ce qui change par rapport à ce que j'avais conseillé le 29/11 au soir (voie 3 d'abord) : je ne savais pas encore
que FreePlay utilise déjà une région ext sur le Play+ 1.3.0 ; c'est le chemin le plus court et le moins risqué.
