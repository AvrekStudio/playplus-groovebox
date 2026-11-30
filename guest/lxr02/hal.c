/* guest/lxr02/hal.c : les corps des fonctions HAL de ST que le firmware de la LXR-02 appelle, sur notre carte Play+.
 * Code à nous (AvrekStudio) ; la liste des fonctions et leur rôle suivent lxr02-recomp (2.engine/platform/hal.c,
 * gregsadetsky, GPL-3.0), qui a montré quelles fonctions le firmware utilise vraiment.
 *
 * Les déclarations, types et constantes restent ceux des en-têtes de ST (inchangés) ; seuls les fichiers .c des pilotes
 * de ST (Drivers/STM32F7xx_HAL_Driver/Src) sont remplacés. Les rappels du firmware (HAL_*_MspInit, HAL_I2S_TxCpltCallback…)
 * restent les siens. Chaque fonction appelle HOOK() : c'est là que les interruptions simulées arrivent, comme sur la
 * machine où elles tombent pendant que le firmware parle à ses périphériques. */
#include <string.h>
#include "board.h"

#define HOOK() lxr_board_hook()

/* ---------------------------------------------------------------------------------------------- cœur, horloges */
__IO uint32_t uwTick;
uint32_t uwTickPrio = (1UL << __NVIC_PRIO_BITS);
HAL_TickFreqTypeDef uwTickFreq = HAL_TICK_FREQ_DEFAULT;

HAL_StatusTypeDef HAL_Init(void)
{
    lxr_board_systick_started();
    uwTickPrio = TICK_INT_PRIORITY;
    HAL_MspInit();
    HOOK();
    return HAL_OK;
}
void HAL_IncTick(void) { uwTick += uwTickFreq; }
uint32_t HAL_GetTick(void) { HOOK(); return uwTick; }
void HAL_Delay(uint32_t Delay)
{   /* comme celle de ST : au moins Delay ms de SysTick ; en attendant, le Play+ reprend la main */
    const uint32_t start = uwTick;
    uint32_t wait = Delay;
    if (wait < HAL_MAX_DELAY)
        wait += (uint32_t)uwTickFreq;
    while ((uwTick - start) < wait)
        lxr_board_idle();
}
HAL_StatusTypeDef HAL_RCC_OscConfig(RCC_OscInitTypeDef *p) { (void)p; HOOK(); return HAL_OK; }
HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *p, uint32_t l) { (void)p; (void)l; SystemCoreClock = LXR_HCLK; HOOK(); return HAL_OK; }
HAL_StatusTypeDef HAL_RCCEx_PeriphCLKConfig(RCC_PeriphCLKInitTypeDef *p) { (void)p; HOOK(); return HAL_OK; }
HAL_StatusTypeDef HAL_PWREx_EnableOverDrive(void) { HOOK(); return HAL_OK; }
uint32_t HAL_RCC_GetHCLKFreq(void) { return LXR_HCLK; }
uint32_t HAL_RCC_GetSysClockFreq(void) { return LXR_HCLK; }
uint32_t HAL_RCC_GetPCLK1Freq(void) { return LXR_HCLK / 4u; }
uint32_t HAL_RCC_GetPCLK2Freq(void) { return LXR_HCLK / 2u; }
void HAL_NVIC_SetPriority(IRQn_Type n, uint32_t p, uint32_t s) { (void)n; (void)p; (void)s; HOOK(); }
void HAL_NVIC_EnableIRQ(IRQn_Type n) { (void)n; HOOK(); }
void HAL_NVIC_SetPriorityGrouping(uint32_t g) { (void)g; HOOK(); }
void HAL_NVIC_DisableIRQ(IRQn_Type n) { (void)n; HOOK(); }

/* ------------------------------------------------------------------------------------------------------- GPIO */
void HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *init) { (void)lxr_gpio_access(port); (void)init; HOOK(); }
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin)
{
    HOOK();
    return (lxr_gpio_access(port)->IDR & pin) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState s)
{   /* celle de ST écrit BSRR, que le port applique aussitôt */
    GPIO_TypeDef *p = lxr_gpio_access(port);
    p->BSRR = s != GPIO_PIN_RESET ? (uint32_t)pin : (uint32_t)pin << 16;
    (void)lxr_gpio_access(port);
    HOOK();
}
void HAL_GPIO_TogglePin(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_TypeDef *p = lxr_gpio_access(port);
    p->ODR ^= pin;
    (void)lxr_gpio_access(port);
    HOOK();
}

/* -------------------------------------------------------------------------------------------------------- DMA */
HAL_StatusTypeDef HAL_DMA_Init(DMA_HandleTypeDef *h) { h->State = HAL_DMA_STATE_READY; HOOK(); return HAL_OK; }
HAL_StatusTypeDef HAL_DMA_DeInit(DMA_HandleTypeDef *h) { h->State = HAL_DMA_STATE_RESET; HOOK(); return HAL_OK; }
void HAL_DMA_IRQHandler(DMA_HandleTypeDef *h) { (void)h; }   /* les fins de transfert : board.c */

/* -------------------------------------------------------------------------------------------------------- ADC */
HAL_StatusTypeDef HAL_ADC_Init(ADC_HandleTypeDef *h)
{
    if (h->State == HAL_ADC_STATE_RESET)
        HAL_ADC_MspInit(h);
    h->State = HAL_ADC_STATE_READY;
    HOOK();
    return HAL_OK;
}
HAL_StatusTypeDef HAL_ADC_ConfigChannel(ADC_HandleTypeDef *h, ADC_ChannelConfTypeDef *c) { (void)h; (void)c; HOOK(); return HAL_OK; }
HAL_StatusTypeDef HAL_ADC_Start_DMA(ADC_HandleTypeDef *h, uint32_t *data, uint32_t len)
{   /* conversion continue dans un tableau de 16 bits (le firmware passe un uint16_t[]) */
    (void)h;
    lxr_board_adc_started((uint16_t *)data, len);
    HOOK();
    return HAL_OK;
}

/* -------------------------------------------------------------------------------------------------------- I2S */
HAL_StatusTypeDef HAL_I2S_Init(I2S_HandleTypeDef *h)
{
    if (h->State == HAL_I2S_STATE_RESET) {
        h->Lock = HAL_UNLOCKED;
        HAL_I2S_MspInit(h);
    }
    h->State = HAL_I2S_STATE_READY;
    HOOK();
    return HAL_OK;
}
HAL_StatusTypeDef HAL_I2S_Transmit_DMA(I2S_HandleTypeDef *h, uint16_t *data, uint16_t size)
{
    h->pTxBuffPtr = data;
    h->TxXferSize = size;
    h->TxXferCount = size;
    lxr_board_i2s_started(h, data, size);
    HOOK();
    return HAL_OK;
}

/* -------------------------------------------------------------------------------------------------------- SPI */
HAL_StatusTypeDef HAL_SPI_Init(SPI_HandleTypeDef *h)
{
    if (h->State == HAL_SPI_STATE_RESET) {
        h->Lock = HAL_UNLOCKED;
        HAL_SPI_MspInit(h);
    }
    h->State = HAL_SPI_STATE_READY;
    HOOK();
    return HAL_OK;
}
HAL_StatusTypeDef HAL_SPI_Receive(SPI_HandleTypeDef *h, uint8_t *d, uint16_t n, uint32_t t)
{   /* SPI1 lit la chaîne de 74HC165 des boutons */
    (void)h; (void)t;
    lxr_board_spi_receive(d, n);
    HOOK();
    return HAL_OK;
}
HAL_StatusTypeDef HAL_SPI_Transmit(SPI_HandleTypeDef *h, uint8_t *d, uint16_t n, uint32_t t)
{   /* SPI1 écrit la chaîne de 74HC595 des LED */
    (void)h; (void)t;
    lxr_board_spi_transmit(d, n);
    HOOK();
    return HAL_OK;
}

/* -------------------------------------------------------------------------------------------------------- TIM */
HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *h)
{
    if (h->State == HAL_TIM_STATE_RESET) {
        h->Lock = HAL_UNLOCKED;
        HAL_TIM_Base_MspInit(h);
    }
    h->Instance->PSC = h->Init.Prescaler;
    h->Instance->ARR = h->Init.Period;
    h->Instance->CNT = 0;
    h->State = HAL_TIM_STATE_READY;
    lxr_board_timer_changed(h->Instance);
    HOOK();
    return HAL_OK;
}
HAL_StatusTypeDef HAL_TIM_OC_Init(TIM_HandleTypeDef *h) { return HAL_TIM_Base_Init(h); }
HAL_StatusTypeDef HAL_TIM_ConfigClockSource(TIM_HandleTypeDef *h, TIM_ClockConfigTypeDef *c) { (void)h; (void)c; HOOK(); return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_OC_ConfigChannel(TIM_HandleTypeDef *h, TIM_OC_InitTypeDef *c, uint32_t ch) { (void)h; (void)c; (void)ch; HOOK(); return HAL_OK; }
HAL_StatusTypeDef HAL_TIMEx_MasterConfigSynchronization(TIM_HandleTypeDef *h, TIM_MasterConfigTypeDef *c) { (void)h; (void)c; HOOK(); return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *h)
{
    h->Instance->DIER |= TIM_DIER_UIE;
    h->Instance->CR1 |= TIM_CR1_CEN;
    lxr_board_timer_changed(h->Instance);
    HOOK();
    return HAL_OK;
}
HAL_StatusTypeDef HAL_TIM_Base_Stop_IT(TIM_HandleTypeDef *h)
{
    h->Instance->DIER &= ~TIM_DIER_UIE;
    h->Instance->CR1 &= ~TIM_CR1_CEN;
    lxr_board_timer_changed(h->Instance);
    HOOK();
    return HAL_OK;
}
HAL_StatusTypeDef HAL_TIM_Base_Stop(TIM_HandleTypeDef *h)
{
    h->Instance->CR1 &= ~TIM_CR1_CEN;
    lxr_board_timer_changed(h->Instance);
    HOOK();
    return HAL_OK;
}
void HAL_TIM_IRQHandler(TIM_HandleTypeDef *h) { h->Instance->SR &= ~TIM_SR_UIF; }

/* ------------------------------------------------------------------------------------------------------- UART */
HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *h)
{
    if (h->gState == HAL_UART_STATE_RESET) {
        h->Lock = HAL_UNLOCKED;
        HAL_UART_MspInit(h);
    }
    h->Instance->CR1 |= USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
    h->gState = HAL_UART_STATE_READY;
    h->RxState = HAL_UART_STATE_READY;
    HOOK();
    return HAL_OK;
}

/* -------------------------------------------------------------------------------------------------------- RNG */
HAL_StatusTypeDef HAL_RNG_Init(RNG_HandleTypeDef *h)
{
    if (h->State == HAL_RNG_STATE_RESET) {
        h->Lock = HAL_UNLOCKED;
        HAL_RNG_MspInit(h);
    }
    h->State = HAL_RNG_STATE_READY;
    HOOK();
    return HAL_OK;
}
uint32_t HAL_RNG_GetRandomNumber(RNG_HandleTypeDef *h) { (void)h; return lxr_board_rng(); }

/* --------------------------------------------------------------------------------------------- carte SD (SDMMC1) */
HAL_StatusTypeDef HAL_SD_Init(SD_HandleTypeDef *h)
{
    const uint32_t n = lxr_board_sd_blocks();
    if (h->State == HAL_SD_STATE_RESET) {
        h->Lock = HAL_UNLOCKED;
        HAL_SD_MspInit(h);
    }
    HOOK();
    if (!n) {
        h->State = HAL_SD_STATE_RESET;
        return HAL_ERROR;
    }
    h->SdCard.CardType = CARD_SDHC_SDXC;
    h->SdCard.BlockNbr = n;
    h->SdCard.BlockSize = 512;
    h->SdCard.LogBlockNbr = n;
    h->SdCard.LogBlockSize = 512;
    h->State = HAL_SD_STATE_READY;
    return HAL_OK;
}
HAL_StatusTypeDef HAL_SD_ReadBlocks(SD_HandleTypeDef *h, uint8_t *d, uint32_t blk, uint32_t n, uint32_t t)
{
    int r;
    (void)h; (void)t;
    r = lxr_board_sd_read(d, blk, n);
    HOOK();
    return r ? HAL_ERROR : HAL_OK;
}
HAL_StatusTypeDef HAL_SD_WriteBlocks(SD_HandleTypeDef *h, uint8_t *d, uint32_t blk, uint32_t n, uint32_t t)
{
    int r;
    (void)h; (void)t;
    r = lxr_board_sd_write(d, blk, n);
    HOOK();
    return r ? HAL_ERROR : HAL_OK;
}
HAL_SD_CardStateTypeDef HAL_SD_GetCardState(SD_HandleTypeDef *h) { (void)h; HOOK(); return HAL_SD_CARD_TRANSFER; }
HAL_StatusTypeDef HAL_SD_GetCardInfo(SD_HandleTypeDef *h, HAL_SD_CardInfoTypeDef *ci)
{
    ci->CardType = h->SdCard.CardType;
    ci->CardVersion = CARD_V2_X;
    ci->Class = 0;
    ci->RelCardAdd = 1;
    ci->BlockNbr = h->SdCard.BlockNbr;
    ci->BlockSize = h->SdCard.BlockSize;
    ci->LogBlockNbr = h->SdCard.LogBlockNbr;
    ci->LogBlockSize = h->SdCard.LogBlockSize;
    HOOK();
    return HAL_OK;
}
void HAL_SD_IRQHandler(SD_HandleTypeDef *h) { (void)h; }

/* --------------------------------------------------------------------------------------------------------- USB
 * Aucun ordinateur branché : la pile USB du firmware s'initialise et n'est jamais énumérée. */
HAL_StatusTypeDef HAL_PCD_Init(PCD_HandleTypeDef *h)
{
    if (h->State == HAL_PCD_STATE_RESET) {
        h->Lock = HAL_UNLOCKED;
        HAL_PCD_MspInit(h);
    }
    h->State = HAL_PCD_STATE_READY;
    HOOK();
    return HAL_OK;
}
HAL_StatusTypeDef HAL_PCD_Start(PCD_HandleTypeDef *h) { (void)h; HOOK(); return HAL_OK; }
HAL_StatusTypeDef HAL_PCDEx_SetRxFiFo(PCD_HandleTypeDef *h, uint16_t s) { (void)h; (void)s; return HAL_OK; }
HAL_StatusTypeDef HAL_PCDEx_SetTxFiFo(PCD_HandleTypeDef *h, uint8_t f, uint16_t s) { (void)h; (void)f; (void)s; return HAL_OK; }
HAL_StatusTypeDef HAL_PCD_EP_Open(PCD_HandleTypeDef *h, uint8_t a, uint16_t m, uint8_t t) { (void)h; (void)a; (void)m; (void)t; return HAL_OK; }
HAL_StatusTypeDef HAL_PCD_EP_Close(PCD_HandleTypeDef *h, uint8_t a) { (void)h; (void)a; return HAL_OK; }
HAL_StatusTypeDef HAL_PCD_EP_Receive(PCD_HandleTypeDef *h, uint8_t a, uint8_t *b, uint32_t l) { (void)h; (void)a; (void)b; (void)l; return HAL_OK; }
HAL_StatusTypeDef HAL_PCD_EP_Transmit(PCD_HandleTypeDef *h, uint8_t a, uint8_t *b, uint32_t l) { (void)h; (void)a; (void)b; (void)l; HOOK(); return HAL_OK; }
HAL_StatusTypeDef HAL_PCD_EP_SetStall(PCD_HandleTypeDef *h, uint8_t a) { (void)h; (void)a; return HAL_OK; }
HAL_StatusTypeDef HAL_PCD_EP_ClrStall(PCD_HandleTypeDef *h, uint8_t a) { (void)h; (void)a; return HAL_OK; }
HAL_StatusTypeDef HAL_PCD_EP_Flush(PCD_HandleTypeDef *h, uint8_t a) { (void)h; (void)a; return HAL_OK; }
HAL_StatusTypeDef HAL_PCD_SetAddress(PCD_HandleTypeDef *h, uint8_t a) { (void)h; (void)a; return HAL_OK; }
HAL_StatusTypeDef HAL_PCD_Stop(PCD_HandleTypeDef *h) { (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_PCD_DeInit(PCD_HandleTypeDef *h) { (void)h; return HAL_OK; }
uint32_t HAL_PCD_EP_GetRxCount(PCD_HandleTypeDef *h, uint8_t a) { (void)h; (void)a; return 0; }
void HAL_PCD_IRQHandler(PCD_HandleTypeDef *h) { (void)h; }
