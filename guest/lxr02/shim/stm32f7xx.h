/* guest/lxr02/shim/stm32f7xx.h : trouvé AVANT le stm32f7xx.h de ST (chemin d'inclusion), par tous les fichiers du
 * firmware de la LXR-02 compilés pour le Play+. Code à nous (AvrekStudio), idée reprise de lxr02-recomp
 * (gregsadetsky/lxr02-recomp, 2.engine/shim : même principe, autre code).
 *
 * 1. l'en-tête de la puce de ST (types, constantes, *_BASE) ; il inclut core_cm7.h, et c'est notre copie générée
 *    (build/gen/core_cm7.h, guest/lxr02/build_lxr02.py) qui est trouvée : SCB, NVIC, SysTick, DWT, FPU… y sont des
 *    variables en RAM. Sans ça, SCB_EnableDCache() du main() de la LXR invaliderait le cache du Play+ (plantage), et
 *    ses écritures dans NVIC / SysTick toucheraient les vrais registres du Play+ ;
 * 2. lxr_remap.h (généré) : chaque périphérique de la puce (GPIOE, TIM2, USART3…) devient une variable en RAM, que
 *    notre carte (board.c) lit et écrit ;
 * 3. lxr_board.h : l'interface de la carte (remplace les attentes actives de delay.h) ;
 * 4. le vrai stm32f7xx.h de ST (son en-tête de puce est déjà inclus : seules ses macros et stm32f7xx_hal.h suivent).
 * Aucun fichier du firmware n'est modifié. */
#ifndef LXRPP_SHIM_STM32F7XX_H
#define LXRPP_SHIM_STM32F7XX_H
#include <stm32f765xx.h>
#include "lxr_remap.h"
#include "lxr_board.h"
#include_next <stm32f7xx.h>
#endif
