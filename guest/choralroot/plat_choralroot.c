/* ChoralRoot FM-1 (Quixotic7/ChoralRootFM1, GPL-3.0 ; instrument d'accords façon Orchid, sur Felucca) en invité PGI sur
 * le Play+ (Avrek OS). Code à nous (AvrekStudio) ; on ne touche à rien dans ChoralRoot.
 *
 * Ce qu'on compile : la moitié « firmware » de son émulateur (tools/emu/emu_fw.c : les sources du firmware par
 * emu_firmware.h, la HAL d'emu_hal_fw.h, les crochets emu_fw_* d'emu_hooks.h), comme le fait son émulateur Mac, avec
 * nos en-têtes d'hôte vides (guest/sdk/hostshim) et ceux de CoralFlower (guest/coralflower/shim : le verrou CPU de
 * l'émulateur = le masquage des interruptions ; clock_gettime = le compteur de cycles). CoralFlower descend de
 * ChoralRoot : même émulateur, même montage (son sous l'interruption audio, interface dans la boucle).
 * ChoralRoot a retiré son émulateur web (tools/emu/web/emu_web.c, commit 66ea841) : la couche web_* qu'avait
 * CoralFlower est donc refaite ici, sur emu_hal (cr_buttons, cr_keys, cr_enc, cr_leds...).
 *
 * La flash simulée (1 Mo : réglages, sons, boucles) est gardée sur la carte (/Guests/CHORALROOT/flashNN.bin, par
 * morceaux, webapi_pgi.h) : lue dans cr_stage avant le démarrage, puis par emu_flash_open à travers nos fopen / fread.
 * Un seul cœur : le « second cœur » de ChoralRoot (la basse, cr_cpu1.h) tourne en ligne, comme dans son émulateur.
 * Licence : GPL-3.0 ; le .pgi est pour un usage personnel, ne pas le distribuer. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "pgi_guest.h"
static const struct pgi_host *host;

/* ---- la flash : emu_flash_open lit « le fichier » emu_flash_path ; ici, la copie lue sur la carte ---- */
#define CR_FLASH_SIZE 0x100000u
static uint8_t cr_stage[CR_FLASH_SIZE];
static uint32_t cr_stage_len, cr_stage_pos;
static FILE cr_fh;
static FILE *cr_fopen(const char *p, const char *m)
{
    (void)p;
    if (m[0] == 'r' && !cr_stage_len)
        return 0;                               /* rien sur la carte : emu_flash_open part d'une flash effacée */
    cr_stage_pos = 0;
    return &cr_fh;
}
static size_t cr_fread(void *d, size_t sz, size_t n, FILE *f)
{
    uint32_t want = (uint32_t)(sz * n), have = cr_stage_len > cr_stage_pos ? cr_stage_len - cr_stage_pos : 0u;
    (void)f;
    if (want > have)
        want = have;
    memcpy(d, cr_stage + cr_stage_pos, want);
    cr_stage_pos += want;
    return sz ? want / sz : 0;
}
static size_t cr_fwrite(const void *p, size_t sz, size_t n, FILE *f) { (void)p, (void)sz, (void)f; return n; }
static int cr_fseek(FILE *f, long o, int w) { (void)f, (void)o, (void)w; return 0; }
#undef fopen
#undef fread
#undef fwrite
#undef fseek
#define fopen cr_fopen
#define fread cr_fread
#define fwrite cr_fwrite
#define fseek cr_fseek

#include "emu_fw.c"

#undef fopen
#undef fread
#undef fwrite
#undef fseek
#undef __attribute__                            /* (tests/hostsim.c le définit à vide pour le firmware) */

/* ---- entrées : comme le faisait emu_web.c (retiré) ---- */
static void cr_keys(uint32_t m)                 /* bit n = touche n (0 = F3 .. 26 = G5) */
{
    m &= (1u << EMU_NKEY) - 1u;
    emu_hal.keys_tap |= m & ~emu_hal.keys;      /* (un appui plus court qu'une milliseconde compte quand même) */
    emu_hal.keys = m;
}
static void cr_buttons(uint32_t m)              /* bit i = étiquette i (EMU_B_* = B_* de panel.c) -> la matrice */
{
    uint32_t i, b = 0;
    for (i = 0; i < EMU_NB; i++)
        if (m & (1u << i))
            b |= 1u << emu_hal.btn_id[i];
    emu_hal.buttons_tap |= b & ~emu_hal.buttons;
    emu_hal.buttons = b;
}
static void cr_enc(int role, int32_t n)         /* rôle EMU_E_* (= EN_*), n crans, + = sens horaire */
{
    if (role >= 0 && role < EMU_NE - 1)
        emu_hal.enc[emu_hal.enc_id[role]] += n * emu_hal.enc_dir[role];
}
static void cr_master(int32_t v) { emu_hal.master = v < 0 ? 0 : v > 1023 ? 1023 : v; }

/* ---- LED : emu_hal.led / led_mid / led_dim / led_faint, par colonne de la matrice ; id 0..13 boutons, 14.. touches ---- */
static int cr_led_of(int id)                    /* 2 allumée, 3 moyenne, 1 faible, 4 très faible, 0 éteinte */
{
    int r, c;
    for (r = 1; r < 5; r++)
        for (c = 0; c < EMU_NCOL; c++)
            if (emu_keymap[r][c] == id)
                return (emu_hal.led[c] >> r) & 1u ? 2 : (emu_hal.led_mid[c] >> r) & 1u ? 3
                       : (emu_hal.led_dim[c] >> r) & 1u ? 1 : (emu_hal.led_faint[c] >> r) & 1u ? 4 : 0;
    return 0;
}
static uint32_t cr_led_bits(int keys, int lit)  /* allumées (et moyennes) ou faibles (et très faibles), en masque */
{
    uint32_t m = 0;
    int i, n = keys ? EMU_NKEY : EMU_NB;
    for (i = 0; i < n; i++) {
        int v = cr_led_of(keys ? 14 + i : emu_hal.btn_id[i]);
        if (lit ? (v == 2 || v == 3) : (v == 1 || v == 4))
            m |= 1u << i;
    }
    return m;
}

/* ---- le temps : la boucle du Play+ fait avancer l'horloge du firmware (emu_fw_tick par ms), puis une image toutes
 * les 15 ms (emu_fw_frame, la boucle de main.c) ou la lecture des touches entre deux (emu_fw_idle) ; le son sous
 * l'interruption audio (emu_fw_audio : l'ISR ALNK0 du FM-1, 128 trames) ---- */
static uint32_t cr_ms, cr_last_frame, cr_t0;
static uint8_t cr_booted, cr_started;
static void cr_boot(void)
{
    emu_fw_options("flash", 0, 0, 0);           /* une flash « avec fichier » : cr_stage en entrée, rien en sortie */
    emu_hal.ready = 2;                          /* temps simulé pendant le démarrage (emu_fw_init : emu_sim) */
    emu_fw_init(0);
    cr_booted = 1;
}
static void cr_loop(uint32_t now)
{
    uint32_t target, k = 0;
    if (!cr_booted)
        return;
    if (!cr_started) {
        cr_started = 1;
        cr_t0 = now - cr_ms;
        emu_sim = 0;                            /* fm1_ticks = le vrai temps (shim/time.h de CoralFlower) : la mesure de
                                                 * charge et le délestage des voix de ChoralRoot voient le vrai coût */
    }
    target = now - cr_t0;
    if (target - cr_ms > 200u && target - cr_ms < 0x80000000u) {
        cr_t0 += target - cr_ms - 20u;          /* (long arrêt, écriture sur la carte : on ne rattrape pas tout) */
        target = now - cr_t0;
    }
    while ((int32_t)(target - cr_ms) > 0 && k++ < 20u)
        emu_fw_tick(cr_ms++);
    if (cr_ms - cr_last_frame >= 15u) {
        cr_last_frame = cr_ms;
        emu_fw_frame();
    } else
        emu_fw_idle();
}
static int16_t cr_blk[2 * 128];
static void cr_isr(short *l, short *r, unsigned int n)
{
    unsigned int i, k, m;
    if (!cr_booted)
        return;
    for (k = 0; k < n; k += m) {
        m = n - k > 128u ? 128u : n - k;
        emu_stall_blocks = 0;                   /* (l'émulateur imite le son coupé d'un effacement de secteur du FM-1 :
                                                 * ici rien ne bloque, pas de trou) */
        emu_fw_audio(cr_blk, m);
        for (i = 0; i < m; i++)
            l[k + i] = cr_blk[2 * i], r[k + i] = cr_blk[2 * i + 1];
    }
}
static float cr_zero[1024];
static void cr_render(uint32_t n) { (void)n; }  /* (inutilisé : WA_LOOP) */

#define WA_LOOP(now) cr_loop(now)
#define WA_ISR(l, r, n) cr_isr(l, r, n)
#define WA_NAME "CHORALROOT"
#define WA_BOOT() cr_boot()
#define WA_RENDER(n) cr_render(n)
#define WA_OUT_L cr_zero
#define WA_OUT_R cr_zero
#define WA_SCREEN() emu_hal.lcd
#define WA_BUTTONS(m) cr_buttons(m)
#define WA_KEYS(m) cr_keys(m)
#define WA_ENC(r, n) cr_enc((int)(r), n)
#define WA_MASTER(v) cr_master((int32_t)(v))
#define WA_LIT_BUTTONS() cr_led_bits(0, 1)
#define WA_LIT_KEYS() cr_led_bits(1, 1)
#define WA_DIM_BUTTONS() cr_led_bits(0, 0)
#define WA_DIM_KEYS() cr_led_bits(1, 0)
#define WA_NOR() emu_flash
#define WA_NOR_SIZE() EMU_FLASH_SIZE
#define WA_NOR_STAGE() cr_stage
#define WA_NOR_STAGED(n) (cr_stage_len = (n))
#define WA_FLASH_WRITES() emu_flash_writes
#include "webapi_pgi.h"
