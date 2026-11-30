/* Banc de captures de FM-1 SID sur PC (pour la page de câblage) : son module fm1-dock (dock/fm1sid_module.c) sur notre
 * hôte (../hbhost.h), en temps simulé, piloté par un script. Code à nous (AvrekStudio).
 *   harness SCRIPT : lignes « wait MS », « btn NOM [MS|down|up] », « key NOTE [MS|down|up] », « knob NOM +-N »,
 *   « master 0..1023 », « shot FICHIER.ppm ». Noms : OCT- OCT+ FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC ;
 *   SELECT ALGORITHM KNOB1..KNOB4 PRESETS ; notes F3..G5. */
#include <stdint.h>
static uint32_t sim_ms, spin;
static void sim_step(void);
static uint32_t hh_now_ms(void);
static uint32_t hh_now_ticks(void);
#include "fm1sid_module.c"                       /* (d'abord : il déclare memcpy / memset à sa façon) */
#include "hbhost.h"
#include <stdio.h>
int atoi(const char *);
static int st_eq(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static unsigned st_len(const char *a) { unsigned n = 0; while (a[n]) n++; return n; }
#define strcmp(a, b) (!st_eq(a, b))
#define strlen st_len
static int strncmp_(const char *a, const char *b, unsigned n) { while (n && *a && *a == *b) a++, b++, n--; return n ? *a - *b : 0; }
#define strncmp strncmp_

static uint32_t hh_now_ms(void)
{
    if (++spin > 2000u) {                       /* (le module attend parfois l'audio : fm1_delay_ms) */
        spin = 0;
        sim_step();
    }
    return sim_ms;
}
static uint32_t hh_now_ticks(void) { return sim_ms * 24000u + spin; }
static uint64_t frames;
static void sim_step(void)                      /* une milliseconde : le son qui tombe, sans dessiner */
{
    int16_t l[128], r[128];
    sim_ms++;
    while (frames + 128u <= (uint64_t)sim_ms * 44100u / 1000u) {
        hh_mix(l, r, 128);
        frames += 128u;
    }
}
static void run(uint32_t ms)
{
    while (ms--) {
        sim_step();
        spin = 0;
        hb_module.draw(0);
    }
}
static const char *BTN[14] = {"OCT-", "OCT+", "FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"};
static const char *ENC[7] = {"SELECT", "ALGORITHM", "KNOB1", "KNOB2", "KNOB3", "KNOB4", "PRESETS"};
static int note_idx(const char *s)              /* F3 = 0 .. G5 = 26 */
{
    static const char *N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    int i, o;
    for (i = 11; i >= 0; i--)
        if (!strncmp(s, N[i], strlen(N[i])) && s[strlen(N[i])] >= '0' && s[strlen(N[i])] <= '9') {
            o = s[strlen(N[i])] - '0';
            return o * 12 + i - (3 * 12 + 5);
        }
    return -1;
}
static void shot(const char *p)
{
    FILE *f = fopen(p, "wb");
    int i;
    if (!f) return;
    fprintf(f, "P6 240 240 255\n");
    for (i = 0; i < 240 * 240; i++) {
        uint16_t v = (uint16_t)(hh_fb[i] << 8 | hh_fb[i] >> 8);
        fputc((v >> 11) * 255 / 31, f); fputc((v >> 5 & 63) * 255 / 63, f); fputc((v & 31) * 255 / 31, f);
    }
    fclose(f);
    printf("screenshot: %s\n", p);
}
int main(int argc, char **argv)
{
    char line[256], a[64], b[64], c[64];
    FILE *f = argc > 1 ? fopen(argv[1], "r") : stdin;
    hh_nor_erase();
    hb_module.init(&hh_host);
    run(200);
    while (f && fgets(line, sizeof line, f)) {
        int n = sscanf(line, "%63s %63s %63s", a, b, c), i, id = -1;
        if (n < 1 || a[0] == '#') continue;
        if (!strcmp(a, "wait")) run((uint32_t)atoi(b));
        else if (!strcmp(a, "shot")) shot(b);
        else if (!strcmp(a, "master")) hh_master = atoi(b);
        else if (!strcmp(a, "knob")) {
            for (i = 0; i < 7; i++) if (!strcmp(b, ENC[i])) id = i;
            if (id >= 0) { hh_enc((uint32_t)id, atoi(c)); run(1); }
        } else if (!strcmp(a, "btn") || !strcmp(a, "key")) {
            uint32_t bit;
            if (a[0] == 'b') { for (i = 0; i < 14; i++) if (!strcmp(b, BTN[i])) id = i; }
            else id = note_idx(b);
            if (id < 0) { printf("? %s", line); continue; }
            bit = 1u << id;
            if (n >= 3 && !strcmp(c, "down")) { if (a[0] == 'b') hh_buttons(hh_btn_held | bit); else hh_keys(hh_key_held | bit); run(1); }
            else if (n >= 3 && !strcmp(c, "up")) { if (a[0] == 'b') hh_buttons(hh_btn_held & ~bit); else hh_keys(hh_key_held & ~bit); run(1); }
            else {
                if (a[0] == 'b') hh_buttons(hh_btn_held | bit); else hh_keys(hh_key_held | bit);
                run(n >= 3 ? (uint32_t)atoi(c) : 100u);
                if (a[0] == 'b') hh_buttons(hh_btn_held & ~bit); else hh_keys(hh_key_held & ~bit);
                run(1);
            }
        }
    }
    return 0;
}
