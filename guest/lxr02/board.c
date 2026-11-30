/* guest/lxr02/board.c : la « carte Play+ » sous le firmware officiel de la LXR-02 (Erica Synths, GPL-3.0, NON modifié),
 * et l'invité PGI qui la fait tourner dans Avrek OS. Code à nous (AvrekStudio), écrit pour ce portage ; le modèle de la
 * carte (quels périphériques, quelles broches, quels rappels du firmware) suit lxr02-recomp (gregsadetsky, GPL-3.0,
 * 2.engine/platform/board.c), qui fait tourner ce même firmware sur une carte virtuelle à temps simulé.
 *
 * ICI LE TEMPS EST RÉEL. Tout le firmware (son main(), jamais modifié, et ses interruptions) tourne dans une COROUTINE,
 * sur sa propre pile : tick() (boucle principale d'Avrek OS) lui donne la main ; il la rend dans lxr_board_hook(), que
 * chaque fonction HAL appelle, quand sa tranche est écoulée (LXR_SLICE_US, plus longue si la réserve de son est basse),
 * ou dans HAL_Delay. Jamais sous PRIMASK ni dans une interruption simulée. Dans lxr_board_hook() :
 *  - les interruptions de la LXR sont appelées (ses propres fonctions : SysTick_Handler, TIM8_TRG_COM_TIM14_IRQHandler,
 *    TIM2_IRQHandler, USART3_IRQHandler, HAL_I2S_TxCpltCallback, HAL_ADC_ConvCpltCallback), comme dans lxr02-recomp ;
 *    SysTick (1 ms : temps, encodeur) au temps réel (compteur de cycles DWT du Play+, 600 MHz) ;
 *  - les tours de DMA I2S (64 trames) se font dès qu'il y a de la place dans la réserve de son et que la boucle du
 *    firmware a calculé le bloc suivant ; TIM14 (4 kHz, horloge du séquenceur et de l'écran) avance au compte des
 *    trames calculées : le tempo suit le son à l'échantillon près.
 * L'interruption audio d'Avrek OS (audio(), 128 trames) ne fait que recopier la réserve : rien du firmware n'y tourne.
 *
 * Commandes : la matrice docs/correspondance/lxr02.json (faite par le propriétaire avec la page de câblage), traduite
 * en tables C par build_lxr02.py (build/gen/map_lxr.h). Écran : le texte du LCD HD44780 (2 x 16) dessiné en points sur
 * l'image 240 x 240 de l'invité. Carte SD : une image FAT de 6 Mo (/Guests/LXR-02/card.img) gardée en RAM ; les morceaux
 * modifiés sont réécrits un par un (voir « carte SD »). */
#include <string.h>
#include "board.h"
#include "main.h"
#include "stm32f7xx_it.h"
#include "pgi_guest.h"
#include "map_lxr.h"
#include "font5x7.h"

/* ---- ce que la carte lit ou appelle dans le firmware (ses propres symboles, inchangés) ---- */
extern volatile uint8_t bCurrentSampleValid;          /* Core/Src/Soundengine/AudioCodecManager.c */
#define SAMPLE_VALID 0xff                             /* Core/Inc/Soundengine/globals.h */
extern ADC_HandleTypeDef hadc1;                       /* Core/Src/main.c */
extern TIM_HandleTypeDef htim2, htim14;
extern uint16_t adc_potValues[4];                     /* Core/Src/IO/adcPots.c */
extern int main(void);
void USART3_IRQHandler(void);                         /* Core/Src/Soundengine/MIDI/Uart.c */
void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *h);    /* Core/Src/Soundengine/cs4344_cs5343.c */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *h);  /* Core/Src/IO/adcPots.c */

static const struct pgi_host *host;

/* ============================================================================================ temps réel du Play+ */
#define CYCCNT (*(volatile uint32_t *)0xE0001004u)   /* le vrai compteur de cycles du Play+ (Avrek OS s'en sert aussi) */
#define PP_HZ 600000000u
#define CYC_MS (PP_HZ / 1000u)
#define LXR_SLICE_US 2000u                           /* tranche du firmware par tick() d'Avrek OS, */
#define LXR_SLICE_MAX_US 8000u                       /* allongée jusqu'à 8 ms si la réserve de son est basse */
static uint32_t cyc_last;
static uint64_t now;                                 /* cycles du Play+ depuis le chargement */
static void clock_update(void)
{
    const uint32_t c = CYCCNT;
    now += (uint32_t)(c - cyc_last);
    cyc_last = c;
}

/* =============================================================================================== la coroutine */
#define FW_STACK_WORDS (24u * 1024u)                 /* 96 Ko : le firmware et les interruptions du Play+ qui tombent dessus */
static uint32_t fw_stack[FW_STACK_WORDS] __attribute__((aligned(8)));
static uint32_t host_sp, fw_sp;
static volatile int co_state;                        /* 0 pas commencé, 1 en cours, 2 fini (main a rendu : ne devrait pas) */
static volatile int in_irq;                          /* une interruption simulée tourne (dans la coroutine) */
static uint32_t slice_t0;
static uint32_t n_yield;
static int d_on;                                     /* diagnostic diag.txt actif (/Guests/<nom>/diag.on) */
static volatile uint32_t y_slice, y_idle;           /* rendues : tranche écoulée, attente (diagnostic) */

/* Échange de pile coopératif : sauve r4-r11, lr et s16-s31 (à conserver selon l'AAPCS) sur la pile courante, garde sp
 * dans *save, repart sur la pile to. Au premier passage, la pile du firmware est préparée par co_start() pour que ce
 * « retour » entre dans co_entry(). */
__attribute__((naked, noinline)) static void co_switch(uint32_t *save, uint32_t to)
{
    __asm volatile(
        "push {r4-r11, lr}\n"
        "vpush {s16-s31}\n"
        "str sp, [r0]\n"
        "mov sp, r1\n"
        "vpop {s16-s31}\n"
        "pop {r4-r11, pc}\n");
}
static void co_entry(void)
{
    co_state = 1;
    main();                                          /* le main() de la LXR-02 : ne rend jamais la main normalement */
    co_state = 2;
    for (;;)
        co_switch(&fw_sp, host_sp);
}
static void co_start(void)
{
    uint32_t *top = fw_stack + FW_STACK_WORDS, *sp = top - 25;   /* s16-s31 (16), r4-r11 (8), pc (1) */
    uint32_t i;
    for (i = 0; i < 25; i++)
        sp[i] = 0;
    sp[24] = (uint32_t)co_entry | 1u;                /* Thumb */
    fw_sp = (uint32_t)sp;
}
static void co_yield(void)
{
    n_yield++;
    co_switch(&fw_sp, host_sp);
    slice_t0 = CYCCNT;
}
/* le firmware peut-il rendre la main ici ? pas dans une interruption simulée, pas sous PRIMASK */
static int can_yield(void)
{
    return !in_irq && co_state == 1 && !__get_PRIMASK();
}

/* ================================================================================================== GPIO, LCD
 * HD44780 en 4 bits sur GPIOE : D4..D7 = PE7..PE10, E = PE11, RS = PE12 (Core/Inc/main.h) ; le contrôleur prend un
 * quartet sur le front descendant de E. */
static uint8_t lcd_ddram[128], lcd_cgram[64];
static uint8_t lcd_addr, lcd_cg, lcd_mode8 = 1, lcd_have_hi, lcd_hi, lcd_inc = 1;
static uint32_t lcd_last_pins;
static volatile uint32_t lcd_gen;                    /* écritures dans le LCD (diagnostic) */

static void lcd_byte(uint8_t rs, uint8_t v)
{
    if (rs) {
        if (lcd_cg)
            lcd_cgram[lcd_addr & 63] = v;
        else
            lcd_ddram[lcd_addr & 127] = v;
        lcd_addr = (uint8_t)(lcd_addr + (lcd_inc ? 1 : -1));
        lcd_gen++;
        return;
    }
    if (v & 0x80) {                                  /* adresse DDRAM */
        lcd_cg = 0;
        lcd_addr = v & 0x7F;
    } else if (v & 0x40) {                           /* adresse CGRAM */
        lcd_cg = 1;
        lcd_addr = v & 0x3F;
    } else if (v & 0x20) {                           /* function set */
        if (!(v & 0x10))
            lcd_mode8 = 0;
    } else if ((v & 0x04) && !(v & 0x18)) {          /* entry mode */
        lcd_inc = (v >> 1) & 1;
    } else if (v == 0x01) {                          /* clear */
        memset(lcd_ddram, ' ', sizeof lcd_ddram);
        lcd_addr = 0;
        lcd_cg = 0;
        lcd_gen++;
    } else if ((v & 0xFE) == 0x02) {                 /* home */
        lcd_addr = 0;
        lcd_cg = 0;
    }
}
static void lcd_pins(uint32_t pins)
{
    if ((lcd_last_pins & GPIO_PIN_11) && !(pins & GPIO_PIN_11)) {
        const uint8_t nib = (uint8_t)((lcd_last_pins >> 7) & 0xF);
        const uint8_t rs = (lcd_last_pins & GPIO_PIN_12) ? 1 : 0;
        if (lcd_mode8)
            lcd_byte(rs, (uint8_t)(nib << 4));
        else if (!lcd_have_hi) {
            lcd_hi = nib;
            lcd_have_hi = 1;
        } else {
            lcd_have_hi = 0;
            lcd_byte(rs, (uint8_t)((lcd_hi << 4) | nib));
        }
    }
    lcd_last_pins = pins;
}
/* Chaque accès du firmware à un port passe ici (lxr_remap.h) : une écriture en attente dans BSRR (registre en écriture
 * seule) est appliquée à ODR avant l'accès suivant, comme la puce l'applique aussitôt, et le LCD (GPIOE) voit chaque
 * état de ses broches. Tout le firmware tourne dans la coroutine : un seul appelant à la fois. */
GPIO_TypeDef *lxr_gpio_access(GPIO_TypeDef *p)
{
    const uint32_t bsrr = p->BSRR;
    if (bsrr) {
        p->ODR = (p->ODR & ~(bsrr >> 16)) | (bsrr & 0xFFFFu);   /* « set » gagne sur « reset » (RM0410) */
        p->BSRR = 0;
    }
    if (p == GPIOE_REAL)
        lcd_pins(p->ODR);
    return p;
}

/* ================================================================================== boutons et LED (74HC165/595) */
static uint8_t btn[6];                               /* 41 entrées (0..39 registres, 40 = BAR ◀ sur PB7), 1 = appuyé */
static uint8_t btn_seen[6], btn_rel[6];              /* appui déjà lu par le firmware ; relâché en attente */
static uint8_t leds[5];
static volatile uint32_t spi_reads;

static void btn_down(int i)
{
    btn[i >> 3] |= (uint8_t)(1u << (i & 7));
    btn_seen[i >> 3] &= (uint8_t)~(1u << (i & 7));
    btn_rel[i >> 3] &= (uint8_t)~(1u << (i & 7));
}
static void btn_up(int i)
{   /* un appui que le firmware n'a pas encore lu est gardé jusqu'à sa lecture (sinon un tapotement entre deux tranches
     * serait perdu) */
    if (btn_seen[i >> 3] & (1u << (i & 7)))
        btn[i >> 3] &= (uint8_t)~(1u << (i & 7));
    else
        btn_rel[i >> 3] |= (uint8_t)(1u << (i & 7));
}
static void pb7_update(void)
{
    if (btn[5] & 1u)
        GPIOB_REAL->IDR |= GPIO_PIN_7;               /* SW_43 : haut = appuyé (Core/Src/IO/DIO.c) */
    else
        GPIOB_REAL->IDR &= ~(uint32_t)GPIO_PIN_7;
}
void lxr_board_spi_receive(uint8_t *data, uint16_t n)
{
    uint16_t i;
    for (i = 0; i < n; i++)
        data[i] = i < 5 ? btn[i] : 0;
    pb7_update();                                    /* dio_process() lit SW_43 juste après */
    for (i = 0; i < 6; i++) {                        /* ce qui était appuyé est lu ; les relâchés en attente partent */
        btn[i] &= (uint8_t)~(btn_rel[i] & btn_seen[i]);
        btn_rel[i] &= (uint8_t)~btn_seen[i];
        btn_seen[i] |= btn[i];
    }
    spi_reads++;
}
void lxr_board_spi_transmit(const uint8_t *data, uint16_t n)
{
    uint16_t i;
    for (i = 0; i < n && i < 5; i++)
        leds[i] = data[i];
}
static int led_on(int i)
{
    if (i == 40)                                     /* LED_PAGE_DOWN : LED_43 sur PB8 (Core/Src/ledHandler.c) */
        return (GPIOB_REAL->ODR & GPIO_PIN_8) ? 1 : 0;
    return (leds[i >> 3] >> (i & 7)) & 1;
}

/* ========================================================================== encodeur (PE13 A, PE14 B, PE15 clic) */
static int enc_q, enc_phase;
static uint32_t enc_click_ms;                        /* clic : tenu au moins 60 ms (le firmware le lit toutes les 10 ms,
                                                      * stable 4 fois) */
static int enc_click_down, enc_click_rel;
static void enc_pins(void)
{
    static const uint8_t gray[4] = {0, 1, 3, 2};     /* A<<1 | B, sens + : 00 -> 01 -> 11 -> 10 (Core/Src/encoder.c) */
    const uint8_t s = gray[enc_phase & 3];
    GPIOE_REAL->IDR = (GPIOE_REAL->IDR & ~(uint32_t)(GPIO_PIN_13 | GPIO_PIN_14)) | ((s & 2) ? GPIO_PIN_13 : 0) |
                      ((s & 1) ? GPIO_PIN_14 : 0);
}
static void enc_step(void)
{   /* un quart de pas par milliseconde (SysTick l'échantillonne à 1 kHz) ; 4 quarts = un cran */
    if (!enc_q)
        return;
    enc_phase += enc_q > 0 ? 1 : -1;
    if ((enc_phase & 3) == 0)
        enc_q += enc_q > 0 ? -1 : 1;
    enc_pins();
}
static void enc_click_pin(void)
{
    if (enc_click_rel && host->millis() - enc_click_ms >= 60u) {
        enc_click_rel = 0;
        enc_click_down = 0;
    }
    if (enc_click_down)
        GPIOE_REAL->IDR &= ~(uint32_t)GPIO_PIN_15;   /* tiré au plus : 0 = appuyé */
    else
        GPIOE_REAL->IDR |= GPIO_PIN_15;
}

/* ========================================================================================= potards et faders (ADC)
 * adc_buf[0..7] : les deux curseurs des 4 potards sans fin (sin / cos approchés : Core/Src/IO/adcPots.c calcPosition) ;
 * adc_buf[8..13] : les faders DRUM1, DRUM2, DRUM3, SNARE, CLP/CYM, HIHATS (valeur absolue). Le fader VOLUME de la
 * LXR-02 est analogique (après les DAC) : ici un gain de sortie. */
static uint16_t *adc_dma;
static uint32_t adc_len;
static uint16_t adc_val[16];
static int32_t pot_deg16[4];                         /* angle des potards, 1/16 de degré */
static int pot_q[4], pot_moving[4], pot_dir[4], pot_tries[4], pot_scans[4];
static uint16_t pot_start[4];
static int32_t fader[6];                             /* 0..4095 */
static int32_t master = 96;                          /* 0..128 : gain de sortie (VOLUME) */

static void adc_write(uint32_t i, uint16_t v)
{
    adc_val[i] = v;
    if (adc_dma && i < adc_len)
        adc_dma[i] = v;
}
static void pot_out(int i)
{   /* angle t (0..360) -> deux curseurs que calcPosition() relit en t : a au-dessus de la moitié pour t <= 180 */
    int32_t t = pot_deg16[i];
    uint32_t a, b;
    if (t <= 180 * 16) {
        b = (uint32_t)t * 4095u / (180u * 16u);
        a = 3500u;
    } else {
        b = (uint32_t)(360 * 16 - t) * 4095u / (180u * 16u);
        a = 600u;
    }
    adc_write((uint32_t)i * 2u, (uint16_t)(a << 4));
    adc_write((uint32_t)i * 2u + 1u, (uint16_t)(b << 4));
}
static void pot_nudge(int i, int dir)
{
    pot_deg16[i] += dir * 40;                        /* 2,5° : au-dessus de l'hystérésis (40 / 4095 de 180°) */
    if (pot_deg16[i] < 0)
        pot_deg16[i] += 360 * 16;
    if (pot_deg16[i] >= 360 * 16)
        pot_deg16[i] -= 360 * 16;
    pot_out(i);
}
/* Le firmware compte un cran de potard chaque fois que la position lue change (après 3 balayages au-delà de
 * l'hystérésis), quelle que soit l'ampleur ; les menus divisent la position par 16. Un cran du Play+ = on tourne de
 * 2,5° jusqu'à ce que adc_potValues bouge (au plus 10 fois), puis cran suivant. Appelé à chaque balayage (1 ms). */
static void pots_scan(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (pot_moving[i]) {
            if (adc_potValues[i] != pot_start[i]) {
                pot_moving[i] = 0;
                pot_q[i] -= pot_dir[i];
            } else if (++pot_scans[i] >= 5) {
                pot_scans[i] = 0;
                if (++pot_tries[i] > 10) {           /* rien ne bouge (bout de course d'un menu…) : on abandonne ce cran */
                    pot_moving[i] = 0;
                    pot_q[i] -= pot_dir[i];
                } else
                    pot_nudge(i, pot_dir[i]);
            }
        } else if (pot_q[i]) {
            pot_dir[i] = pot_q[i] > 0 ? 1 : -1;
            pot_start[i] = adc_potValues[i];
            pot_moving[i] = 1;
            pot_tries[i] = 0;
            pot_scans[i] = 0;
            pot_nudge(i, pot_dir[i]);
        }
    }
}
void lxr_board_adc_started(uint16_t *buf, uint32_t len)
{
    uint32_t i;
    adc_dma = buf;
    adc_len = len;
    for (i = 0; i < len && i < 16; i++)
        adc_dma[i] = adc_val[i];
}

/* ===================================================================================================== RNG */
static uint32_t rng_state = 0x12345678u;
uint32_t lxr_board_rng(void)
{
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return rng_state = x;
}

/* ============================================================================================= carte SD (en RAM)
 * La carte de la LXR (image FAT de 6 Mo, ~20 projets) vit en RAM. Sur la carte du Play+, dans /Guests/LXR-02/ :
 *  - card.img : l'image d'origine (celle qu'on installe), jamais réécrite ;
 *  - segNNN.bin : les morceaux de 32 Ko que la LXR a modifiés depuis, écrits un par tour de boucle d'Avrek OS, 1 s après
 *    sa dernière écriture (une sauvegarde de projet en touche ~8) ; avant chacun, la réserve de son passe de 23 à 46 ms
 *    pour que le son ne coupe pas pendant l'écriture ;
 *  - seg.id : l'empreinte du card.img sur lequel les morceaux s'appliquent. Au lancement : card.img, puis les morceaux
 *    par-dessus, seulement si seg.id correspond (un card.img remplacé ignore les anciens morceaux). */
#ifndef LXR_CARD_MB
#define LXR_CARD_MB 6u                               /* (diagnostic du 30/11 : variante de 2 Mo, voir build_lxr02.py) */
#endif
#define CARD_BYTES (LXR_CARD_MB * 1024u * 1024u)
#define CARD_FILE "card.img"
#define SEG_BYTES 32768u
#define NSEG (CARD_BYTES / SEG_BYTES)
static uint8_t card[CARD_BYTES] __attribute__((aligned(32), section(".lxrcard")));   /* en haut de la zone : lxr02.ld */
static uint32_t card_blocks, card_id;
static uint32_t seg_dirty[(NSEG + 31u) / 32u];
static volatile uint32_t card_wr_ms, card_saves, card_pending, under_w, w_ms_max;
static volatile uint32_t under;
static int card_state, id_written, seg_loaded;     /* card_state : 0 absente, 1 lue, 2 erreur d'écriture */
static uint32_t ring_fill(void);
static void ring_set_target(uint32_t frames);
uint32_t lxr_board_sd_blocks(void) { return card_blocks; }
int lxr_board_sd_read(uint8_t *buf, uint32_t block, uint32_t n)
{
    if (block + n > card_blocks)
        return -1;
    memcpy(buf, card + block * 512u, n * 512u);
    return 0;
}
int lxr_board_sd_write(const uint8_t *buf, uint32_t block, uint32_t n)
{
    uint32_t sg, s_last;
    if (!n || block + n > card_blocks)
        return -1;
    memcpy(card + block * 512u, buf, n * 512u);
    s_last = (block + n - 1u) * 512u / SEG_BYTES;
    for (sg = block * 512u / SEG_BYTES; sg <= s_last; sg++)
        seg_dirty[sg >> 5] |= 1u << (sg & 31u);
    card_wr_ms = host->millis();
    return 0;
}
static void seg_name(char *o, uint32_t i)
{
    o[0] = 's', o[1] = 'e', o[2] = 'g';
    o[3] = (char)('0' + i / 100u), o[4] = (char)('0' + i / 10u % 10u), o[5] = (char)('0' + i % 10u);
    o[6] = '.', o[7] = 'b', o[8] = 'i', o[9] = 'n', o[10] = 0;
}
static uint32_t fnv(const uint8_t *p, uint32_t n, uint32_t h)
{
    while (n--)
        h = (h ^ *p++) * 16777619u;
    return h;
}
static int read_all(const char *name, uint8_t *dst, uint32_t max)
{
    int h = host->fopen(name), r;
    uint32_t total = 0;
    if (h < 0)
        return -1;
    while (total < max) {
        r = host->fread(h, dst + total, max - total < 32768u ? max - total : 32768u);
        if (r <= 0)
            break;
        total += (uint32_t)r;
    }
    host->fclose(h);
    return (int)total;
}
/* Chargement de la carte PAR PETITS BOUTS, depuis tick() (30/11) : sur la machine, tout lire d'un coup dans init()
 * (2 à 6 Mo + jusqu'à 192 morceaux) bloquait la boucle d'Avrek OS plusieurs secondes, et l'écran du Play+ ne revenait
 * plus (noir, bandes comprises, alors que les images partaient ; son et pads normaux). Le virtuel ne le montre pas.
 * Maintenant : 64 Ko de card.img par tick (empreinte FNV calculée au fil de l'eau), puis seg.id, puis un morceau
 * segNNN.bin par tick ; le firmware ne démarre (co_start) qu'une fois tout en RAM : il voit la même carte qu'avant. */
#define LOAD_CHUNK 65536u
static int load_phase, load_h = -1;                 /* 0 card.img, 1 seg.id, 2 morceaux, 3 fini */
static uint32_t load_n, load_seg, load_hash = 2166136261u;
static int card_load_step(void)
{
    char nm[12];
    if (load_phase == 0) {
        int r;
        if (load_h < 0) {
            load_h = host->fopen(CARD_FILE);
            if (load_h < 0) {
                load_phase = 3;                      /* pas de carte : la LXR démarre sans */
                return 1;
            }
        }
        r = load_n < CARD_BYTES ? host->fread(load_h, card + load_n, CARD_BYTES - load_n < LOAD_CHUNK ? CARD_BYTES - load_n : LOAD_CHUNK) : 0;
        if (r > 0) {
            load_hash = fnv(card + load_n, (uint32_t)r, load_hash);
            load_n += (uint32_t)r;
            return 0;
        }
        host->fclose(load_h);
        load_h = -1;
        if (!load_n) {
            load_phase = 3;
            return 1;
        }
        card_blocks = load_n / 512u;
        card_state = 1;
        card_id = load_hash | 1u;                    /* jamais 0 */
        load_phase = 1;
        return 0;
    }
    if (load_phase == 1) {
        uint32_t id = 0;
        load_phase = 3;
        if (host->file_read("seg.id", &id, 4) == 4 && id == card_id) {
            id_written = 1;
            load_phase = 2;
        }
        return load_phase == 3;
    }
    if (load_phase == 2) {
        if (load_seg < NSEG && (load_seg + 1u) * SEG_BYTES <= load_n) {
            seg_name(nm, load_seg);
            if (host->file_read(nm, card + load_seg * SEG_BYTES, SEG_BYTES) == (int)SEG_BYTES)
                seg_loaded++;
            load_seg++;
            return 0;
        }
        load_phase = 3;
    }
    return 1;
}
/* avancement 0..100 du chargement (image d'attente) */
static uint32_t card_load_pct(void)
{
    if (load_phase == 0)
        return load_n * 90u / CARD_BYTES;
    if (load_phase == 2)
        return 90u + load_seg * 10u / NSEG;
    return load_phase == 3 ? 100u : 90u;
}
/* depuis tick() (firmware suspendu) : au plus un morceau par appel */
static void card_flush(void)
{
    uint32_t i, k = 0, t;
    char nm[12];
    for (i = 0; i < (NSEG + 31u) / 32u; i++)
        k |= seg_dirty[i];
    card_pending = k != 0;
    if (!k) {
        ring_set_target(0);
        return;
    }
    if (host->millis() - card_wr_ms < 1000u)        /* la LXR écrit encore (une sauvegarde = plusieurs fichiers) */
        return;
    ring_set_target(2048u);                          /* réserve de son doublée avant d'écrire */
    if (ring_fill() < 1900u)
        return;
    if (!id_written) {
        if (host->file_write("seg.id", &card_id, 4) != 0) {
            card_state = 2;
            return;
        }
        id_written = 1;
    }
    for (i = 0; i < NSEG; i++)
        if (seg_dirty[i >> 5] & (1u << (i & 31u)))
            break;
    seg_dirty[i >> 5] &= ~(1u << (i & 31u));         /* (réécrite par la LXR pendant l'écriture : redevient sale) */
    seg_name(nm, i);
    k = under;                                       /* (diagnostic : son manqué et durée pendant l'écriture) */
    t = host->millis();
    if (host->file_write(nm, card + i * SEG_BYTES, SEG_BYTES) == 0)
        card_saves++;
    else {
        card_state = 2;
        seg_dirty[i >> 5] |= 1u << (i & 31u);
    }
    under_w += under - k;
    t = host->millis() - t;
    if (t > w_ms_max)
        w_ms_max = t;
}

/* ================================================================================================= son (DMA I2S)
 * Les deux DAC CS4344 : SPI2 = dma_buffer2 (DAC2), SPI3 = dma_buffer (DAC1), 64 trames stéréo int16 par tour. Seules
 * les prises du DAC2 sont « branchées » (broches de détection, voir init) : le mixeur de la LXR y envoie toutes les
 * voix ; on additionne quand même les deux DAC (rien ne se perd).
 *
 * Sur la machine, le DMA finit un tour toutes les 1,45 ms ; la boucle principale (soundengine_process, 4 fois par tour
 * de boucle) calcule aussitôt le bloc suivant ; TIM2 ne calcule que pendant les sauvegardes sur la carte
 * (USE_INTERRUPT_ONLY_DURING_SAVE_PROJ = 1, Core/Inc/Soundengine/config.h). Ici la boucle du firmware ne tourne que par
 * tranches : les tours de DMA se font donc DANS la coroutine (lxr_board_hook), dès qu'il y a de la place dans la
 * réserve et que le bloc suivant est prêt, et l'interruption audio ne fait que recopier la réserve (LXR_TARGET trames,
 * ~23 ms : de quoi couvrir les moments où Avrek OS a la main ; 46 ms avant une écriture sur la carte). */
#define RING 4096u
#define LXR_TARGET 1024u
static int16_t ring[RING * 2];
static volatile uint32_t ring_w, ring_r;
static const uint16_t *i2s_buf[2];
static volatile uint32_t rounds, n_audio, n_tim14, primed;
static volatile uint32_t ring_target = LXR_TARGET;
static volatile uint32_t res_min = 0xFFFFFFFFu;     /* trames, remis à zéro chaque seconde par la bande RES */
static uint32_t ring_fill(void) { return ring_w - ring_r; }
static void ring_set_target(uint32_t frames) { ring_target = frames ? frames : LXR_TARGET; }

void lxr_board_i2s_started(I2S_HandleTypeDef *h, const uint16_t *buf, uint16_t size)
{
    (void)size;
    i2s_buf[h->Instance == SPI2 ? 0 : 1] = buf;
}
static int sat16(int32_t v) { return v > 32767 ? 32767 : v < -32768 ? -32768 : v; }

/* ========================================================================== minuteries (SysTick, TIM14, TIM2, UART) */
static int systick_on;
static uint64_t systick_due;
static uint64_t tim14_acc;

void lxr_board_systick_started(void)
{
    clock_update();
    systick_on = 1;
    systick_due = now + CYC_MS;
}
void lxr_board_timer_changed(TIM_TypeDef *tim) { (void)tim; }
static void irq(void (*fn)(void))
{
    in_irq = 1;
    fn();
    in_irq = 0;
}
static void uart_tx(void)
{   /* MIDI DIN sortant, 31 250 bauds : ~3 octets par ms ; pas encore relié au MIDI du Play+ (octets jetés) */
    USART_TypeDef *u = USART3;
    int budget = 3;
    while (budget && (u->CR1 & USART_CR1_TXEIE)) {
        u->TDR = 0xFFFFu;
        u->ISR |= USART_ISR_TXE;
        irq(USART3_IRQHandler);
        if (u->TDR == 0xFFFFu)
            break;
        u->ISR &= ~USART_ISR_TXE;
        budget--;
    }
}
/* TIM14 (4 kHz, priorité 0 sur la machine) fait avancer systick_ticks, l'horloge du séquenceur, et pousse l'écran LCD
 * (menu_tick). On le déclenche au compte exact du temps du SON CALCULÉ : 64 trames à fs = 706 250 / 16 Hz (la LXR-02,
 * Core/Src/Soundengine) = 64 x 16 x 216 MHz / 706 250 cycles de 216 MHz ; un top tous les 2 x (PSC + 1) x (ARR + 1).
 * Le séquenceur tombe ainsi à l'échantillon près dans le son, même si les blocs sont calculés par rafales. */
static void tim14_round(void)
{
    uint64_t per;
    int n;
    if (!((TIM14->CR1 & TIM_CR1_CEN) && (TIM14->DIER & TIM_DIER_UIE))) {
        tim14_acc = 0;
        return;
    }
    per = 2ull * (TIM14->PSC + 1u) * (TIM14->ARR + 1u) * 706250ull;
    tim14_acc += 64ull * 16ull * LXR_HCLK;
    for (n = 0; tim14_acc >= per && n < 64; n++) {
        tim14_acc -= per;
        irq(TIM8_TRG_COM_TIM14_IRQHandler);
        n_tim14++;
    }
}
/* un tour de DMA : la moitié de tampon qui vient d'être « jouée » va dans la réserve, la LXR change de moitié
 * (HAL_I2S_TxCpltCallback, SPI2 puis SPI3), TIM14 avance, et TIM2 calcule le bloc suivant s'il est en marche (pendant
 * les sauvegardes) ; sinon c'est soundengine_process(), dans la boucle du firmware. */
static int tim2_armed(void) { return (TIM2->CR1 & TIM_CR1_CEN) && (TIM2->DIER & TIM_DIER_UIE); }
/* idle : le firmware attend dans HAL_Delay (message affiché pendant une sauvegarde, un chargement…). Sa boucle ne
 * calcule plus le son ; sur la machine le DMA rejouerait alors les mêmes tampons. Ici on calcule à la place de TIM2
 * comme s'il était en marche (le firmware n'est pas dans soundengine_process : pas de calcul en double). */
static void dma_rounds(int idle)
{
    int n;
    const int tim2 = tim2_armed() || (idle && (TIM2->DIER & TIM_DIER_UIE || !(TIM2->CR1 & TIM_CR1_CEN)));
    for (n = 0; n < 2; n++) {
        const int16_t *a = (const int16_t *)i2s_buf[0], *b = (const int16_t *)i2s_buf[1];
        uint32_t i, w;
        if (!a && !b)                                /* codec pas encore démarré */
            return;
        if (bCurrentSampleValid != SAMPLE_VALID && tim2)
            irq(TIM2_IRQHandler);
        if (ring_w - ring_r > ring_target - 64u || bCurrentSampleValid != SAMPLE_VALID)
            return;                                  /* réserve pleine, ou bloc suivant pas encore calculé */
        for (i = 0; i < 64; i++) {
            w = (ring_w + i) & (RING - 1);
            ring[w * 2] = (int16_t)sat16((a ? a[i * 2] : 0) + (b ? b[i * 2] : 0));
            ring[w * 2 + 1] = (int16_t)sat16((a ? a[i * 2 + 1] : 0) + (b ? b[i * 2 + 1] : 0));
        }
        __DMB();
        ring_w += 64;
        in_irq = 1;
        if (i2s_buf[0])
            HAL_I2S_TxCpltCallback(&hi2s2);
        if (i2s_buf[1])
            HAL_I2S_TxCpltCallback(&hi2s3);
        in_irq = 0;
        tim14_round();
        if (tim2)
            irq(TIM2_IRQHandler);
        rounds++;
    }
}
static void dispatch(int idle)
{
    int n;
    clock_update();
    if (systick_on) {                                /* SysTick, 1 ms au temps réel : HAL_GetTick, encodeur */
        for (n = 0; now >= systick_due && n < 50; n++) {
            systick_due += CYC_MS;
            enc_step();
            enc_click_pin();
            irq(SysTick_Handler);
            if (adc_dma)
                in_irq = 1, HAL_ADC_ConvCpltCallback(&hadc1), in_irq = 0;   /* un balayage de l'ADC par ms */
            pots_scan();
            uart_tx();
        }
        if (now >= systick_due)                      /* très en retard (Play+ occupé) : on ne rattrape pas tout */
            systick_due = now + CYC_MS;
    }
    dma_rounds(idle);
}
/* rendre la main : tranche écoulée et réserve assez pleine, ou tranche longue (Avrek OS doit vivre aussi) */
static int slice_over(void)
{
    const uint32_t dt = CYCCNT - slice_t0;
    if (dt > LXR_SLICE_MAX_US * (PP_HZ / 1000000u))
        return 1;
    return dt > LXR_SLICE_US * (PP_HZ / 1000000u) && ring_w - ring_r >= ring_target / 2u;
}
void lxr_board_hook(void)
{
    if (in_irq || co_state != 1 || __get_PRIMASK())
        return;
    dispatch(0);
    if (slice_over() && can_yield()) {
        y_slice++;
        co_yield();
    }
}
void lxr_board_idle(void)
{
    if (in_irq || co_state != 1) {
        clock_update();
        return;
    }
    dispatch(1);
    if (can_yield()) {
        y_idle++;
        co_yield();
    }
}

/* délais de Core/Inc/delay.h : le LCD est simulé, il n'y a rien à attendre */
uint32_t DWT_Delay_Init(void) { return 0; }
void DWT_Delay_us(volatile uint32_t us) { (void)us; lxr_board_hook(); }
void DWT_init_nonblock(volatile uint32_t us) { (void)us; lxr_board_hook(); }
uint8_t DWT_check_nonblock(void) { lxr_board_hook(); return 1; }

/* l'interruption audio d'Avrek OS (128 trames) : recopie de la réserve, gain VOLUME. Rien du firmware ici. */
static void audio(short *l, short *r, unsigned int n)
{
    const int32_t g = master;
    uint32_t i, rr = ring_r;
    const uint32_t w = ring_w;
    (void)n;
    n_audio++;
    __DMB();
    for (i = 0; i < 128; i++) {
        if (rr != w) {
            const uint32_t k = (rr++ & (RING - 1)) * 2;
            l[i] = (short)((ring[k] * g) >> 7);
            r[i] = (short)((ring[k + 1] * g) >> 7);
        } else {
            l[i] = r[i] = 0;
            if (primed)                              /* (au démarrage la LXR attend : pas compté) */
                under++;
        }
    }
    if (w - rr >= LXR_TARGET / 2u)
        primed = 1;
    if (primed && w - rr < res_min)                  /* réserve la plus basse (bande RES) */
        res_min = w - rr;
    ring_r = rr;
}

/* =============================================================================================== image 240 x 240 */
#define RGB(r, g, b) (uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3))
static uint16_t fb[240 * 240];
static void fill(int x, int y, int w, int h, uint16_t c)
{
    int i, j;
    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++)
            if ((unsigned)i < 240u && (unsigned)j < 240u)
                fb[j * 240 + i] = c;
}
static void text(int x, int y, const char *s, int sc, uint16_t c)
{   /* police 5 x 7, échelle sc */
    for (; *s; s++, x += 6 * sc) {
        const unsigned char ch = (unsigned char)*s;
        int cx, cy;
        if (ch < 0x20 || ch > 0x7e)
            continue;
        for (cx = 0; cx < 5; cx++)
            for (cy = 0; cy < 7; cy++)
                if (lxr_font5x7[ch - 0x20][cx] & (1u << cy))
                    fill(x + cx * sc, y + cy * sc, sc, sc, c);
    }
}
static int glyph_dot(uint8_t ch, int cx, int cy)
{   /* point (cx 0..4, cy 0..7) du caractère ch de l'HD44780 : 0..7 = caractères faits par le firmware (CGRAM) */
    if (ch < 8)
        return (lcd_cgram[(ch & 7) * 8 + cy] >> (4 - cx)) & 1;
    if (ch >= 0x20 && ch <= 0x7e)
        return cy < 7 ? (lxr_font5x7[ch - 0x20][cx] >> cy) & 1 : 0;
    if (ch == 0xff)
        return 1;                                    /* pavé plein */
    return 0;
}
#define C_BG RGB(12, 14, 18)
#define C_PANEL RGB(18, 40, 110)
#define C_OFF RGB(28, 56, 140)
#define C_ON RGB(225, 238, 255)
static void draw_lcd(int y0)
{
    int line, col, cx, cy;
    fill(0, y0 - 10, 240, 2 * 24 + 6 + 20, C_PANEL);
    for (line = 0; line < 2; line++)
        for (col = 0; col < 16; col++) {
            const uint8_t ch = lcd_ddram[line * 0x40 + col];
            for (cy = 0; cy < 8; cy++)
                for (cx = 0; cx < 5; cx++)
                    fill(col * 15 + cx * 3, y0 + line * 30 + cy * 3, 2, 2, glyph_dot(ch, cx, cy) ? C_ON : C_OFF);
        }
}
static void draw_key(int x, int y, const char *lab, int on, uint16_t col)
{
    int n = (int)strlen(lab);
    fill(x, y, 56, 24, on ? col : RGB(34, 38, 46));
    text(x + (56 - (n * 12 - 2)) / 2, y + 5, lab, 2, on ? RGB(10, 10, 10) : RGB(130, 136, 150));
}
static uint32_t draw_sig(void)
{   /* ce que l'image montre : les 2 x 16 caractères, les 8 caractères faits main, 8 LED (le firmware réécrit le LCD sans
     * cesse, même inchangé : on ne redessine que si le contenu change) */
    uint32_t s = 2166136261u, i;
    for (i = 0; i < 16; i++)
        s = (s ^ lcd_ddram[i]) * 16777619u, s = (s ^ lcd_ddram[0x40 + i]) * 16777619u;
    for (i = 0; i < 64; i++)
        s = (s ^ lcd_cgram[i]) * 16777619u;
    for (i = 24; i < 28; i++)
        s = (s ^ (uint32_t)led_on((int)i)) * 16777619u;
    for (i = 32; i < 36; i++)
        s = (s ^ (uint32_t)led_on((int)i)) * 16777619u;
    return s;
}
static void draw(void)
{
    static const char *const top[4] = {"VOICE", "PERF", "LOAD", "SAVE"};
    static const char *const bot[4] = {"SHIFT", "PLAY", "REC", "COPY"};
    int i;
    fill(0, 0, 240, 240, C_BG);
    for (i = 0; i < 4; i++)
        draw_key(i * 60 + 2, 14, top[i], led_on(24 + i), RGB(255, 170, 40));
    draw_lcd(84);
    for (i = 0; i < 4; i++)
        draw_key(i * 60 + 2, 176, bot[i], led_on(32 + i), i == 2 ? RGB(255, 60, 50) : RGB(90, 220, 120));
    host->screen(fb, 0, 240, 0);
}

/* ================================================================================================ LED des pads
 * Chaque pad a deux couleurs déjà réglées à leur luminosité : allumé (la LED de la LXR reliée à ce pad est allumée) et
 * éteint. Par défaut, d'après la famille du bouton relié (map_led_grp : pas rouge-orangé, voix jaune, OSC… bleu, BAR
 * vert, VOICE… blanc, SHIFT… violet), éteint = 1/12 de la même couleur ; un pad sans bouton : noir. La page de câblage
 * (outil Peindre) peut tout changer : « pad_colors » de map.json (couleur + luminosité 0..100 par état). */
static signed char m_pad[160], m_btn[32], m_knob[15];   /* la matrice en service (compilée, ou map.json) */
static uint32_t col_on[160], col_off[160];          /* 0xRRGGBB, luminosité comprise */
static uint32_t pad_last[160];
static char map_state[4] = "int";                  /* bande MAP : « int » compilée, « SD » map.json, « err » */
static uint32_t rgb_level(uint32_t rgb, uint32_t lvl)
{
    if (lvl > 100u)
        lvl = 100u;
    return (((rgb >> 16) & 255u) * lvl / 100u) << 16 | (((rgb >> 8) & 255u) * lvl / 100u) << 8 | ((rgb & 255u) * lvl / 100u);
}
static void colors_default(void)
{
    static const uint32_t fam[6] = {0xFF2800, 0xFFBE00, 0x006EFF, 0x00FF5A, 0xFFFFFF, 0xC800FF};
    int p;
    for (p = 0; p < 160; p++) {
        const int x = m_pad[p];
        if (x >= 0 && x <= 40) {
            col_on[p] = fam[map_led_grp[x]];
            col_off[p] = rgb_level(fam[map_led_grp[x]], 8u);
        } else if (x == MAP_ENC_PUSH) {
            col_on[p] = col_off[p] = 0x202020;
        } else
            col_on[p] = col_off[p] = 0;
    }
#ifdef MAP_HAS_COLORS
    for (p = 0; p < MAP_NCOL; p++) {                /* les couleurs de docs/correspondance/lxr02.json */
        col_on[map_col[p][0]] = rgb_level(map_col[p][1], map_col[p][2]);
        col_off[map_col[p][0]] = rgb_level(map_col[p][3], map_col[p][4]);
    }
#endif
}
static void leds_out(void)
{
    int p;
    for (p = 0; p < 160; p++) {
        const int x = m_pad[p];
        const uint32_t c = (x >= 0 && x <= 40 && led_on(x)) ? col_on[p] : col_off[p];
        if (pad_last[p] != c) {
            pad_last[p] = c;
            host->led((unsigned)p, (c >> 16) & 255u, (c >> 8) & 255u, c & 255u);
        }
    }
}

/* ---- /Guests/LXR-02/map.json (page de câblage, format « lxr02-playplus-map/1 ») : un petit lecteur JSON pour
 * ses deux tableaux d'objets plats, « links » {lxr, lxr_num, playplus, shift} et « pad_colors » {pad, on, on_level,
 * off, off_level}. Illisible : la matrice compilée reste. */
static char mj_txt[64 * 1024];
struct mj_obj { char k[12][16]; char v[12][24]; int n; };
static const char *mj_ws(const char *p, const char *e)
{
    while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t' || *p == ','))
        p++;
    return p;
}
static const char *mj_str(const char *p, const char *e, char *o, int max)
{   /* p sur le guillemet ; copie (tronquée), saute les échappements */
    int n = 0;
    for (p++; p < e && *p != '"'; p++) {
        if (*p == '\\' && p + 1 < e)
            p++;
        if (n < max - 1)
            o[n++] = *p;
    }
    o[n] = 0;
    return p < e ? p + 1 : e;
}
static const char *mj_skip(const char *p, const char *e)
{   /* une valeur quelconque (pour les clés qu'on ne lit pas) */
    int d = 0;
    char tmp[2];
    do {
        p = mj_ws(p, e);
        if (p >= e)
            return e;
        if (*p == '"')
            p = mj_str(p, e, tmp, 2);
        else if (*p == '{' || *p == '[')
            d++, p++;
        else if (*p == '}' || *p == ']')
            d--, p++;
        else
            while (p < e && *p != ',' && *p != '}' && *p != ']')
                p++;
        if (d > 0)
            while (p < e && (*p == ':' || *p == ' ' || *p == ','))
                p++;
    } while (d > 0 && p < e);
    return p;
}
static const char *mj_object(const char *p, const char *e, struct mj_obj *o)
{   /* p sur '{' : les paires clé / valeur simples ; une valeur objet ou tableau est sautée */
    o->n = 0;
    for (p++;;) {
        char key[16];
        p = mj_ws(p, e);
        if (p >= e || *p == '}')
            return p < e ? p + 1 : e;
        if (*p != '"')
            return e;
        p = mj_str(p, e, key, sizeof key);
        p = mj_ws(p, e);
        if (p >= e || *p != ':')
            return e;
        p = mj_ws(p + 1, e);
        if (p < e && (*p == '{' || *p == '['))
            p = mj_skip(p, e);
        else if (o->n < 12) {
            int i = o->n++, n = 0;
            memcpy(o->k[i], key, sizeof key);
            if (p < e && *p == '"')
                p = mj_str(p, e, o->v[i], 24);
            else {
                while (p < e && *p != ',' && *p != '}' && *p != ' ' && *p != '\n' && n < 23)
                    o->v[i][n++] = *p++;
                o->v[i][n] = 0;
            }
        } else
            p = mj_skip(p, e);
    }
}
static const char *mj_get(const struct mj_obj *o, const char *k)
{
    int i;
    for (i = 0; i < o->n; i++)
        if (!strcmp(o->k[i], k))
            return o->v[i];
    return 0;
}
static int mj_int(const char *s, int def)
{
    int v = 0, neg = 0;
    if (!s || !*s)
        return def;
    if (*s == '-')
        neg = 1, s++;
    if (*s < '0' || *s > '9')
        return def;
    while (*s >= '0' && *s <= '9')
        v = v * 10 + (*s++ - '0');
    return neg ? -v : v;
}
static uint32_t mj_hex(const char *s)
{
    uint32_t v = 0;
    int i;
    if (!s || s[0] != '#')
        return 0;
    for (i = 1; i <= 6 && s[i]; i++)
        v = v << 4 | (uint32_t)(s[i] <= '9' ? s[i] - '0' : (s[i] | 32) - 'a' + 10);
    return v & 0xFFFFFFu;
}
static int mj_link(const struct mj_obj *o)
{   /* un lien -> m_pad / m_btn / m_knob (mêmes règles que build_lxr02.py gen_map) */
    static const char *const ana[11] = {"POT1", "POT2", "POT3", "POT4", "FADER1", "FADER2", "FADER3", "FADER4",
                                        "FADER5", "FADER6", "FADER7"};
    static const signed char anav[11] = {0, 1, 2, 3, 8, 9, 10, 11, 12, 13, MAP_VOLUME};
    const char *x = mj_get(o, "lxr"), *pp = mj_get(o, "playplus"), *sh = mj_get(o, "shift");
    int i, v = -1, n;
    if (!x || !pp || (sh && sh[0] == 't'))
        return 0;                                   /* (couche Shift : pas encore) */
    if (!strcmp(x, "ENC"))
        return 1;
    for (i = 0; i < 11; i++)
        if (!strcmp(x, ana[i])) {
            if (pp[0] == 'k' && (n = mj_int(pp + 5, -1)) >= 0 && n < 15)
                m_knob[n] = anav[i];
            return 1;
        }
    v = !strcmp(x, "ENC_PUSH") ? MAP_ENC_PUSH : mj_int(mj_get(o, "lxr_num"), -1);
    if (v < 0 || v > MAP_ENC_PUSH)
        return 0;
    if (pp[0] == 'p' && (n = mj_int(pp + 4, -1)) >= 0 && n < 160)
        m_pad[n] = (signed char)v;
    else if (pp[0] == 'b' && (n = mj_int(pp + 4, -1)) >= 0 && n < 32)
        m_btn[n] = (signed char)v;
    else
        return 0;
    return 1;
}
static void map_load(void)
{
    int n = host->file_read("map.json", mj_txt, sizeof mj_txt - 1), nl = 0, p;
    const char *q, *e;
    struct mj_obj o;
    static signed char sv_pad[160], sv_btn[32], sv_knob[15];
    if (n <= 0)
        return;
    mj_txt[n] = 0;
    e = mj_txt + n;
    if (!strstr(mj_txt, "lxr02-playplus-map/1") || !(q = strstr(mj_txt, "\"links\""))) {
        memcpy(map_state, "err", 4);
        return;
    }
    memcpy(sv_pad, m_pad, sizeof m_pad), memcpy(sv_btn, m_btn, sizeof m_btn), memcpy(sv_knob, m_knob, sizeof m_knob);
    memset(m_pad, -1, sizeof m_pad), memset(m_btn, -1, sizeof m_btn), memset(m_knob, -1, sizeof m_knob);
    q = strchr(q, '[');
    for (q = q ? q + 1 : e; (q = mj_ws(q, e)) < e && *q == '{';) {
        q = mj_object(q, e, &o);
        nl += mj_link(&o);
    }
    if (!nl) {                                      /* rien de lisible : la matrice compilée */
        memcpy(m_pad, sv_pad, sizeof m_pad), memcpy(m_btn, sv_btn, sizeof m_btn), memcpy(m_knob, sv_knob, sizeof m_knob);
        memcpy(map_state, "err", 4);
        return;
    }
    memcpy(map_state, "SD", 3);
    colors_default();
    if ((q = strstr(mj_txt, "\"pad_colors\"")) && (q = strchr(q, '[')))
        for (q++; (q = mj_ws(q, e)) < e && *q == '{';) {
            q = mj_object(q, e, &o);
            p = mj_int(mj_get(&o, "pad"), -1);
            if (p >= 0 && p < 160) {
                col_on[p] = rgb_level(mj_hex(mj_get(&o, "on")), (uint32_t)mj_int(mj_get(&o, "on_level"), 100));
                col_off[p] = rgb_level(mj_hex(mj_get(&o, "off")), (uint32_t)mj_int(mj_get(&o, "off_level"), 100));
            }
        }
}

/* ============================================================================================ bandes latérales */
static char b_sd[6], b_und[6], b_vol[6], b_sav[8], b_res[6];
static const char *bands[16] = {"LXR", "02", "CARTE", b_sd, "SAUV", b_sav, "VOL", b_vol,
                                "SOUS", b_und, "RES", b_res, "MAP", map_state, 0, 0};
static void num(char *o, uint32_t v)
{
    char t[8];
    int n = 0, k = 0;
    if (v > 99999u)
        v = 99999u;
    do
        t[n++] = (char)('0' + v % 10u);
    while ((v /= 10u) && n < 5);
    while (n)
        o[k++] = t[--n];
    o[k] = 0;
}
static void bands_out(void)
{
    const char *s = card_state == 1 ? "ok" : card_state == 2 ? "err" : "--";
    int i;
    for (i = 0; s[i]; i++)
        b_sd[i] = s[i];
    b_sd[i] = 0;
    num(b_und, under);
    num(b_vol, (uint32_t)master * 100u / 128u);
    {   /* RES : réserve de son la plus basse de la dernière seconde, en ms (23 normal ; vers 0 = coupures proches) */
        static uint32_t res_ms;
        if (host->millis() - res_ms >= 1000u) {
            const uint32_t m = res_min;
            res_ms = host->millis();
            res_min = 0xFFFFFFFFu;
            if (m == 0xFFFFFFFFu)
                b_res[0] = '-', b_res[1] = 0;
            else
                num(b_res, m * 1000u / 44100u);
        }
    }
    num(b_sav, card_saves);
    if (card_pending) {                              /* morceaux encore à écrire : « 12* » */
        for (i = 0; b_sav[i]; i++)
            ;
        b_sav[i] = '*', b_sav[i + 1] = 0;
    }
}

/* ============================================================================================ l'invité PGI */
static void init(const struct pgi_host *h)
{
    int i;
    host = h;
    rng_state ^= CYCCNT | 1u;
    cyc_last = CYCCNT;
    /* broches au repos. Détection des prises : seules celles du DAC2 sont branchées (le mixeur y envoie tout). Carte SD
     * PD1 : 0 = présente. Clic de l'encodeur PE15 tiré au plus. SW_43 (BAR ◀) PB7 : 0 = relâché. */
    GPIOB_REAL->IDR = GPIO_PIN_4 | GPIO_PIN_6;       /* (la carte se lit ensuite dans tick : voir card_load_step) */
    {
        char c;
        d_on = host->file_read("diag.on", &c, 1) >= 0;   /* diagnostic diag.txt (voir diag_out) */
    }
    GPIOE_REAL->IDR = GPIO_PIN_15;
    enc_pins();
    for (i = 0; i < 4; i++) {
        pot_deg16[i] = 90 * 16;
        pot_out(i);
    }
    for (i = 0; i < 6; i++) {                        /* faders en haut */
        fader[i] = 4095;
        adc_write(8u + (uint32_t)i, (uint16_t)(fader[i] << 4));
    }
    memset(lcd_ddram, ' ', sizeof lcd_ddram);
    memcpy(m_pad, map_pad, sizeof m_pad), memcpy(m_btn, map_btn, sizeof m_btn), memcpy(m_knob, map_knob, sizeof m_knob);
    colors_default();
    map_load();                                      /* /Guests/LXR-02/map.json : câblage et couleurs */
    for (i = 0; i < 160; i++) {
        pad_last[i] = 0xFFFFFFFFu;
        host->led((unsigned)i, 0, 0, 0);
    }
}
static void knob(int k, int32_t d)
{
    const int a = m_knob[k];
    if (a >= 0 && a < 4) {
        pot_q[a] += d;
        if (pot_q[a] > 24)
            pot_q[a] = 24;
        if (pot_q[a] < -24)
            pot_q[a] = -24;
    } else if (a >= 8 && a < 14) {
        int32_t *f = &fader[a - 8];
        *f += d * 80;
        *f = *f < 0 ? 0 : *f > 4095 ? 4095 : *f;
        adc_write((uint32_t)a, (uint16_t)(*f << 4));
    } else if (a == MAP_VOLUME) {
        master += d * 3;
        master = master < 0 ? 0 : master > 128 ? 128 : master;
    }
}
static void event(unsigned int kind, unsigned int a, unsigned int b)
{
    int x = -1;
    if (kind == PGI_EV_PAD && a < 160)
        x = m_pad[a];
    else if (kind == PGI_EV_BUTTON && a < 32)
        x = m_btn[a];
    else if (kind == PGI_EV_KNOB && a < 15) {
        knob((int)a, (int32_t)b);
        return;
    } else if (kind == PGI_EV_ENCODER) {
        enc_q += (int32_t)b;
        enc_q = enc_q > 8 ? 8 : enc_q < -8 ? -8 : enc_q;
        return;
    }
    if (x < 0 || b > 1)
        return;
    if (x == MAP_ENC_PUSH) {
        if (b == 0) {
            enc_click_down = 1;
            enc_click_rel = 0;
            enc_click_ms = host->millis();
        } else
            enc_click_rel = 1;
        return;
    }
    if (x <= 40) {
        if (b == 0)
            btn_down(x);
        else
            btn_up(x);
    }
}
/* ===================================================================================== diagnostic (diag.txt)
 * 30/11 : écran du Play+ entièrement noir sur la machine (bandes comprises), son et pads présents ; le virtuel est
 * normal. Toutes les 2 s, /Guests/LXR-02/diag.txt dit si la boucle d'Avrek OS tourne et ce qui la retient :
 * ticks (appels de tick par l'hôte), tranche max du firmware et temps max passé hors de tick (le reste de la boucle
 * de l'hôte, dont son dessin), en µs, sur les 2 dernières secondes ; dessins demandés ; son. Seulement si
 * /Guests/<nom>/diag.on existe (lu au lancement) : l'écriture sur la carte bloque la boucle des dizaines de ms, plus
 * que la réserve de son (23 ms) : craquements et tempo instable (constaté le 30/11 avec le diagnostic toujours actif).
 * Cause trouvée grâce à lui : voir card_load_step. (d_on : déclaré en haut, lu par init) */
static uint32_t d_ticks, d_draws, d_slice_max, d_tick_max, d_gap_max, d_end_cyc, d_ms, d_writes, d_under0;
static uint32_t d_slice_all, d_slice_all_ms, d_tick_all;   /* maxima depuis le lancement (pas remis à zéro) */
static char d_buf[512];
static int d_put(int n, const char *k, uint32_t v)
{
    char t[12];
    int i = 0;
    while (*k && n < (int)sizeof d_buf - 16)
        d_buf[n++] = *k++;
    do
        t[i++] = (char)('0' + v % 10u), v /= 10u;
    while (v);
    while (i)
        d_buf[n++] = t[--i];
    d_buf[n++] = '\n';
    return n;
}
static void diag_out(uint32_t t)
{
    int n = 0;
    n = d_put(n, "ms=", t);
    n = d_put(n, "ecrits=", ++d_writes);
    n = d_put(n, "ticks_2s=", d_ticks);
    n = d_put(n, "tranche_max_us=", d_slice_max / (PP_HZ / 1000000u));
    n = d_put(n, "tick_max_us=", d_tick_max / (PP_HZ / 1000000u));
    n = d_put(n, "hors_tick_max_us=", d_gap_max / (PP_HZ / 1000000u));
    n = d_put(n, "dessins_2s=", d_draws);
    n = d_put(n, "tranche_max_depuis_lancement_us=", d_slice_all / (PP_HZ / 1000000u));
    n = d_put(n, "tranche_max_a_ms=", d_slice_all_ms);
    n = d_put(n, "tick_max_depuis_lancement_us=", d_tick_all / (PP_HZ / 1000000u));
    n = d_put(n, "co_state=", (uint32_t)co_state);
    n = d_put(n, "rendues_tranche=", y_slice);
    n = d_put(n, "rendues_attente=", y_idle);
    n = d_put(n, "tours_dma=", rounds);
    n = d_put(n, "trous_2s=", under - d_under0);
    n = d_put(n, "trous_total=", under);
    n = d_put(n, "reserve=", ring_fill());
    n = d_put(n, "lcd_ecritures=", lcd_gen);
    host->file_write("diag.txt", d_buf, (unsigned int)n);
    d_ticks = d_draws = d_slice_max = d_tick_max = d_gap_max = 0;
    d_under0 = under;
}
static void tick(void)
{
    static uint32_t led_ms, scr_ms, sig_last, band_ms;
    uint32_t t, c0 = CYCCNT, c1;
    if (d_end_cyc && c0 - d_end_cyc > d_gap_max)
        d_gap_max = c0 - d_end_cyc;
    d_ticks++;
    if (load_phase != 3 || !fw_sp) {                 /* carte pas encore en RAM : un bout par tick, image d'attente */
        static uint32_t pct_last = 0xFFFFFFFFu;
        uint32_t p;
        if (load_phase != 3)
            card_load_step();
        if (load_phase == 3 && !fw_sp) {
            GPIOD_REAL->IDR = card_blocks ? 0u : GPIO_PIN_1;   /* détection de la carte (PD1 : 0 = présente) */
            co_start();
        }
        p = card_load_pct();
        if (p != pct_last) {
            char t[8];
            pct_last = p;
            fill(0, 0, 240, 240, C_BG);
            text(30, 90, "CHARGEMENT", 2, RGB(225, 238, 255));
            num(t, p);
            text(84, 130, t, 3, RGB(255, 170, 40));
            text(84 + (int)strlen(t) * 18, 130, "%", 3, RGB(255, 170, 40));
            host->screen(fb, 0, 240, 0);
        }
        d_end_cyc = CYCCNT;
        return;
    }
    if (co_state != 2) {
        slice_t0 = CYCCNT;
        co_switch(&host_sp, fw_sp);                  /* le firmware tourne jusqu'à sa prochaine rendue */
        c1 = CYCCNT - slice_t0;
        if (c1 > d_slice_max)
            d_slice_max = c1;
        if (c1 > d_slice_all)
            d_slice_all = c1, d_slice_all_ms = host->millis();
    }
    t = host->millis();
    if (t - led_ms >= 20u) {
        led_ms = t;
        leds_out();
    }
    if (t - scr_ms >= 33u && draw_sig() != sig_last) {
        scr_ms = t;
        sig_last = draw_sig();
        draw();
        d_draws++;
    }
    if (t - band_ms >= 250u) {
        band_ms = t;
        bands_out();
    }
    card_flush();
    if (d_on && t - d_ms >= 2000u) {
        d_ms = t;
        diag_out(t);
    }
    d_end_cyc = CYCCNT;
    if (d_end_cyc - c0 > d_tick_max)
        d_tick_max = d_end_cyc - c0;
    if (d_end_cyc - c0 > d_tick_all)
        d_tick_all = d_end_cyc - c0;
}

#ifndef LXR_NAME
#define LXR_NAME "LXR-02"
#endif
PGI_GUEST_BANDS(LXR_NAME, init, audio, event, tick, bands);
