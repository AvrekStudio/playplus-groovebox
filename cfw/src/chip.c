/* CHIP (moteur de synthé de Polyend, format .psyn, licence MIT) à la place du modèle DIRT, sous le Play+ d'origine.
 * Demande du propriétaire le 30/11/2026 ; étude : docs/analyses/moteurs-espace.md ; ce fichier : docs/analyses/chip.md.
 *
 * Le Play+ 1.3.0 ne charge pas de .psyn. Ici, Avrek OS joue l'hôte :
 *   - au passage au Play+ d'origine (own.c, give_back), si le réglage « DIRT : CHIP » est mis (/avrek.txt, 2e caractère)
 *     et que /Synths/CHIP.psyn existe : le fichier est lu en OCRAM (0x20200000 : vide sous le Play+ d'origine, mesuré
 *     sur la machine ; rapide et exécutable), ses relocations absolues appliquées, ses constructeurs appelés, puis son
 *     entrée psyn_plugin_entry reçoit notre table de services (chip_host) ;
 *   - les voix de DIRT (vtable 0x6008c830, trouvée le 30/11 : chaîne « DIRT » 0x60142934 dans le même code
 *     0x601417f4..0x60143349 ; « DIRT » est le 6e modèle de Synths > Synth N > Model) gardent leurs fonctions, sauf :
 *       case 2 (0x60141961) événements : on les passe à DIRT (il tient la liste des notes que le Play+ interroge) et
 *               aussi à CHIP (note, fin de note) ;
 *       case 3 (0x601418c9) réglage du patch (id, pointeur sur la valeur) : passé à DIRT, et traduit vers un
 *               réglage de CHIP (table dirt2chip) ;
 *       case 4 (0x60141889) rendu d'un bloc : objet, contexte (tempo, plage de pitch bend : même forme que
 *               PsynVoiceContext), entrée optionnelle (r2, r3, pile 0), sorties G / D de 128 flottants (pile +4, +8).
 *               Avec CHIP, DIRT n'est plus calculé : CHIP écrit les deux sorties ;
 *       case 6 (0x60141801) « voix active ? » (DIRT : octet +0x140) : celle de CHIP.
 *     Vérifié au virtuel : une sinusoïde écrite dans ces sorties sort du Play+.
 * Réglages : le Play+ affiche toujours les noms de DIRT ; ses potards changent les réglages de CHIP (table dirt2chip,
 * valeurs 0..1 de DIRT ramenées aux plages de CHIP, lues dans ses métadonnées au chargement).
 * Sous interruption (rendu, événements) : court, sans fichier ; seule allocation : la création d'une voix CHIP, prise
 * dans une zone en OCRAM (pas de libération). */
#include "cfw.h"
#include "target.h"

extern int fw_file_open(void *f, const char *path, u32 mode);
extern int fw_file_read(void *f, void *buf, u32 n);
extern void fw_file_close(void *f);
extern void fw_dirt_event(void *v, const void *ctx, const u8 *ev);
extern void fw_dirt_param(void *v, int id, const void *val);
extern void fw_dirt_render(void *v, const void *ctx, u32 i0, u32 i1, u32 i2, float *l, float *r);
extern int fw_dirt_active(void *v);

#define CHIP_BASE 0x20200000u           /* OCRAM : image du .psyn, puis les voix */
#define CHIP_END 0x2027F000u
#define CHIP_ST ((struct chip *)CHIP_END)   /* notre état : les 4 derniers Ko de l'OCRAM */
#define CHIP_MAGIC 0x50494843u          /* "CHIP" */
#define FA_READ 0x01
#define FILE_OBJ 0x70
#define NPAR 32
#define NVOI 8
#define MPU_RNR (*(volatile u32 *)0xE000ED98)
#define MPU_RBAR (*(volatile u32 *)0xE000ED9C)
#define MPU_RASR (*(volatile u32 *)0xE000EDA0)
#define SCB_ICIALLU (*(volatile u32 *)0xE000EF50)

/* les parties utiles de psyn_plugin.h (SDK de Polyend, MIT) : en-tête du fichier, tables d'appels */
struct psyn_hdr {
    u32 magic;
    u16 api, flags, id_wave, id_play;
    char code[8], disp[24], folder[16];
    u8 def_voices, max_voices, channels, aux;
    u32 code_size, rodata_size, data_size, bss_size, entry, init_off, init_n, reloc_n, res[8];
};
struct psyn_desc { const char *name; float def, min, max; u8 has_def, curve, macro_op, is_enum, cc, inv; u16 r; };
struct psyn_api {
    void (*create_metadata)(const void *patch, void *mb);
    int (*format_param)(const void *, int, float, char *, int);
    void *(*create_voice)(int idx);
    void (*destroy_voice)(void *v);
    void (*set_patch)(void *v, void *patch);
    void (*on_midi)(void *v, const void *ctx, const u8 *ev);
    void (*on_param)(void *v, int id, int has, float val);
    void (*render)(void *v, const void *ctx, float *l, float *r, float *const *aux, int naux);
    void (*post)(void *v, const void *ctx, float *l, float *r);
    void (*graph)(void *v, float *p, int n);
    int (*active)(void *v);
};

struct chip {
    u32 magic, on, brk, nvoi, rr;
    const struct psyn_api *api;
    float val[NPAR], min[NPAR], max[NPAR];
    u8 is_enum[NPAR];
    void *dirt[NVOI], *voice[NVOI];
};

/* ---- services de l'hôte (PsynHostApi) ---- */
static void *h_alloc(u32 size, u32 align)
{
    struct chip *c = CHIP_ST;
    u32 a = (c->brk + (align ? align - 1u : 7u)) & ~(align ? align - 1u : 7u);
    if (a + size > CHIP_END)
        return 0;
    c->brk = a + size;
    for (u32 i = 0; i < size; i++)
        ((u8 *)a)[i] = 0;
    return (void *)a;
}
static void h_free(void *p) { (void)p; }
static int h_get(const void *patch, int id, float *out)
{
    (void)patch;
    if (id < 0 || id >= NPAR)
        return 0;
    *out = CHIP_ST->val[id];
    return 1;
}
static void h_set(void *patch, int id, int has, float v, int src)
{
    (void)patch, (void)src;
    if (has && id >= 0 && id < NPAR)
        CHIP_ST->val[id] = v;
}
static int h_no(void) { return 0; }
static void h_nop(void) {}
static void h_meta_param(void *mb, int id, const struct psyn_desc *d)
{
    struct chip *c = CHIP_ST;
    (void)mb;
    if (id < 0 || id >= NPAR)
        return;
    c->min[id] = d->min;
    c->max[id] = d->max;
    c->is_enum[id] = d->is_enum;
    c->val[id] = d->has_def ? d->def : d->min;
}
static int h_meta_33(void) { return 0; }

/* PsynHostApi : version, fréquence, bloc, puis les fonctions dans l'ordre du SDK */
static const struct {
    u32 api;
    float rate;
    u32 block;
    const void *fn[19];
} chip_host = {1u, 44100.0f, 128u, {
    (const void *)h_alloc, (const void *)h_free, (const void *)h_get, (const void *)h_get, (const void *)h_set,
    (const void *)h_no,                                      /* patch_get_sample */
    (const void *)h_nop, (const void *)h_nop, (const void *)h_meta_param, (const void *)h_nop,  /* set_info, count, param, slot */
    (const void *)h_nop, (const void *)h_meta_33, (const void *)h_nop, (const void *)h_nop,     /* flat, 33, 33 sub, macro */
    (const void *)h_no, (const void *)h_no, (const void *)h_no, (const void *)h_nop, 0}};     /* fichiers : refusés */

/* ---- chargement (boucle principale, au passage au Play+ d'origine) ---- */
int chip_load(void)
{
    u8 f[FILE_OBJ] __attribute__((aligned(4)));
    struct chip *c = CHIP_ST;
    const struct psyn_hdr *h = (const struct psyn_hdr *)CHIP_BASE;
    u32 i, n, img, *rel;
    for (i = 0; i < sizeof(struct chip); i++)
        ((u8 *)c)[i] = 0;
    for (i = 0; i < FILE_OBJ; i++)
        f[i] = 0;
    if (!fw_file_open(f, "/Synths/CHIP.psyn", FA_READ))
        return 0;
    n = 0;
    for (;;) {
        int k = fw_file_read(f, (u8 *)CHIP_BASE + n, 4096u);
        if (k <= 0 || CHIP_BASE + n + 4096u * 2u > CHIP_END)
            break;
        n += (u32)k;
    }
    fw_file_close(f);
    img = h->code_size + h->rodata_size + h->data_size;
    if (h->magic != 0x4E595350u || h->api != 1u || 128u + img + h->reloc_n * 4u != n ||
        CHIP_BASE + 128u + img + h->bss_size > CHIP_END)
        return 0;
    /* l'image commence après l'en-tête : on la ramène à CHIP_BASE + 128 (adresse de chargement = base + 128) */
    rel = (u32 *)(CHIP_BASE + 128u + img);
    for (i = 0; i < h->reloc_n; i++) {
        if (rel[i] >> 30)               /* MOVW / MOVT : absents de CHIP (compilé avec -mword-relocations) */
            return 0;
        *(u32 *)(CHIP_BASE + 128u + rel[i]) += CHIP_BASE + 128u;
    }
    c->brk = CHIP_BASE + 128u + img;    /* .bss (puis les voix) après l'image ; les relocations sont écrasées */
    for (i = 0; i < h->bss_size; i++)
        ((u8 *)c->brk)[i] = 0;
    c->brk += h->bss_size;
    MPU_RNR = 15;                       /* OCRAM : normale, cache, exécutable (comme pour les invités) */
    MPU_RBAR = CHIP_BASE;
    MPU_RASR = 0x030B0001u | (18u << 1);   /* 512 Ko */
    __asm__ volatile("dsb\n isb" ::: "memory");
    for (i = CHIP_BASE; i < c->brk; i += 32u)
        *(volatile u32 *)0xE000EF68 = i;   /* DCCMVAC : le code écrit va en mémoire avant d'être exécuté */
    __asm__ volatile("dsb" ::: "memory");
    SCB_ICIALLU = 0;
    __asm__ volatile("dsb\n isb" ::: "memory");
    /* même ordre que le chargeur de Polyend (PsynLoader.cpp) : l'entrée d'abord (elle retient notre table de services,
     * dont les constructeurs ont besoin pour allouer), puis les constructeurs ; adresses Thumb (| 1) */
    c->api = ((const struct psyn_api *(*)(const void *))((CHIP_BASE + 128u + h->entry) | 1u))(&chip_host);
    if (!c->api)
        return 0;
    for (i = 0; i < h->init_n; i++) {
        u32 fn = *(u32 *)(CHIP_BASE + 128u + h->init_off + 4u * i);
        if (fn)
            ((void (*)(void))(fn | 1u))();
    }
    c->api->create_metadata(c, c);      /* plages et valeurs par défaut des réglages (h_meta_param ; constructeur non nul) */
    c->magic = CHIP_MAGIC;
    c->on = 1;
    return 1;
}

void chip_off(void)
{
    CHIP_ST->magic = 0;
}

static struct chip *chip_on(void)
{
    struct chip *c = CHIP_ST;
    return c->magic == CHIP_MAGIC && c->on ? c : 0;
}

/* voix CHIP de la voix DIRT v (créée à la première note) */
static void *voice_of(struct chip *c, void *v, int create)
{
    u32 i;
    for (i = 0; i < c->nvoi; i++)
        if (c->dirt[i] == v)
            return c->voice[i];
    if (!create)
        return 0;
    if (c->nvoi >= NVOI) {              /* table pleine (voix DIRT recréées, polyphonie changée) : on réattribue */
        i = c->rr++ % NVOI;
        c->dirt[i] = v;
        return c->voice[i];
    }
    c->voice[c->nvoi] = c->api->create_voice((int)c->nvoi);
    if (!c->voice[c->nvoi])
        return 0;
    c->api->set_patch(c->voice[c->nvoi], c);
    c->dirt[c->nvoi] = v;
    return c->voice[c->nvoi++];
}

/* ---- les cases de la vtable des voix DIRT (target.json) ---- */
void cfw_dirt_event(void *v, const void *ctx, const u8 *ev)
{
    struct chip *c = chip_on();
    fw_dirt_event(v, ctx, ev);
    if (c && (ev[0] == 4u || ev[0] == 5u)) {    /* note, fin de note : mêmes octets que PsynMidiEvent */
        u8 e[8] = {ev[0], ev[1], ev[2], ev[3], 0, 0, 0, 0};
        void *cv = voice_of(c, v, ev[0] == 4u);
        float pc[2] = {120.0f, 2.0f};
        (void)ctx;
        if (cv)
            c->api->on_midi(cv, pc, e);
    }
}

/* DIRT id -> CHIP id (0xFF : rien). DIRT (Edit patch, 30/11) : 0 Shape, 1 Warp, 2 Sub Mix, 3 Noise Mix, 4 Sub Mode,
 * 5 Pitch LFO, 6 Warp Env, 7 Warp LFO, 8.. Shaper, 13 Cutoff, 14 Resonance, 15 Type, 16 Env Amt, 17 Note Track,
 * 18 LFO Amt, 19..22 Mod ADSR, 23..26 Amp ADSR, 27 Mod Freq, 28 Waveform, 29 Retrigger, 30 Glide Mode, 31 Glide Time,
 * 32 Volume. CHIP : 0 Model, 1 Tune, 2 Fine, 3 Shape, 4 PwmRate, 5 PwmDepth, 6 SubMix, 7 ArpChord, 8 ArpSpeed,
 * 9 PitchSweep, 10 SweepTime, 11 VibRate, 12 VibDepth, 13..16 Amp ADSR, 17 Cutoff, 18 Resonance, 19 FilterEnv,
 * 20 Bitcrush, 21 Decimate, 22 PlayMode, 23 Glide, 24 Volume. */
static const u8 dirt2chip[33] = {
    0, 3, 6, 21, 7, 12, 9, 5,           /* Oscillator : modèle, forme, sub, décimation, arpège, vibrato, balayage, PWM */
    20, 10, 8, 4, 0xFF,                 /* Shaper : bitcrush, durée du balayage, vitesse d'arpège, vitesse PWM */
    17, 18, 22, 19, 1, 11,              /* Filter : coupure, résonance, mode de jeu, env., accord, vitesse du vibrato */
    2, 0xFF, 0xFF, 0xFF,                /* Mod ADSR : réglage fin */
    13, 14, 15, 16,                     /* Amp ADSR */
    0xFF, 0xFF, 0xFF, 0xFF, 23, 24};    /* Voice : glide, volume */

void cfw_dirt_param(void *v, int id, const float *val)
{
    struct chip *c = chip_on();
    u32 i, j;
    float x;
    fw_dirt_param(v, id, val);
    if (!c || id < 0 || id > 32 || !val || (j = dirt2chip[id]) == 0xFFu)
        return;
    x = *val;
    if (x < 0.0f)
        x = 0.0f;
    if (x <= 1.0f && !(id == 4 || id == 15 || id == 28 || id == 30))     /* 0..1 de DIRT -> plage de CHIP */
        x = c->min[j] + x * (c->max[j] - c->min[j]);
    else if (c->is_enum[j]) {           /* liste de DIRT -> liste de CHIP (même rang, borné) */
        if (x > c->max[j])
            x = c->max[j];
    }
    if (c->is_enum[j])
        x = (float)(int)(x + 0.5f);
    c->val[j] = x;
    for (i = 0; i < c->nvoi; i++)
        c->api->on_param(c->voice[i], (int)j, 1, x);
}

void cfw_dirt_render(void *v, const void *ctx, u32 i0, u32 i1, u32 i2, float *l, float *r)
{
    struct chip *c = chip_on();
    void *cv;
    u32 i;
    if (!c) {
        fw_dirt_render(v, ctx, i0, i1, i2, l, r);
        return;
    }
    for (i = 0; i < 128u; i++)
        l[i] = r[i] = 0.0f;
    cv = voice_of(c, v, 0);
    if (cv) {
        float pc[2];                    /* PsynVoiceContext : tempo, plage du pitch bend (début du contexte du Play+, borné) */
        pc[0] = ((const float *)ctx)[0];
        pc[1] = ((const float *)ctx)[1];
        if (!(pc[0] >= 20.0f && pc[0] <= 400.0f))
            pc[0] = 120.0f;
        if (!(pc[1] >= 0.0f && pc[1] <= 48.0f))
            pc[1] = 2.0f;
        c->api->render(cv, pc, l, r, 0, 0);
        if (c->api->post)
            c->api->post(cv, pc, l, r);
    }
}

int cfw_dirt_active(void *v)
{
    struct chip *c = chip_on();
    void *cv;
    if (!c)
        return fw_dirt_active(v);
    cv = voice_of(c, v, 0);
    return cv && c->api->active ? c->api->active(cv) : 0;
}
