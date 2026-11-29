/* Play+ d'origine, mode « une piste » de View (Avrek OS 0.7.0, 28/11/2026, demandé par le propriétaire).
 *
 * Pistes sample seulement (groupe audio ; en MIDI / synthé, View reste celui de Polyend). View alterne entre la
 * grille d'origine (8 pistes, une par rangée) et ce mode, qui remplace le clavier chromatique de Polyend :
 *   - rangées 1 à 4 (16 colonnes) : les 64 pas de la piste choisie, 16 par rangée ;
 *   - rangées 5 et 6 : éteintes ;
 *   - rangées 7 et 8 : un clavier chromatique, blanches en bas (C3 à D5), noires au-dessus de la blanche qui suit ;
 *   - bloc, colonne 20 (la plus à droite) : le choix de la piste, 1 en haut à 8 en bas ; colonnes 17 à 19 :
 *     éteintes et sans effet pour l'instant (29/11).
 * Dans la grille d'origine de Polyend (l'autre layout de View), les 16 colonnes ne touchent plus aux pas (29/11).
 * Une piste choisie = ses pas et son pas modèle (work step : ce que reçoit un pas posé, ce que règlent les potards
 * sans pas tenu) : on garde le pas modèle de chaque piste (pv_ws) et on l'échange au changement de piste.
 *
 * Comment : on ne réécrit pas le séquenceur de Polyend, on lui passe nos pads. Le listener de contrôles d'origine
 * (fw_input_listener, table 0x6007b27c) est remplacé par piste_listener_vt quand Avrek OS rend la main (give_back) : un
 * pas (rangée r, colonne c) devient pour Polyend le pad (piste choisie, c) avec sa page affichée mise à r (app +
 * 0x2448, relevée au virtuel : Shift + colonnes 17..20 la mettent à 0..3, un pas posé alors va à 16 x page + c ;
 * probe_steps4.py). Poser, effacer, tenir + potard, copier / coller : le code de Polyend, tel quel. Une touche du
 * clavier : un tour du potard Note (index 1, un cran = un demi-ton, probe_steps3.py) de l'écart entre la note voulue
 * et celle du pas tenu (sinon du pas modèle) : Polyend l'applique et la fait entendre comme d'habitude.
 * LED : les pads à nous (toute la grille et tout le bloc) sont écrits ici (fw_led_encode) ; les écritures de Polyend sur
 * eux sont ignorées (own.c cfw_own_led_set / cfw_own_led_blink, piste_owns). En sortant du mode, Polyend redessine
 * tout (vtable de son mode de pads : +0x2c pad, +0x30 colonne de côté ; notes FreePlay).
 * Adresses (application 0x20018c18 = fw_app_holder) : groupe audio / MIDI app+0xe8 (1 = MIDI, probe_steps3), vue du
 * pattern *(app+0xc0) (sélection app+0x64, +0x5c), pas modèle *(app+0xe0) (sélection +0x7c), mode des pads
 * *(app+0x38+0x24b4), séquenceur *(app+0x10) : vt+8 pattern joué, vt+0x28 en lecture ; tête de lecture de la piste
 * t : pattern joué + 0x24 + t x 0xbb4 (probe_steps3). Pas : vt+0x0c allumé, vt+0x18 getParam(i, s16 *) ; piste : vt+0
 * pas, vt+4 longueur. */
#include "cfw.h"
#include "target.h"

extern char fw_input_listener[];
extern char fw_pad_leds[];
extern void fw_led_encode(void *led, u32 i, u32 r, u32 g, u32 b);
extern void *volatile fw_app_holder;
extern volatile u32 fw_millis;
extern void fw_preview_on(void *seq, void *step);
extern void fw_preview_off(void *seq, void *step, u32 note);

#include "own.h"

typedef void (*ev_fn)(void *, u32, u32, u32);
#define APP ((u8 *)fw_app_holder)
#define PV_PAGE 0x2448
#define PV_GROUP 0xe8
#define BTN_VIEW 11
#define BTN_SHIFT 10
#define BTN_PLAY 8
#define KB_BASE 48                      /* la 1re blanche (C3 de Polyend : 60 = la hauteur du sample) */

static ev_fn orig(struct own *s, u32 k) { return ((const ev_fn *)s->orig_vt)[k]; }
static int audio_group(void) { return APP && U8(APP, PV_GROUP) == 0; }
/* (0.7.3) Polyend sur sa grille de pads (pas sur Patterns ou une autre page) : son mode de pads courant
 * *(app+0x24ec) (= app+0x38+0x24b4) est celui relevé à l'installation. Relevé au virtuel (probe_chroma.py) : grille
 * 0x2003b4e0 ; le bouton Patterns (2) le passe à 0x2003b7b8, le bouton 9 à 0x2003b828. Chroma n'a la main que sur la
 * grille : sinon (bug des pads figés, 29/11) nos pas arrivaient à la page Patterns, qui n'en faisait rien. */
#define PV_MODE 0x24ec
static int grid_mode(struct own *s) { return s->pv_grid && U32(APP, PV_MODE) == s->pv_grid; }
static void *track(u32 t)
{
    void *pv = PTR(APP, 0xc0);
    return pv ? VFN(pv, 0, void *, u32)(pv, t) : 0;
}
static void *step(void *trk, u32 i) { return trk ? VFN(trk, 0, void *, u32)(trk, i) : 0; }
static int note_of(void *st)
{
    s16 v = 60;
    if (!st || !(VFN(st, 0x18, u32, u32, s16 *)(st, 6, &v) & 0xff))
        return 60;
    return v;
}
static void copy(u8 *d, const u8 *a, u32 n) { while (n--) *d++ = *a++; }

/* (0.7.2) les pistes choisies par la colonne Select de Polyend : un octet, un bit par piste, à app + 0x70 (sélection
 * + 0xc ; relevé au virtuel : un appui sur Select de la piste 3 y met 4, puis la piste 6, 36 ; vdev_own_keys.py).
 * On ne l'écrit pas : on passe à Polyend les appuis qui manquent, pour qu'il fasse tout ce qui va avec. */
#define PV_SELMASK 0x70
static void sel_set(struct own *s, void *l, u32 m)
{
    u32 t;
    for (t = 0; t < 8; t++)
        if ((U8(APP, PV_SELMASK) ^ m) >> t & 1u) {
            orig(s, 0)(l, t * 20 + 19, 0, 0);
            orig(s, 0)(l, t * 20 + 19, 1, 0);
        }
}

/* le pas modèle de la piste t : celui de Polyend (*(app+0xe0)), octets 4..43, gardé par piste */
static void select_track(struct own *s, u32 t)
{
    u8 *ws = (u8 *)PTR(APP, 0xe0);
    if (t > 7 || !ws)
        return;
    copy(s->pv_ws[s->pv_trk], ws + 4, 40);
    s->pv_wsok |= (u8)(1u << s->pv_trk);
    if (s->pv_wsok >> t & 1u)
        copy(ws + 4, s->pv_ws[t], 40);
    s->pv_trk = (u8)t;
    s->pv_held[0] = s->pv_held[1] = 0;
}

static void set_on(struct own *s, u32 on)
{
    u32 i;
    void *l = fw_input_listener;
    s->pv_on = (u8)on;
    s->pv_held[0] = s->pv_held[1] = 0;
    s->pv_keys = 0;
    for (i = 0; i < 160; i++)
        s->pv_led[i] = 0;
    if (!on) {                                  /* (0.7.9 : le redessin un pad à un pad, vt +0x2c / +0x30 du mode de pads,
                                                 * retiré faute de place : l'appui Shift ci-dessous redessine tout) */
        /* (0.7.2) un appui sur Shift (appuyé, lâché) : Polyend redessine son bloc (sa colonne de côté +0x30 ne suffit
         * pas, le propriétaire a vu le bloc ne se remettre qu'après Shift) ; puis la grille de Polyend garde la piste du
         * mode : elle seule choisie dans sa colonne Select (vdev_own_keys.py) */
        orig(s, 1)(l, BTN_SHIFT, 0, 0);
        orig(s, 1)(l, BTN_SHIFT, 1, 0);
        sel_set(s, l, 1u << s->pv_trk);
    }
}

/* les pads à nous quand le mode est là : tous (les colonnes 17 à 19 du bloc restent éteintes) */
int piste_owns(u32 i)
{
    struct own *s = own();
    return s && !s->active && s->pv_on && i < 160 && grid_mode(s);
}

/* une touche du clavier (rangée 6 ou 7, colonne c) : la note, -1 aucune */
static int key_note(u32 r, u32 c)
{
    static const u8 WHITE[7] = {0, 2, 4, 5, 7, 9, 11};
    int w = KB_BASE + (int)(c / 7) * 12 + WHITE[c % 7];
    if (r == 7)
        return w;
    if (c == 0)
        return -1;
    {
        int pc = w % 12;                        /* une noire sous D, E, G, A, B : celle juste en dessous */
        return pc == 2 || pc == 4 || pc == 7 || pc == 9 || pc == 11 ? w - 1 : -1;
    }
}

static void pv_pad(void *l, u32 a, u32 b, u32 c)
{
    struct own *s = own();
    u32 r = a / 20, col = a % 20;
    if (!s || !s->pv_on || a >= 160 || !grid_mode(s)) {
        /* (29/11) la grille d'origine de Polyend (mutes), pistes sample : les 16 colonnes ne touchent plus aux pas (on
         * ne les pose et ne les modifie que dans chroma) ; le bloc et le groupe MIDI restent à Polyend. (0.7.3) Sur sa
         * grille seulement : sur Patterns ou une autre page de Polyend, tous les pads sont à lui. */
        if (s && !s->pv_on && a < 160 && col < 16 && audio_group() && grid_mode(s))
            return;
        if (s)
            orig(s, 0)(l, a, b, c);
        return;
    }
    if (col >= 16 && col < 19)                  /* colonnes 17 à 19 du bloc : éteintes, sans effet (29/11) */
        return;
    if (col == 19) {                            /* le choix de la piste */
        if (b == 0 && r != s->pv_trk)
            select_track(s, r);
        return;
    }
    if (r < 4) {                                /* un pas : à Polyend, sur la page de sa rangée */
        u32 st = r * 16 + col, pg = b == 0 ? r : s->pv_page[st];
        if (b == 0) {
            s->pv_page[st] = (u8)r;
            s->pv_held[st >> 5] |= 1u << (st & 31);
        } else if (b == 1)
            s->pv_held[st >> 5] &= ~(1u << (st & 31));
        U32(APP, PV_PAGE) = pg;
        orig(s, 0)(l, s->pv_trk * 20 + col, b, c);
        return;
    }
    if (r >= 6) {                               /* le clavier */
        int n = key_note(r, col), cur, k;
        u32 bit = 1u << ((r - 6) * 16 + col);
        if (n < 0)
            return;
        if (b == 1) {
            s->pv_keys &= ~bit;
            if (!s->pv_keys && PTR(APP, 0x10))   /* la dernière touche lâchée : la voix se relâche */
                fw_preview_off(PTR(APP, 0x10), s->pv_step, (u32)n);
            return;
        }
        if (b != 0)
            return;
        s->pv_keys |= bit;
        {
            void *t = track(s->pv_trk), *src = 0;
            int held = -1;
            for (k = 0; k < 64; k++)
                if (s->pv_held[k >> 5] >> (k & 31) & 1u) {
                    held = k;
                    break;
                }
            cur = held >= 0 ? note_of(step(t, (u32)held)) : note_of(PTR(APP, 0xe0));
            orig(s, 2)(l, 1, (u32)(n - cur), 0);    /* le potard Note : le pas tenu (sinon le pas modèle) prend la note */
            /* (0.7.2) le son : le potard Note ne fait rien entendre. On fait comme le clavier de Polyend
             * (0x6010923c : note sur le pas, puis fw_preview_on), mais sur une copie : celle du pas tenu, sinon
             * du 1er pas allumé de la piste (son sample à elle), sinon du pas modèle de la piste. */
            if (held >= 0)
                src = step(t, (u32)held);
            for (k = 0; !src && t && k < (int)VFN(t, 4, u32)(t); k++) {
                void *st = step(t, (u32)k);
                if (st && (VFN(st, 0xc, u32)(st) & 0xff))
                    src = st;
            }
            if (!src)
                src = PTR(APP, 0xe0);
            if (src && PTR(APP, 0x10)) {
                copy((u8 *)s->pv_step, (const u8 *)src, 44);
                VFN(s->pv_step, 0x10, void, u32, u32)(s->pv_step, 6, (u32)n);
                fw_preview_on(PTR(APP, 0x10), s->pv_step);
            }
        }
        return;
    }
}
static void pv_button(void *l, u32 a, u32 b, u32 c)
{
    struct own *s = own();
    if (!s)
        return;
    if (pool_button(s, l, a, b, c))             /* (0.7.8) le navigateur de samples (pool.c) */
        return;
    if (a == BTN_SHIFT)
        s->pv_shift = (u8)(b != 1);
    if (a == BTN_VIEW && (s->pv_view || (b == 0 && !s->pv_shift && audio_group() && grid_mode(s)))) {
        if (b == 0) {
            s->pv_view = 1;                     /* (0.7.9) la page mutes est retirée (demande du 29/11, à revoir) : View
                                                 * ne fait plus rien en groupe sample ; chroma s'allume seul (piste_tick) */
        } else if (b == 1)
            s->pv_view = 0;
        return;                                 /* View : à nous, pas à Polyend (son clavier) */
    }
    /* (0.7.5) trig preview : sur chroma, un pas tenu + Play : le pas sonne tel quel (sample, note, p-locks), une fois
     * par appui ; Play ne lance ni n'arrête le séquenceur (appui, maintien, relâchement à nous). Même pré-écoute que le
     * clavier (fw_preview_on sur une copie du pas, relâchée avec Play). Sans pas tenu, Play est à Polyend. */
    if (a == BTN_PLAY && (s->pv_play || (b == 0 && s->pv_on && grid_mode(s) && (s->pv_held[0] || s->pv_held[1])))) {
        void *seq = PTR(APP, 0x10);
        if (b == 0) {
            void *t = track(s->pv_trk), *st = 0;
            u32 k;
            for (k = 0; k < 64 && !st; k++)
                if (s->pv_held[k >> 5] >> (k & 31) & 1u)
                    st = step(t, k);
            s->pv_play = 1;
            if (st && seq) {
                copy((u8 *)s->pv_step, (const u8 *)st, 44);
                fw_preview_on(seq, s->pv_step);
            }
        } else if (b == 1) {
            s->pv_play = 0;
            if (seq)
                fw_preview_off(seq, s->pv_step, (u32)note_of(s->pv_step));
        }
        return;
    }
    /* (0.7.4) View sur une autre page de pads de Polyend (Patterns, Perform...) : rien. Polyend y ouvrait son clavier
     * vertical dans le bloc (vu sur la machine, 29/11) ; chroma <-> mutes seulement depuis la grille. (0.7.6) Pareil
     * sur la page « Audio » du propriétaire (Shift + Patterns : l'autre groupe de pistes, app+0xe8 = 1, même mode de
     * pads ; View y ouvrait aussi le clavier vertical, probe_audio.py). */
    if (a == BTN_VIEW && !s->pv_shift && s->pv_grid && (!audio_group() || !grid_mode(s)))
        return;
    orig(s, 1)(l, a, b, c);
}
/* (0.7.3) potards de chroma, sans pas tenu, sur la piste du bloc (demande du 29/11). Index = n° du potard - 1 (1 en
 * haut à gauche, 15 en bas à droite ; écran de Polyend relevé au virtuel, probe_knobs.py) :
 *   3 Sample / Folder, 4 Reverb / Delay, 7 Volume / Panning, 8 Start / End, 9 Overdrive / Bit Depth,
 *   12 Filtre / Résonance, 13 Attack / Decay : Polyend règle le pas modèle de la piste ; chaque paramètre qui a changé
 *   (ancienne valeur v, nouvelle w) passe aussi aux 64 pas de la piste qui avaient v. Un pas qui a une autre valeur a un
 *   p-lock (réglé à la main, pas tenu + potard) : il la garde.
 *   11 Track Length / Play Mode, 15 Move / Micromove : Polyend les applique aux pistes choisies par sa colonne Select
 *   (probe_steps5.py, probe_knobs.py) : la piste du mode seule choisie le temps du cran, puis l'ancienne sélection. */
#define PV_ALLSTEPS ((1u << 2) | (1u << 3) | (1u << 6) | (1u << 7) | (1u << 8) | (1u << 11) | (1u << 12))
#define PV_BYSELECT ((1u << 10) | (1u << 14))
static void getp_all(void *st, s16 *v)
{
    u32 i;
    for (i = 0; i < 16; i++) {
        v[i] = 0;
        VFN(st, 0x18, u32, u32, s16 *)(st, i, &v[i]);
    }
}
static void pv_knob(void *l, u32 a, u32 b, u32 c)
{
    struct own *s = own();
    if (!s)
        return;
    if (s->pv_on && grid_mode(s) && a < 16 && !s->pv_held[0] && !s->pv_held[1]) {
        if (PV_BYSELECT >> a & 1u) {
            u32 m = U8(APP, PV_SELMASK);
            sel_set(s, l, 1u << s->pv_trk);
            orig(s, 2)(l, a, b, c);
            sel_set(s, l, m);
            return;
        }
        if (PV_ALLSTEPS >> a & 1u) {
            void *ws = PTR(APP, 0xe0), *t = track(s->pv_trk);
            s16 o[16], w[16], v;
            u32 i, k;
            if (!ws || !t) {
                orig(s, 2)(l, a, b, c);
                return;
            }
            getp_all(ws, o);
            orig(s, 2)(l, a, b, c);
            getp_all(ws, w);
            for (i = 0; i < 16; i++) {
                if (o[i] == w[i])
                    continue;
                for (k = 0; k < 64; k++) {
                    void *st = step(t, k);
                    v = 0;
                    if (st && (VFN(st, 0x18, u32, u32, s16 *)(st, i, &v) & 0xff) && v == o[i])
                        VFN(st, 0x10, void, u32, u32)(st, i, (u32)(int)w[i]);
                }
            }
            return;
        }
    }
    orig(s, 2)(l, a, b, c);
}
/* (0.7.9) toucher et encodeur : directement ceux de Polyend (table 0x6007b27c [3], [4] ; place dans la caverne) */
extern void fw_in_track(void *, u32, u32, u32);
extern void fw_in_encoder(void *, u32, u32, u32);
const ev_fn piste_listener_vt[5] = {pv_pad, pv_button, pv_knob, fw_in_track, fw_in_encoder};

/* (give_back) nos contrôles devant ceux de Polyend */
void piste_install(struct own *s)
{
    s->pv_on = 0;
    s->pv_grid = U32(APP, PV_MODE);             /* (Polyend sur sa grille quand on lui rend la main) */
    *(const ev_fn *volatile *)fw_input_listener = piste_listener_vt;
}

static void led(struct own *s, u32 i, u32 rgb)
{
    if (s->pv_led[i] == (rgb | 0x1000000u))
        return;
    s->pv_led[i] = rgb | 0x1000000u;
    fw_led_encode(fw_pad_leds, i, rgb >> 16 & 0xffu, rgb >> 8 & 0xffu, rgb & 0xffu);
}
/* (0.7.6) un pas avec p-lock : au moins un de ses 16 paramètres verrouillés diffère du pas modèle de la piste (même règle
 * que les potards de chroma : une valeur réglée à la main). Couleur à part, violette (demande du 29/11). */
#define PV_PLOCK 0xb428ffu
static int plocked(void *st, const s16 *wsv)
{
    u32 i;
    s16 v;
    for (i = 0; i < 16; i++) {
        v = 0;
        if ((VFN(st, 0x18, u32, u32, s16 *)(st, i, &v) & 0xff) && v != wsv[i])
            return 1;
    }
    return 0;
}
/* (0.7.9) le sample par défaut de chaque piste, comme sur une Digitakt (demande du 29/11) : la piste t reçoit le
 * sample t de la pool (l'ordre de chargement, tous dossiers), dossier « All », dans son pas modèle (celui de Polyend
 * pour la piste du mode, pv_ws pour les autres). Une fois par piste (pv_sset) : un choix fait ensuite au potard 3
 * n'est pas écrasé ; remis à zéro quand la pool se vide (nouveau projet). Chez Polyend, sans ça, une piste n'a pas de
 * sample tant qu'aucun pas n'y est posé (vu par le propriétaire). Champs du pas relevés au virtuel
 * (probe_samplepiste.py) : sample (paramètre 9) à l'octet 28, dossier (15) à l'octet 32, 0xff = « All ». */
#define ST_SAMPLE 28
#define ST_FOLDER 32
static int sample_exists(u8 *pool, u32 i)
{
    u8 *e = (u8 *)PTR(pool, 4);
    return e && U32(e + 56 * i, 0) != U32(e + 56 * i, 4);
}
static void default_samples(struct own *s)
{
    u8 *pool = (u8 *)pool_obj(), *ws = (u8 *)PTR(APP, 0xe0);
    u32 t;
    if (!pool || !ws || fw_millis - s->pv_sms < 250)
        return;
    s->pv_sms = fw_millis;
    if (!sample_exists(pool, 0)) {
        s->pv_sset = 0;
        return;
    }
    for (t = 0; t < 8; t++) {
        if (s->pv_sset >> t & 1u || !sample_exists(pool, t))
            continue;
        if (t == s->pv_trk) {
            ws[ST_SAMPLE] = (u8)t;
            ws[ST_FOLDER] = 0xff;
        } else {
            if (!(s->pv_wsok >> t & 1u)) {      /* (pas encore de pas modèle à elle : celui de Polyend) */
                copy(s->pv_ws[t], ws + 4, 40);
                s->pv_wsok |= (u8)(1u << t);
            }
            s->pv_ws[t][ST_SAMPLE - 4] = (u8)t;
            s->pv_ws[t][ST_FOLDER - 4] = 0xff;
        }
        s->pv_sset |= (u8)(1u << t);
    }
}

/* (stock_loop, chaque tour) les LED du mode, 30 fois par seconde ; sortie si le groupe passe en MIDI */
void piste_tick(struct own *s)
{
    s16 wsv[16];
    int wsok;
    void *t, *seq;
    u32 i, len, ph = 0xffffffffu, r, c;
    default_samples(s);
    if (!s->pv_on && audio_group() && grid_mode(s))
        set_on(s, 1);                           /* (0.7.9) chroma est la seule page du groupe sample */
    if (!s->pv_on)
        return;
    if (!audio_group()) {
        set_on(s, 0);
        return;
    }
    if (!grid_mode(s)) {                        /* (0.7.3) Polyend montre une autre page : chroma en retrait */
        s->pv_susp = 1;
        return;
    }
    if (s->pv_susp) {                           /* de retour : nos LED redessinées (Polyend a écrit par-dessus) */
        s->pv_susp = 0;
        for (i = 0; i < 160; i++)
            s->pv_led[i] = 0;
    }
    if (fw_millis - s->pv_ms < 33)
        return;
    s->pv_ms = fw_millis;
    t = track(s->pv_trk);
    len = t ? VFN(t, 4, u32)(t) : 16;
    seq = PTR(APP, 0x10);
    if (seq && (VFN(seq, 0x28, u32)(seq) & 0xff)) {
        void *buf = VFN(seq, 8, void *)(seq);
        if (buf)
            ph = U32(buf, 0x24 + s->pv_trk * 0xbb4u);
    }
    {
        void *ws = PTR(APP, 0xe0);
        wsok = ws != 0;
        if (wsok)
            getp_all(ws, wsv);
    }
    for (i = 0; i < 64; i++) {                  /* les pas */
        void *st = i < len ? step(t, i) : 0;
        u32 rgb = 0;
        if (i < len) {
            int on = st && (VFN(st, 0xc, u32)(st) & 0xff);
            rgb = i == ph ? 0xff6000u : s->pv_held[i >> 5] >> (i & 31) & 1u ? 0x0050ffu :
                  on ? (wsok && plocked(st, wsv) ? PV_PLOCK : 0xb4b4b4u) : 0x101010u;   /* (le vérificateur prend 0x060606 pour une adresse) */
        }
        led(s, (i / 16) * 20 + i % 16, rgb);
    }
    for (r = 4; r < 6; r++)
        for (c = 0; c < 16; c++)
            led(s, r * 20 + c, 0);
    for (r = 6; r < 8; r++)                     /* le clavier : blanches chaudes (les C plus vives), noires bleutées */
        for (c = 0; c < 16; c++) {
            int n = key_note(r, c);
            u32 rgb = 0;
            if (n >= 0) {
                if (s->pv_keys >> ((r - 6) * 16 + c) & 1u)
                    rgb = 0xffffffu;
                else if (r == 7)
                    rgb = n % 12 == 0 ? 0x403820u : 0x16140cu;
                else
                    rgb = 0x10142au;
            }
            led(s, r * 20 + c, rgb);
        }
    for (r = 0; r < 8; r++) {                   /* le bloc : 17 à 19 éteintes ; 20 le choix de la piste, en vert */
        for (c = 16; c < 19; c++)
            led(s, r * 20 + c, 0);
        led(s, r * 20 + 19, r == s->pv_trk ? 0x00d040u : 0x002008u);
    }
}
