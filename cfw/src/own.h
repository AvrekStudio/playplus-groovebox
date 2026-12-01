/* Avrek OS : état partagé entre own.c (la boucle) et own_guest.c (l'invité chargé depuis la carte).
 * L'état vit sur le tas ; son adresse est dans cfw_ram (voir own.c : validée avant tout usage). */
#ifndef OWN_H
#define OWN_H
#include "cfw.h"
#include "pgi.h"

#define OWN_MAGIC 0x4F574E31u           /* "1NWO" */
#define NVOICE 4
#define TAKE_MS 200                     /* prise de main dès le 1er tour de boucle de l'officiel (voir own.c) */
#define FIRST_FRAME_MS 3000             /* pas d'image à nous en 3 s : on rend la main */
#define EXIT_MS 2000                    /* Shift + B6 (clic de l'encodeur) tenus : menu d'allumage (depuis le menu : Play+ d'origine) */
#define BTN_EXIT ((1u << 10) | (1u << 6))  /* B7 est PLAY dans la matrice de LOOM, B6 y est libre */
/* Volume casque du codec, fixé une fois au chargement de l'invité (le Master de Polyend ne tourne plus ;
 * le volume se règle dans l'invité, MASTER de LOOM). 0x0C = +6 dB (0x18 = 0 dB, 0 = +12 dB, 0,5 dB par
 * pas) : à 0 dB LOOM à fond restait faible sur la machine (26/11) ; +12 dB n'ajoute pas de souffle. */
#define HP_ATT 0x0Cu
#define OFF_ARM_MS 300                  /* veille : un appui de l'interrupteur compte après ce délai */
#define BTN_CLICK 6                     /* clic de l'encodeur */
#define BTN_SHIFT 10
#define BTN_POWER 12                    /* interrupteur d'alimentation (arrière) */
#define POWER_MS 1500                   /* tenu : extinction, comme l'officiel */
#define MENU_MAX 40                     /* menu d'allumage : invités listés au plus (10 lignes à l'écran, la liste défile) ;
                                         * (0.10.1) 16 -> 40 : au-delà de 16 .pgi, les suivants (dans l'ordre du dossier) manquaient */
#define OWN_NFILE 4                     /* (0.6.2) fichiers de l'invité ouverts à la fois (ABI 5) */
#define OWN_FILE_OBJ 0x70               /* objet fichier de l'officiel (fw_file_open) */
#define MENU_NAME 24                    /* nom de fichier, « .pgi » compris */
#define FW_MAX 8                        /* (0.6.3) mise à jour : .ppf de /Firmware listés au plus */
#define FW_NAME 32                      /* nom de .ppf, zéro final compris (l'officiel conseille 24 caractères au plus) */
#define FRAME_MS 16                     /* ~60 images/s au plus, et seulement quand quelque chose change */
#define DM_STATE 0x14
#define DM_READY 0x34

struct voice {                          /* partagée avec l'interruption audio : tout en volatile */
    volatile u32 inc;                   /* pas de phase (32 bits = un cycle) ; 0 = libre */
    volatile u32 phase;
    volatile s32 gain;                  /* 0..4096, rampe pour éviter les clics */
    volatile u32 on;                    /* 1 tenue, 0 relâchée (le gain redescend) */
    volatile u32 pad;                   /* pad qui la joue */
};

struct own {
    u32 magic;
    u32 active;                         /* 1 : la main est prise */
    void *self;                         /* = l'adresse de la structure (validation) */
    u32 t0;                             /* fw_millis à la prise de main */
    u32 pads[5];                        /* 160 bits : pads tenus */
    s32 knob[15];                       /* valeur cumulée de chaque potard */
    s32 enc;                            /* encodeur cumulé */
    u32 buttons;                        /* boutons tenus (bit = numéro) */
    u32 last_ev;                        /* dernier événement : genre << 24 | a << 8 | état */
    s32 last_d;                         /* son delta (potards, encodeur) */
    u32 dirty;                          /* écran à redessiner */
    u32 led_dirty;
    u32 ev_ms;                          /* heure du plus ancien événement pas encore affiché, + 1 */
    u32 lat_last, lat_max, lat_sum, lat_n;
    u32 loops, loops_ps, sec_ms;
    u32 frame_ms, frames;
    u32 renders;
    u32 exit_ms;                        /* début de l'appui Shift + B7, + 1 */
    u32 give_up;                        /* 1 : pas d'image à nous, rendre la main */
    u32 redraw;                         /* après la sortie : recomposer l'image de Polyend */
    const void *orig_vt;                /* table de listener et rendu d'origine, remis à la sortie */
    u32 (*orig_render)(u32, u32, u32, u32);
    struct voice v[NVOICE];
    /* invité (own_guest.c) */
    u32 pgi;                            /* adresse de l'en-tête de l'invité chargé et initialisé, 0 sinon */
    u32 bitmap;                         /* l'image de l'invité est en RAM_G : on l'affiche */
    u32 cpu_sum, cpu_n, cpu_peak;       /* cycles du calcul audio de l'invité (fenêtre de ~1 s) */
    u32 cpu_avg_done, cpu_peak_done;    /* dernière fenêtre publiée, en cycles */
    u32 bands_ms;                       /* dernier rafraîchissement des bandes latérales */
    const char *msg;                    /* message de l'écran de test (chargement refusé...) */
    u32 menu;                           /* menu d'allumage affiché : adresse de struct own_menu, sinon 0 */
    u32 power_ms;                       /* début de l'appui sur l'interrupteur, + 1 */
    u32 ready;                          /* init de l'invité finie : l'audio peut l'appeler */
    u32 off, off_ms;                    /* veille après une extinction qui n'a pas coupé l'alimentation */
    u32 menu_pick;                      /* choix fait dans le menu (n° + 1), traité par la boucle */
    u32 last_btn;                       /* dernier bouton reçu : numéro + 1, état << 8 (bande de droite) */
    u32 fb, fb_swap;                    /* image de l'invité (host_screen) et octets à permuter */
    u32 flush_y;                        /* og_flush reprend à cette rangée */
    u32 pend[8];                        /* rangées à envoyer (240 bits) */
    u32 row_sum[240];                   /* empreinte de chaque rangée envoyée ou en attente */
    u32 scan_ms;                        /* menu vide : dernière recherche de firmwares sur la carte */
    u32 dma_buf, dma_busy, dma_t0, dma_tcr, dma_off;   /* envoi de l'image par eDMA (own_guest.c) */
    u32 dma_y0, dma_n;                  /* la suite de rangées partie avec le dernier transfert eDMA */
    u32 dma_chk;                        /* transferts relus et trouvés justes dans RAM_G (contrôle du départ) */
    u32 dma_cfgr1;                      /* CFGR1 du LPSPI3 avant le transfert (NOSTALL rétabli à la fin) */
    /* 0.6.1 (ajoutés en fin : les décalages ci-dessus sont lus par les tests) */
    u32 menu_mem;                       /* le menu, alloué une fois (le tas de Polyend ne rend rien) */
    u32 trashed;                        /* un invité a écrasé des samples du projet : Play+ d'origine = redémarrage */
    u32 exit_lock;                      /* Shift + clic vient de servir : attendre qu'on les lâche */
    /* 0.6.2 : fichiers ouverts par l'invité (ABI 5, lecture par morceaux) : objets fichier de l'officiel */
    u32 gf_open;                        /* bit n : poignée n ouverte */
    u8 gf[OWN_NFILE][OWN_FILE_OBJ] __attribute__((aligned(4)));
    u32 pwm;                            /* (0.6.4) luminosité demandée par l'invité : 0x100 | duty 0..128, 0 rien */
    /* 0.6.6 : le zoom en ressort d'une case de l'invité (og_zoom) : échelle et vitesse en 1/65536, dernière image */
    s32 zk, zv;
    u32 zt;
    u32 tint;                           /* multiplicateur RGB de la température de l'image en cours (0 : neutre) */
    /* 0.7.0 : Play+ d'origine, le mode « une piste » de View (piste.c) */
    u8 pv_on;                           /* 1 : le mode est à l'écran (pistes sample seulement) */
    u8 pv_trk;                          /* la piste choisie, 0..7 */
    u8 pv_shift;                        /* Shift tenu (Shift + View reste à Polyend : Master FX) */
    u8 pv_view;                         /* l'appui sur View en cours est à nous (son relâché aussi) */
    u8 pv_wsok;                         /* bit t : pv_ws[t] tient le pas modèle de la piste t */
    u8 pv_page[64];                     /* la page posée au moment de l'appui, pour chaque pas tenu (son relâché) */
    u32 pv_held[2];                     /* pas tenus (bit s de pv_held[s / 32]) */
    u32 pv_keys;                        /* touches du clavier tenues (bit = rangée 6 ou 7 x 16 + colonne) */
    u32 pv_led[160];                    /* couleur écrite pour chaque pad (0x1000000 | rgb ; 0 = à écrire) */
    u8 pv_ws[8][40];                    /* le pas modèle (work step) de chaque piste, octets 4..43 */
    u8 ext;                             /* (0.8.0, débranché en 0.9.0) */
    u8 opt_touch_off;                   /* (0.9.0) réglage Avrek OS : toucher des potards coupé (Play+ d'origine) */
    u8 opt_chip;                        /* (0.10.0) réglage Avrek OS : CHIP à la place de DIRT (chip.c) */
    u8 opt_dbg_off;                     /* (0.10.1) réglage Avrek OS : valeurs de debug des bandes masquées (og_draw) */
    u8 opt_dma;                         /* (0.10.4) réglage Avrek OS : image des invités par eDMA (sinon /Guests/dma.on) */
    u32 pv_ms;                          /* dernière mise à jour des LED */
    u8 pv_sset;                         /* (0.7.9) pistes qui ont reçu leur sample par défaut (bit t) */
    u32 pv_sms;
    u32 pv_step[12];                    /* (0.7.2) le pas que fait sonner le clavier : copie du pas source, note changée */
    u32 pv_grid;                        /* (0.7.3) le mode de pads « grille » de Polyend (*(app+0x24ec) à l'installation) */
    u8 pv_play;                         /* (0.7.5) Play pris pour le trig preview (son relâchement aussi) */
    u8 pl_state;                        /* (0.7.8) « Load Wav » : 1 = curseur à mettre sur pl_last */
    u8 pl_last;                         /* (0.7.8) le dernier dossier de pool choisi */
    u32 pl_ms, pl_chk;
    u8 pv_susp;                         /* (0.7.3) chroma en retrait : Polyend montre une autre page de pads (Patterns...) */
    u32 eve_diag, eve_ms, eve_n;        /* (0.10.5) /Guests/eve.on : registres de l'écran dans /Guests/eve.txt (og_eve_diag) */
};

/* Menu d'allumage : n invités (*.pgi de /Guests), puis « Boucle de test », puis « Play+ d'origine ». */
struct own_menu {
    u32 n;
    u32 cur;
    char names[MENU_MAX][MENU_NAME];
    /* (0.6.3) mise à jour du firmware sans passer par l'officiel. page 0 : menu d'allumage (invités, boucle de
     * test, Play+ d'origine, « Mise a jour du firmware ») ; 1 : les .ppf de /Firmware + « Retour » ; 2 : confirmation
     * (« Non » puis « Oui, installer »). */
    u32 page;
    u32 nf;                             /* .ppf trouvés */
    u32 fsel;                           /* .ppf choisi (page 2) */
    char fw[FW_MAX][FW_NAME];
};

int own_ram_ok(u32 a);
struct own *own(void);                  /* l'état, ou 0 s'il n'a pas été créé par CE démarrage */

/* own_guest.c */
int og_load(struct own *s, const char *path);  /* boucle : charge et initialise cet invité ; 1 si oui */
u32 og_scan(struct own_menu *m);        /* liste les *.pgi de /Guests dans m ; leur nombre */
int og_last(char *out, u32 max);        /* dernier choix du menu (/Guests/boot.txt) ; sa longueur, 0 sinon */
void og_last_set(const char *name);     /* l'enregistre */
u32 og_fw_scan(struct own_menu *m);     /* (0.6.3) liste les PlayPlus*.ppf de /Firmware dans m->fw ; leur nombre */
int og_fw_request(const char *name);    /* (0.6.3) écrit /Firmware/_fwinfo pour le chargeur ; 1 si écrit */
const struct pgi_header *og_pgi(struct own *s);
void og_event(struct own *s, u32 kind, u32 a, u32 b);
void og_tick(struct own *s);
void og_flush(struct own *s);
void og_eve_diag(struct own *s);
void og_unload(struct own *s);         /* boucle : arrête l'invité (son, image), sans redémarrer */
void og_dma_wait(struct own *s);        /* attend la fin de l'envoi d'image (avant un autre accès à l'écran) */            /* boucle : envoie une tranche des rangées modifiées */
void og_audio(struct own *s, s16 *l, s16 *r);   /* sous interruption */
void og_draw(struct own *s);            /* compose et envoie l'image (invité + bandes) */
/* piste.c (0.7.0) : le mode « une piste » de View, dans le Play+ d'origine */
void piste_install(struct own *s);
void piste_tick(struct own *s);
int piste_owns(u32 i);
int og_cfg(void);                                                 /* own_guest.c (0.9.0) : /avrek.txt */
void og_cfg_set(int v);
int chip_load(void);
void chip_off(void);                                            /* chip.c (0.10.0) : CHIP.psyn en OCRAM */
int pool_button(struct own *s, void *l, u32 a, u32 b, u32 c);   /* pool.c (0.7.8) */
void pool_tick(struct own *s);
void *pool_obj(void);

#endif
