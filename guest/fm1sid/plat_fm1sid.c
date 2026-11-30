/* FM-1 SID (joakimeriksson/fm1-sid, GPL-3.0 : lecteur de musiques C64 .sid / GoatTracker, éditeur GoatTracker, synthé
 * SID et son séquenceur, reSID 0.16) en invité PGI sur le Play+ (Avrek OS). Code à nous (AvrekStudio) ; on ne touche à
 * rien dans fm1-sid.
 *
 * Ce qu'on compile : son module fm1-dock tel quel (dock/fm1sid_module.c, qui inclut firmware/fm1sid.c sur
 * dock/dock_platform.h et le hb_fm1.h d'fm1-dock), sur notre hôte fm1-dock (hbhost.h : écran, LED, banques de flash,
 * MASTER), puis guest/sdk/webapi_pgi.h en mode son sous interruption : render() (l'interruption audio du module) dans
 * l'interruption audio du Play+, draw() (sa boucle) dans la boucle. Les morceaux : le paquet de dock/mkpack.py (la
 * musique d'fm1-sid et les exemples GoatTracker du dépôt), construit par build_fm1sid.py. Les chansons sauvées dans
 * l'éditeur vont dans les banques (hh_nor), gardées sur la carte (/Guests/FM1SID/flashNN.bin).
 * Licence : GPL-3.0 ; le .pgi est pour un usage personnel, ne pas le distribuer. */
#include <stdint.h>
#include "pgi_guest.h"
static const struct pgi_host *host;
static uint32_t hh_now_ms(void);
static uint32_t hh_now_ticks(void);
#include "fm1sid_module.c"
#include "hbhost.h"

static uint32_t hh_now_ms(void) { return host->millis(); }
static uint32_t hh_now_ticks(void) { return *(volatile uint32_t *)0xE0001004u / 25u; }   /* CYCCNT 600 MHz -> 24 MHz */

/* les étiquettes de webapi_pgi.h (B_* : l'ordre du panneau de Felucca) -> les id d'fm1-dock (HB_BTN_*) */
enum { B_FX, B_SCL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC, B_OCTDN, B_OCTUP, NB };
enum { EN_SELECT, EN_ALGO, EN_PRESET, EN_K1, EN_K2, EN_K3, EN_K4, NE };
static uint32_t fs_hb(uint32_t lab) { return lab < 12u ? lab + 2u : lab - 12u; }
static void fs_buttons(uint32_t m)
{
    uint32_t i, hb = 0;
    for (i = 0; i < NB; i++)
        if (m >> i & 1u)
            hb |= 1u << fs_hb(i);
    hh_buttons(hb);
}
static const uint8_t FS_ENC[NE] = {HB_ENC_SELECT, HB_ENC_ALGORITHM, HB_ENC_PRESETS, HB_ENC_KNOB1, HB_ENC_KNOB2,
                                   HB_ENC_KNOB3, HB_ENC_KNOB4};
static uint32_t fs_leds(int keys, uint32_t v)   /* masque des LED à v (1 allumée, 2 lueur) */
{
    uint32_t i, m = 0;
    for (i = 0; i < (keys ? 27u : (uint32_t)NB); i++)
        if (hh_led[keys ? 14u + i : fs_hb(i)] == v)
            m |= 1u << i;
    return m;
}

static uint8_t fs_booted;
static void fs_boot(void)
{
    hb_module.init(&hh_host);
    fs_booted = 1;
}
static void fs_loop(uint32_t now)
{
    (void)now;
    if (fs_booted)
        hb_module.draw(0);
}
static void fs_isr(short *l, short *r, unsigned int n)
{
    unsigned int k, m;
    if (!fs_booted)
        return;
    for (k = 0; k < n; k += m) {
        m = n - k > 128u ? 128u : n - k;
        hh_mix((int16_t *)l + k, (int16_t *)r + k, m);
    }
}
static float fs_zero[1024];
static void fs_render(uint32_t n) { (void)n; }  /* (inutilisé : WA_LOOP) */

#define WA_LOOP(now) fs_loop(now)
#define WA_ISR(l, r, n) fs_isr(l, r, n)
#define WA_NAME "FM1SID"
#define WA_BOOT() fs_boot()
#define WA_RENDER(n) fs_render(n)
#define WA_OUT_L fs_zero
#define WA_OUT_R fs_zero
#define WA_SCREEN() hh_fb
#define WA_BUTTONS(m) fs_buttons(m)
#define WA_KEYS(m) hh_keys(m)
#define WA_ENC(r, n) hh_enc(FS_ENC[(r) % NE], n)
#define WA_MASTER(v) (hh_master = (int32_t)(v))
#define WA_LIT_BUTTONS() fs_leds(0, 1)
#define WA_LIT_KEYS() fs_leds(1, 1)
#define WA_DIM_BUTTONS() fs_leds(0, 2)
#define WA_DIM_KEYS() fs_leds(1, 2)
#define WA_NOR() hh_nor
#define WA_NOR_SIZE() ((uint32_t)sizeof hh_nor)
#define WA_NOR_ERASE() hh_nor_erase()
#define WA_FLASH_WRITES() hh_writes
#include "webapi_pgi.h"
