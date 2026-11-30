/* L'hôte d'fm1-dock (hb_host_t, ~/src/fm1-dock/firmware/dock/hb_module.h) refait hors du FM-1, pour FM-1 SID
 * (joakimeriksson/fm1-sid, son module dock/fm1sid_module.c tel quel) : sur le Play+ (plat_fm1sid.c, Avrek OS) et
 * dans le banc de captures sur PC (captures/harness.c). Code à nous (AvrekStudio).
 *
 * Ce que le module attend de l'hôte, et ce qu'on en fait :
 *   - blit : l'écran 240 x 240 RGB565, pixels dans l'ordre du panneau (octets inversés : le RGB() de fm1sid.c) ->
 *     hh_fb, recopié tel quel vers l'écran du Play+ ;
 *   - led(id, 0 / 1 allumée / 2 lueur) : boutons 0..13 (HB_BTN_*), touches 14..40 -> hh_led ;
 *   - les banques de flash (bank_load_n / bank_save_n / bank_free : les chansons du GoatTracker, firmware/store.c) :
 *     HH_NBANK banques de 8 Ko dans hh_nor (4 octets de longueur, puis les données ; 0xFFFFFFFF = vide, comme une
 *     flash effacée), gardé sur la carte par webapi_pgi.h (WA_NOR) ;
 *   - master : le gain du potard MASTER (Q12), que l'hôte applique (hh_mix) ;
 *   - le reste (texte, canevas, journal, MIDI sortant, réglages) : vide, le module ne s'en sert pas (HB_F_SCREEN).
 * Le fichier qui inclut fournit hh_now_ms() et hh_now_ticks() (24 MHz), puis inclut le module. */
#ifndef HBHOST_H
#define HBHOST_H
#include <stdint.h>
#include "hb_module.h"
#undef ms                                       /* (fm1sid.c : « #define ms fm1_ms », pas ici) */

#define HH_NBANK 52u                            /* 1 + 16 emplacements x 3 banques (store.c ST_BANKS), et un peu */
#define HH_BANK 8192u
static uint16_t hh_fb[240 * 240];
static uint8_t hh_led[48];
static uint8_t hh_nor[HH_NBANK * HH_BANK] __attribute__((aligned(4)));
static uint32_t hh_writes;                      /* banques écrites (webapi_pgi.h : la carte à mettre à jour) */
static int32_t hh_master = 724;                 /* le potard MASTER, 0..1023 */
static uint32_t hh_now_ms(void);
static uint32_t hh_now_ticks(void);

static void hh_nor_erase(void)
{
    uint32_t i;
    for (i = 0; i < sizeof hh_nor; i++)
        hh_nor[i] = 0xFFu;
}
static uint32_t hh_len(uint32_t idx) { uint32_t n; uint8_t *b = hh_nor + idx * HH_BANK;
    n = (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
    return n > HB_BANK_MAX ? 0u : n; }
static int hh_bank_load_n(uint32_t idx, void *p, uint32_t n)
{
    uint32_t len, i;
    if (idx >= HH_NBANK || !(len = hh_len(idx)))
        return -1;
    if (p) {
        if (len > n)
            len = n;
        for (i = 0; i < len; i++)
            ((uint8_t *)p)[i] = hh_nor[idx * HH_BANK + 4u + i];
    }
    return (int)len;
}
static int hh_bank_save_n(uint32_t idx, const void *p, uint32_t n)
{
    uint8_t *b;
    uint32_t i;
    if (idx >= HH_NBANK || n > HB_BANK_MAX)
        return -1;
    b = hh_nor + idx * HH_BANK;
    if (!n || !p) {                             /* (n 0 : la banque effacée) */
        b[0] = b[1] = b[2] = b[3] = 0xFFu;
    } else {
        b[0] = (uint8_t)n, b[1] = (uint8_t)(n >> 8), b[2] = (uint8_t)(n >> 16), b[3] = (uint8_t)(n >> 24);
        for (i = 0; i < n; i++)
            b[4u + i] = ((const uint8_t *)p)[i];
    }
    hh_writes++;
    return 0;
}
static uint32_t hh_bank_free(void)
{
    uint32_t i, f = 0;
    for (i = 1; i < HH_NBANK; i++)
        if (!hh_len(i))
            f += HB_BANK_MAX;
    return f;
}
static int hh_bank_load(void *p, uint32_t n) { return hh_bank_load_n(0, p, n) > 0 ? 0 : -1; }
static int hh_bank_save(const void *p, uint32_t n) { return hh_bank_save_n(0, p, n); }

static void hh_blit(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t *px)
{
    int32_t r, c;
    for (r = 0; r < h; r++)
        for (c = 0; c < w; c++)
            if (y + r >= 0 && y + r < 240 && x + c >= 0 && x + c < 240)
                hh_fb[(y + r) * 240 + x + c] = px[r * w + c];
}
static void hh_fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t r, k;
    c = (uint16_t)(c << 8 | c >> 8);            /* (fill : RGB565 ordinaire, comme HB_RGB) */
    for (r = 0; r < h; r++)
        for (k = 0; k < w; k++)
            if (y + r >= 0 && y + r < 240 && x + k >= 0 && x + k < 240)
                hh_fb[(y + r) * 240 + x + k] = c;
}
static void hh_led_set(uint32_t id, uint32_t on) { if (id < sizeof hh_led) hh_led[id] = (uint8_t)on; }
static uint32_t hh_rand_s = 0x12345678u;
static uint32_t hh_rand(void) { hh_rand_s ^= hh_rand_s << 13; hh_rand_s ^= hh_rand_s >> 17; hh_rand_s ^= hh_rand_s << 5; return hh_rand_s; }
static uint32_t hh_master_q12(void) { return (uint32_t)hh_master * 4096u / 1023u; }
static void hh_log(const char *s) { (void)s; }
static void hh_log_u32(const char *s, uint32_t v) { (void)s, (void)v; }
static void hh_text(int32_t x, int32_t y, int32_t w, uint32_t big, const char *s, uint16_t fg, uint32_t center)
{ (void)x, (void)y, (void)w, (void)big, (void)s, (void)fg, (void)center; }
static int32_t hh_text_w(uint32_t big, const char *s) { int32_t n = 0; while (s[n]) n++; return n * (big ? 16 : 8); }
static void hh_cv_begin(int32_t w, int32_t h, uint16_t bg) { (void)w, (void)h, (void)bg; }
static void hh_cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { (void)x, (void)y, (void)w, (void)h, (void)c; }
static void hh_cv_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c) { (void)x0, (void)y0, (void)x1, (void)y1, (void)c; }
static void hh_cv_pixel(int32_t x, int32_t y, uint16_t c) { (void)x, (void)y, (void)c; }
static void hh_cv_text(int32_t x, int32_t y, uint32_t big, const char *s, uint16_t fg) { (void)x, (void)y, (void)big, (void)s, (void)fg; }
static void hh_cv_blit(int32_t x, int32_t y) { (void)x, (void)y; }
static int hh_load(void *p, uint32_t n) { (void)p, (void)n; return -1; }
static void hh_save(const void *p, uint32_t n) { (void)p, (void)n; }
static void hh_midi_send(uint32_t st, uint32_t d1, uint32_t d2) { (void)st, (void)d1, (void)d2; }
static void hh_key_base(uint32_t n) { (void)n; }

static const hb_host_t hh_host = {
    .abi = HB_ABI, .size = sizeof(hb_host_t),
    .ms = hh_now_ms, .ticks = hh_now_ticks, .log = hh_log, .log_u32 = hh_log_u32,
    .fill = hh_fill, .text = hh_text, .cv_begin = hh_cv_begin, .cv_rect = hh_cv_rect, .cv_line = hh_cv_line,
    .cv_pixel = hh_cv_pixel, .cv_text = hh_cv_text, .cv_blit = hh_cv_blit, .led = hh_led_set, .rand = hh_rand,
    .load = hh_load, .save = hh_save, .midi_send = hh_midi_send, .master = hh_master_q12, .blit = hh_blit,
    .text_w = hh_text_w, .bank_load = hh_bank_load, .bank_save = hh_bank_save,
    .bank_load_n = hh_bank_load_n, .bank_save_n = hh_bank_save_n, .bank_free = hh_bank_free,
    .board = HB_BOARD_FM1, .key_base = hh_key_base,
};

/* le panneau : ce que le Play+ (ou le script) tient, changé en événements ui() du module */
static uint32_t hh_btn_held, hh_key_held;
static void hh_buttons(uint32_t hb)             /* bit = HB_BTN_* */
{
    uint32_t d = hb ^ hh_btn_held, i;
    hh_btn_held = hb;
    for (i = 0; i < 14u; i++)
        if (d >> i & 1u)
            hb_module.ui((hb >> i & 1u ? HB_EV_BTN_DOWN : HB_EV_BTN_UP) | i, 0);
}
static void hh_keys(uint32_t k)                 /* bit n = touche n (0 = F3 .. 26 = G5) */
{
    uint32_t d = k ^ hh_key_held, i;
    hh_key_held = k;
    for (i = 0; i < 27u; i++)
        if (d >> i & 1u)
            hb_module.ui((k >> i & 1u ? HB_EV_KEY_DOWN : HB_EV_KEY_UP) | i, k >> i & 1u ? 100 : 0);
}
static void hh_enc(uint32_t id, int32_t n) { if (n) hb_module.ui(HB_EV_ENC | id, n); }   /* id HB_ENC_* */

/* le son : render ajoute n trames stéréo Q15 dans out ; le gain du MASTER, puis 16 bits */
static int32_t hh_acc[2 * 256];
static void hh_mix(int16_t *l, int16_t *r, uint32_t n)
{
    uint32_t i, g = hh_master_q12();
    for (i = 0; i < 2u * n; i++)
        hh_acc[i] = 0;
    hb_module.render(hh_acc, n);
    for (i = 0; i < n; i++) {
        int32_t a = (int32_t)(((int64_t)hh_acc[2u * i] * g) >> 12), b = (int32_t)(((int64_t)hh_acc[2u * i + 1u] * g) >> 12);
        l[i] = (int16_t)(a > 32767 ? 32767 : a < -32768 ? -32768 : a);
        r[i] = (int16_t)(b > 32767 ? 32767 : b < -32768 ? -32768 : b);
    }
}
#endif
