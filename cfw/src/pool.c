/* Play+ d'origine : « Load Wav » charge directement dans le dossier de pool « pool » (Avrek OS 0.7.7, 29/11/2026,
 * demandé par le propriétaire : plus d'écran « Select Sample Folder », plus de clavier ni d'« Auto Name »).
 *
 * Relevés au virtuel (probe_pool.py, cible own, carte avec un WAV) :
 *   - les samples de la pool sont tous à plat dans /workspace/samples (« 000 tone.wav »...) ; les dossiers ne sont
 *     que des noms : le fichier samplesMetadata, en RAM sous md = *(*(navigateur + 0x2c) + 8) :
 *       md + 4 x i : le dossier du sample i (255 samples), md + 0x400 : le nombre de dossiers (20 au plus),
 *       md + 0x404 + 17 x k : le nom du dossier k (16 caractères + 0) ;
 *     (la liste des dossiers est bâtie par 0x6010410c depuis ces champs ; « <Add New Folder> » à la fin) ;
 *   - le navigateur : *(gestionnaire d'écrans + 8), le gestionnaire *(app + 0x1c + 8), l'écran courant à son +0x300
 *     (flows.py) ; dans le navigateur, « Load Wav » (bouton 9, 3e touche sous l'écran) passe +0x294 à 1 (le choix
 *     du dossier) ; +0x288 = le dossier choisi, +0x54 = la ligne de la liste ; Enter (bouton 0) charge alors le
 *     fichier dans le dossier +0x288 ;
 *   - essai : nom « pool » écrit en md + 0x404 + 17 x n, n + 1 en md + 0x400, +0x288 = n, Enter : le sample est
 *     chargé dans le dossier n (md + 4 x i = n) et samplesMetadata est réécrit avec « pool ».
 * Donc : après « Load Wav », on trouve (ou crée) « pool » et on fait Enter pour l'utilisateur. Plus de 20 dossiers
 * sans « pool » : on laisse l'écran de Polyend. */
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

static int is_pool(const u8 *n)
{
    return n[0] == 'p' && n[1] == 'o' && n[2] == 'o' && n[3] == 'l' && n[4] == 0;
}

extern char fw_input_listener[];
extern volatile u32 fw_millis;

static u8 *browser(void)                        /* le navigateur, s'il est l'écran courant */
{
    u8 *ui = APP ? (u8 *)PTR(APP, 0x1c + 8) : 0, *br = ui ? (u8 *)PTR(ui, 8) : 0;
    return br && PTR(ui, UI_CUR) == br ? br : 0;
}

/* (pv_button, avant tout le reste) « Load Wav » dans le navigateur : on le passe à Polyend, la suite au tour suivant
 * (pool_tick) : Polyend bâtit sa liste de dossiers après l'appui et remet alors le dossier choisi (+0x288) à
 * « <Add New Folder> » ; un Enter fait tout de suite ouvrait le clavier (vu au virtuel, vdev_own_pool). */
int pool_button(struct own *s, void *l, u32 a, u32 b, u32 c)
{
    u8 *br;
    if (a != BTN_SOFT3 || b != 0 || !(br = browser()) || U8(br, 0x294))
        return 0;                               /* pas le navigateur, ou déjà dans le choix du dossier */
    ((const ev_fn *)s->orig_vt)[1](l, a, b, c); /* « Load Wav » : Polyend ouvre le choix du dossier */
    if (U8(br, 0x294)) {
        s->pl_state = 1;
        s->pl_ms = fw_millis;
    }
    return 1;
}

/* (stock_loop, chaque tour) 1 : « pool » trouvé ou créé, choisi ; 2 : Enter. 100 ms entre les deux. */
void pool_tick(struct own *s)
{
    u8 *br, *md;
    u32 n, k;
    void *l = fw_input_listener;
    if (!s->pl_state || fw_millis - s->pl_ms < 100)
        return;
    br = browser();
    if (!br || !U8(br, 0x294) || !PTR(br, 0x2c) || !PTR(PTR(br, 0x2c), 8)) {
        s->pl_state = 0;                        /* (l'utilisateur est parti, ou un dossier de la carte) */
        return;
    }
    md = (u8 *)PTR(PTR(br, 0x2c), 8);
    n = U32(md, 0x400);
    for (k = 0; k < n && k < POOL_MAX; k++)
        if (is_pool(md + 0x404 + NAME_LEN * k))
            break;
    if (s->pl_state == 1) {
        if (k >= n) {                           /* pas encore de « pool » : on le crée */
            u8 *d;
            u32 i;
            if (n >= POOL_MAX) {                /* (20 dossiers déjà : l'écran de Polyend) */
                s->pl_state = 0;
                return;
            }
            d = md + 0x404 + NAME_LEN * n;
            for (i = 0; i < NAME_LEN; i++)
                d[i] = 0;
            d[0] = 'p', d[1] = 'o', d[2] = 'o', d[3] = 'l';
            U32(md, 0x400) = n + 1;
            k = n;
        }
        U32(br, 0x284) = U32(md, 0x400);        /* (le nombre de dossiers vu par la liste) */
        U32(br, 0x288) = k;
        U32(br, 0x54) = k;
        s->pl_state = 2;
        s->pl_ms = fw_millis;
        return;
    }
    s->pl_state = 0;
    if (k < n && U32(br, 0x288) == k) {
        ((const ev_fn *)s->orig_vt)[1](l, BTN_ENTER, 0, 0);   /* Enter : chargé dans « pool » */
        ((const ev_fn *)s->orig_vt)[1](l, BTN_ENTER, 1, 0);
    }
}
