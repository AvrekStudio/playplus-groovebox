/* guest/lxr02/board.h : interface interne de la carte Play+ de la LXR-02 (entre hal.c et board.c).
 * Le firmware ne l'inclut jamais : il ne voit que les en-têtes de ST et shim/lxr_board.h. Code à nous (AvrekStudio). */
#ifndef LXRPP_BOARD_H
#define LXRPP_BOARD_H
#include <stdint.h>
#include "stm32f7xx_hal.h"

/* horloge de la LXR-02 (216 MHz) : les valeurs que la HAL rend au firmware */
#define LXR_HCLK 216000000u

void lxr_board_idle(void);                   /* attente du firmware (HAL_Delay) : rend la main au Play+ */
void lxr_board_systick_started(void);
void lxr_board_timer_changed(TIM_TypeDef *tim);
void lxr_board_i2s_started(I2S_HandleTypeDef *h, const uint16_t *buf, uint16_t size);
void lxr_board_adc_started(uint16_t *buf, uint32_t len);
void lxr_board_spi_receive(uint8_t *data, uint16_t n);
void lxr_board_spi_transmit(const uint8_t *data, uint16_t n);
uint32_t lxr_board_rng(void);
uint32_t lxr_board_sd_blocks(void);
int lxr_board_sd_read(uint8_t *buf, uint32_t block, uint32_t n);
int lxr_board_sd_write(const uint8_t *buf, uint32_t block, uint32_t n);
GPIO_TypeDef *lxr_gpio_access(GPIO_TypeDef *port);

#endif
