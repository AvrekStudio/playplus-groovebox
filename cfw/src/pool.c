/* Play+ d'origine : la pool de samples (Avrek OS 0.7.8, 29/11/2026, demandé par le propriétaire).
 *   - chaque projet sans dossier reçoit 19 dossiers par type (Kick ... Divers, PV_FOLDERS ; 20 au plus chez
 *     Polyend : une place reste libre) ;
 *   - « Load Wav » ouvre le choix du dossier avec le curseur sur le dernier dossier utilisé (pl_last) : Enter suffit,
 *     plus de clavier ni d'« Auto Name ». (0.7.7 chargeait tout dans un dossier unique « pool » : remplacé.)
 *
 * Relevés au virtuel (probe_pool.py, cible own, carte avec un WAV) :
 *   - les samples de la pool sont tous à plat dans /workspace/samples (« 000 tone.wav »...) ; les dossiers ne sont
 *     que des noms : le fichier samplesMetadata, en RAM sous md = *(*(navigateur + 0x2c) + 8) :
 *       md + 4 x i : le dossier du sample i (255 samples), md + 0x400 : le nombre de dossiers (20 au plus),
 *       md + 0x404 + 17 x k : le nom du dossier k (16 caractères + 0) ;
 *     (la liste des dossiers est bâtie par 0x6010410c depuis ces champs ; « <Add New Folder> » à la fin) ;
 *   - le navigateur : *(gestionnaire d'écrans + 8), le gestionnaire *(app + 0x1c + 8), l'écran courant à son +0x300
 *     (flows.py) ; dans le navigateur, « Load Wav » (bouton 9, 3e touche sous l'écran) passe +0x294 à 1 (le choix
 *     du dossier) ; +0x288 = le dossier choisi, +0x284 = le nombre de dossiers vu par la liste, +0x54 = la ligne ;
 *     Enter (bouton 0) charge alors le fichier dans le dossier +0x288 ;
 *   - essai : un nom écrit en md + 0x404 + 17 x n, n + 1 en md + 0x400, +0x288 = n, Enter : le sample est chargé dans
 *     le dossier n et samplesMetadata est réécrit avec ce nom. */
#include "cfw.h"
#include "target.h"
#include "own.h"

extern void *volatile fw_app_holder;
typedef void (*ev_fn)(void *, u32, u32, u32);

#define APP ((u8 *)fw_app_holder)
#define BTN_ENTER 0
#define BTN_SOFT3 9
#define UI_CUR 0x300
#define POOL_MAX 20
#define NAME_LEN 17

/* les dossiers par défaut (choisis par le propriétaire le 29/11 : percussions d'abord, puis le reste) */
static const char PV_FOLDERS[] = "Kick\0Snare\0Clap\0Closed Hat\0Open Hat\0Tom\0Perc\0Cymbal\0Rim\0Bass\0Synth\0"
                                 "Lead\0Pad\0Chord\0Vocal\0FX\0Loop\0Single Cycle\0Divers\0";
#define PV_NFOLDERS 19

extern char fw_input_listener[];
extern volatile u32 fw_millis;

static u8 *browser_obj(void)                    /* le navigateur (qu'il soit affiché ou non) */
{
    u8 *ui = APP ? (u8 *)PTR(APP, 0x1c + 8) : 0;
    return ui ? (u8 *)PTR(ui, 8) : 0;
}
/* l'objet pool de samples (*(navigateur + 0x2c), 0x2001b12c au virtuel) : +4 le tableau des samples, 56 octets
 * chacun, début / fin de ses données aux +0 / +4 (vide si égaux : 0x600c9ee0 et la liste des dossiers 0x60103ce4) */
void *pool_obj(void)
{
    u8 *br = browser_obj();
    return br ? PTR(br, 0x2c) : 0;
}
static u8 *browser(void)                        /* le navigateur, s'il est l'écran courant */
{
    u8 *ui = APP ? (u8 *)PTR(APP, 0x1c + 8) : 0, *br = ui ? (u8 *)PTR(ui, 8) : 0;
    return br && PTR(ui, UI_CUR) == br ? br : 0;
}
static u8 *metadata(u8 *br)
{
    return br && PTR(br, 0x2c) ? (u8 *)PTR(PTR(br, 0x2c), 8) : 0;
}

/* un projet sans dossier : les 19 par défaut */
static void default_folders(u8 *md)
{
    const char *p = PV_FOLDERS;
    u32 k, i;
    for (k = 0; k < PV_NFOLDERS; k++) {
        u8 *d = md + 0x404 + NAME_LEN * k;
        for (i = 0; i < NAME_LEN; i++)
            d[i] = 0;
        for (i = 0; *p && i < NAME_LEN - 1; i++)
            d[i] = (u8)*p++;
        while (*p)
            p++;
        p++;
    }
    U32(md, 0x400) = PV_NFOLDERS;
}

/* (pv_button, avant tout le reste) dans le navigateur : « Load Wav » passé à Polyend, le curseur mis au tour suivant
 * (pool_tick : Polyend bâtit sa liste de dossiers après l'appui et remet alors +0x288 sur « <Add New Folder> », vu au
 * virtuel) ; Enter dans le choix du dossier : on retient le dossier (pl_last). */
int pool_button(struct own *s, void *l, u32 a, u32 b, u32 c)
{
    u8 *br = browser(), *md;
    (void)l, (void)c;
    if (!br || b != 0)
        return 0;
    if (a == BTN_ENTER && U8(br, 0x294) && (md = metadata(br)) && U32(br, 0x288) < U32(md, 0x400))
        s->pl_last = (u8)U32(br, 0x288);
    if (a == BTN_SOFT3 && !U8(br, 0x294)) {
        s->pl_state = 1;
        s->pl_ms = fw_millis;
    }
    return 0;                                   /* (l'appui va à Polyend comme d'habitude) */
}

/* (stock_loop, chaque tour) les dossiers par défaut d'un projet qui n'en a pas (2 fois par seconde) ; 100 ms après
 * « Load Wav », le curseur sur le dernier dossier utilisé */
void pool_tick(struct own *s)
{
    u8 *br, *md;
    u32 n, k;
    if (fw_millis - s->pl_chk >= 500) {
        s->pl_chk = fw_millis;
        md = metadata(browser_obj());
        if (md && U32(md, 0x400) == 0)
            default_folders(md);
    }
    if (!s->pl_state || fw_millis - s->pl_ms < 100)
        return;
    s->pl_state = 0;
    br = browser();
    md = metadata(br);
    if (!br || !md || !U8(br, 0x294))
        return;                                 /* (pas le choix du dossier : un dossier de la carte, ou parti) */
    n = U32(md, 0x400);
    k = s->pl_last < n ? s->pl_last : 0;
    if (!n)
        return;
    U32(br, 0x284) = n;
    U32(br, 0x288) = k;
    U32(br, 0x54) = k;
}
