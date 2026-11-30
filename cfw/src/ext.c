/* En-tête de la région ext d'Avrek OS (0.8.0, 30/11/2026) : de nouveaux enregistrements HEX après la fin de l'image
 * officielle (0x60190a64), à 0x60190B00, 64 Ko au plus (target.json, clé « ext » ; même place que FreePlay sur le
 * Play+ 1.3.0, déjà éprouvée sur de vraies machines). Le build y écrit la longueur et la somme des mots qui suivent ;
 * la caverne vérifie les trois (own.c, ext_ok) avant d'appeler quoi que ce soit ici : si la région manquait, le Play+
 * d'origine tourne sans nos fonctions (chroma, pool) au lieu de planter. Étude : docs/analyses/place-code.md. */
#include "cfw.h"
#include "target.h"

__attribute__((section(".ext_hdr"), used)) const u32 cfw_ext_header[3] = {CFW_EXT_MAGIC, 0, 0};
