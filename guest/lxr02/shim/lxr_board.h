/* guest/lxr02/shim/lxr_board.h : ce que le firmware de la LXR-02 voit de notre carte Play+ (board.c).
 * Code à nous (AvrekStudio). Les fonctions de Core/Inc/delay.h (attentes actives sur le compteur de cycles DWT) sont
 * sautées par -DDWT_STM32_DELAY_H ; on les fournit ici avec les mêmes signatures. */
#ifndef LXR_BOARD_H
#define LXR_BOARD_H
#include <stdint.h>

uint32_t DWT_Delay_Init(void);
void DWT_Delay_us(volatile uint32_t microseconds);
void DWT_init_nonblock(volatile uint32_t microseconds);
uint8_t DWT_check_nonblock(void);

/* appelé par chaque fonction HAL de la carte (hal.c) : déclenche les interruptions simulées échues (SysTick,
 * TIM14…) et rend la main au Play+ quand la tranche de temps du firmware est écoulée */
void lxr_board_hook(void);

#endif
