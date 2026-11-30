/* Elixir (dmajka/elixir, GPL-3.0 ; boîte à rythmes de la LXR-02 portée et étendue sur le FM-1, sur la base Felucca)
 * en invité PGI sur le Play+ (Avrek OS). Code à nous (AvrekStudio) ; on ne touche à rien dans Elixir.
 * Comme Skiff : son émulateur web (web/emu/elixir_web.c : tout le firmware contre un FM-1 simulé, horloge, interruption
 * audio, boucle, flash NOR de 1 Mo en RAM) compilé avec des en-têtes d'hôte vides (guest/sdk/hostshim), puis
 * guest/sdk/webapi_pgi.h : la boucle du Play+ le fait avancer pour garder une réserve de son, l'interruption audio ne
 * fait que la lire. La flash (projets, session, bibliothèque de kits, réglages) est gardée sur la carte, en morceaux
 * (/Guests/ELIXIR/flash00.bin…). Les 85 kits d'usine de la LXR-02 sont dans le firmware.
 * Bibliothèque (import.syx, fait par la page de câblage) : voir elixir_import() plus bas.
 * Licence : GPL-3.0 ; le .pgi est pour un usage personnel, ne pas le distribuer. */
#include <stdint.h>
#include "pgi_guest.h"
static const struct pgi_host *host;
#include "elixir_web.c"
#undef __attribute__
#define WA_NAME "ELIXIR"
#define WA_BOOT() web_boot()
#define WA_RENDER(n) web_render(n)
#define WA_OUT_L web_out_l()
#define WA_OUT_R web_out_r()
#define WA_SCREEN() web_screen()
#define WA_BUTTONS(m) web_buttons(m)
#define WA_KEYS(m) web_keys(m)
#define WA_ENC(r, n) web_enc(r, n)
#define WA_MASTER(v) web_master(v)
#define WA_LIT_BUTTONS() web_lit_buttons()
#define WA_LIT_KEYS() web_lit_keys()
#define WA_DIM_BUTTONS() (web_dim_buttons() | web_breath_buttons())
#define WA_DIM_KEYS() (web_dim_keys() | web_breath_keys() | web_mid_keys())
#define WA_NOR() web_nor()
#define WA_NOR_SIZE() web_nor_size()
#define WA_NOR_ERASE() web_nor_erase()
#define WA_FLASH_WRITES() web_flash_writes_count()
#define WA_PLAYING() web_playing()
static void elixir_import(uint32_t now);
#define WA_TICK(now) elixir_import(now)
#include "webapi_pgi.h"

/* ---- la bibliothèque ------------------------------------------------------------------------------------------
 * Sur le FM-1, la page « Library » d'Elixir parle au firmware par l'USB (SysEx, firmware/src/library.c). Le Play+
 * n'a pas ce lien : la page de câblage (partie « Bibliothèque ») fabrique des fichiers que l'invité passe au même
 * code d'Elixir, message par message (web_lib_in, comme le fait son émulateur), 2 s après le démarrage :
 *  - /Guests/ELIXIR/import.ktlb : le format de sauvegarde de bibliothèque d'Elixir (« KTLB », un compte, puis pour
 *    chaque entrée : type (1 kit, 2 son), place (0..127), nom (8), longueur (2), données ; un kit LXR-02 .SND = ses
 *    247 octets de paramètres). Une place 255 (notre ajout, jamais écrite par Elixir) veut dire « la première place
 *    libre, et pas si un kit du même nom y est déjà » (comme ses packs Hrtl : web/library.js addPacks) ;
 *  - /Guests/ELIXIR/import.ktbk : sa sauvegarde de projets (« KTBK » : place, longueur, image), réécrits à leur place.
 * Ensuite le fichier est remplacé par « DONE » (pas réimporté au prochain lancement) et import.log dit ce qui est
 * entré. La flash change : webapi_pgi.h la réécrit sur la carte comme toute sauvegarde d'Elixir. */
#define IMP_MAX (192u * 1024u)
static uint8_t imp_buf[IMP_MAX];
static uint32_t imp_t0, imp_done;
static uint8_t imp_tag;
static char imp_log[256];
static uint32_t imp_logn;

static void imp_say(const char *t)
{
    while (*t && imp_logn < sizeof imp_log - 1u)
        imp_log[imp_logn++] = *t++;
}
static void imp_num(uint32_t v)
{
    char d[12];
    int k = 0;
    do
        d[k++] = (char)('0' + v % 10u);
    while ((v /= 10u) && k < 11);
    while (k && imp_logn < sizeof imp_log - 1u)
        imp_log[imp_logn++] = d[--k];
}
/* un message de la bibliothèque (cmd, tag, données, somme ; en 7 bits), sa réponse ; -> statut (0 ok), *out, *on */
static int imp_call(uint32_t cmd, const uint8_t *pl, uint32_t n, const uint8_t **out, uint32_t *on)
{
    static uint8_t body[640], ans[640];
    uint8_t *w = web_lib_buf();
    uint32_t i, k = 0, sum = 0, acc = 0, nb = 0, an, bn = 0;
    const uint8_t *a;
    if (n + 3u > sizeof body)
        return -1;
    imp_tag = (uint8_t)((imp_tag + 1u) & 0x7Fu);
    body[bn++] = (uint8_t)cmd, body[bn++] = imp_tag;
    for (i = 0; i < n; i++)
        body[bn++] = pl[i];
    for (i = 0; i < bn; i++)
        sum += body[i];
    body[bn++] = (uint8_t)(~sum & 0xFFu);
    w[k++] = 0xF0, w[k++] = 0x7D, w[k++] = 0x4B, w[k++] = 0x54;
    for (i = 0; i < bn; i++) {                       /* (library.js pack7 : les bits à la suite, 7 par octet) */
        acc |= (uint32_t)body[i] << nb;
        nb += 8;
        while (nb >= 7u) {
            if (k >= 1022u)
                return -1;
            w[k++] = (uint8_t)(acc & 0x7Fu);
            acc >>= 7;
            nb -= 7;
        }
    }
    if (nb)
        w[k++] = (uint8_t)(acc & 0x7Fu);
    w[k++] = 0xF7;
    an = web_lib_in(k);
    a = web_lib_out();
    if (an < 6u || a[0] != 0xF0 || a[an - 1u] != 0xF7)
        return -2;
    for (i = 4, acc = 0, nb = 0, bn = 0; i < an - 1u && bn < sizeof ans; i++) {
        acc |= (uint32_t)(a[i] & 0x7Fu) << nb;
        nb += 7;
        if (nb >= 8u) {
            ans[bn++] = (uint8_t)acc;
            acc >>= 8;
            nb -= 8;
        }
    }
    if (bn < 4u || (ans[0] & 0x7Fu) != cmd || ans[1] != imp_tag)
        return -2;
    for (i = 0, sum = 0; i < bn - 1u; i++)
        sum += ans[i];
    if ((~sum & 0xFFu) != ans[bn - 1u])
        return -2;
    if (out)
        *out = ans + 3, *on = bn - 4u;
    return ans[2];
}
static int imp_name_eq(const uint8_t *a, const uint8_t *b)
{
    uint32_t i;
    for (i = 0; i < 8u; i++) {
        uint8_t x = a[i] >= 32u && a[i] < 127u ? a[i] : ' ', y = b[i] >= 32u && b[i] < 127u ? b[i] : ' ';
        if (x != y)
            return 0;
    }
    return 1;
}
static uint32_t rd32le(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

static void imp_ktlb(uint32_t n)
{
    static uint8_t used[2][128], names[2][128][8], pl[16 + 1024];
    uint32_t cnt, i, k, kind, first, added = 0, same = 0, full = 0, err = 0;
    const uint8_t *d;
    uint32_t dn;
    for (kind = 1; kind <= 2; kind++)                /* ce que la bibliothèque tient déjà (library.js libList) */
        for (first = 0; first < 128u; first += 32u) {
            uint8_t q[3] = {(uint8_t)kind, (uint8_t)first, 32};
            if (imp_call(0x40, q, 3, &d, &dn) == 0 && dn >= 3u)
                for (k = 0; k < d[2] && 3u + k * 9u + 9u <= dn; k++) {
                    used[kind - 1u][first + k] = d[3 + k * 9];
                    memcpy(names[kind - 1u][first + k], d + 4 + k * 9, 8);
                }
        }
    cnt = rd32le(imp_buf + 4);
    for (k = 0, i = 8; k < cnt && i + 12u <= n; k++) {
        const uint32_t len = imp_buf[i + 10] | (uint32_t)imp_buf[i + 11] << 8;
        uint32_t slot = imp_buf[i + 1], s;
        kind = imp_buf[i];
        if (i + 12u + len > n || kind < 1u || kind > 2u || len > 1024u)
            break;
        if (slot == 255u) {                          /* première place libre ; pas deux fois le même nom */
            for (s = 0; s < 128u; s++)
                if (used[kind - 1u][s] && imp_name_eq(names[kind - 1u][s], imp_buf + i + 2))
                    break;
            if (s < 128u) {
                same++;
                i += 12u + len;
                continue;
            }
            for (s = 0; s < 128u && used[kind - 1u][s]; s++)
                ;
            if (s >= 128u) {
                full++;
                i += 12u + len;
                continue;
            }
            slot = s;
        }
        if (slot < 128u) {
            pl[0] = (uint8_t)kind, pl[1] = (uint8_t)slot;
            memcpy(pl + 2, imp_buf + i + 2, 8);
            pl[10] = (uint8_t)len, pl[11] = (uint8_t)(len >> 8);
            memcpy(pl + 12, imp_buf + i + 12, len);
            if (imp_call(0x42, pl, 12u + len, 0, 0) == 0) {
                added++;
                used[kind - 1u][slot] = 1;
                memcpy(names[kind - 1u][slot], imp_buf + i + 2, 8);
            } else
                err++;
        }
        i += 12u + len;
    }
    imp_say("kits: "), imp_num(added), imp_say(" ajoutes, "), imp_num(same), imp_say(" deja la, ");
    imp_num(full), imp_say(" sans place, "), imp_num(err), imp_say(" refuses\n");
}
static void imp_ktbk(uint32_t n)
{
    static uint8_t pl[16 + 256];
    uint32_t cnt = rd32le(imp_buf + 4), k, i = 8, ok = 0, err = 0;
    for (k = 0; k < cnt && i + 8u <= n; k++) {
        const uint32_t slot = rd32le(imp_buf + i), len = rd32le(imp_buf + i + 4);
        const uint8_t *img = imp_buf + i + 8;
        uint32_t off, bad = 0;
        if (i + 8u + len > n || slot > 4u)
            break;
        pl[0] = (uint8_t)slot;
        pl[1] = (uint8_t)len, pl[2] = (uint8_t)(len >> 8), pl[3] = (uint8_t)(len >> 16), pl[4] = (uint8_t)(len >> 24);
        memset(pl + 5, 0, 8);
        if (imp_call(0x20, pl, 13, 0, 0) != 0)
            bad = 1;
        for (off = 0; !bad && off < len; off += 256u) {   /* (library.js writeProject) */
            const uint32_t m = len - off < 256u ? len - off : 256u;
            pl[0] = (uint8_t)off, pl[1] = (uint8_t)(off >> 8), pl[2] = (uint8_t)(off >> 16), pl[3] = (uint8_t)(off >> 24);
            pl[4] = (uint8_t)m, pl[5] = (uint8_t)(m >> 8);
            memcpy(pl + 6, img + off, m);
            if (imp_call(0x21, pl, 6u + m, 0, 0) != 0)
                bad = 1;
        }
        if (!bad && imp_call(0x22, 0, 0, 0, 0) != 0)
            bad = 1;
        if (bad)
            imp_call(0x23, 0, 0, 0, 0), err++;
        else
            ok++;
        i += 8u + len;
    }
    imp_say("projets: "), imp_num(ok), imp_say(" ecrits, "), imp_num(err), imp_say(" refuses\n");
}
static void elixir_import(uint32_t now)
{
    static const uint8_t done[4] = {'D', 'O', 'N', 'E'};
    int n;
    if (imp_done)
        return;
    if (!imp_t0)
        imp_t0 = now | 1u;
    if (now - imp_t0 < 2000u)                        /* (le firmware démarré, sa flash lue) */
        return;
    imp_done = 1;
    if (!fp_files())
        return;
    n = host->file_read("import.ktlb", imp_buf, IMP_MAX);
    if (n > 8 && imp_buf[0] == 'K' && imp_buf[1] == 'T' && imp_buf[2] == 'L' && imp_buf[3] == 'B') {
        imp_ktlb((uint32_t)n);
        host->file_write("import.ktlb", done, 4);
    }
    n = host->file_read("import.ktbk", imp_buf, IMP_MAX);
    if (n > 8 && imp_buf[0] == 'K' && imp_buf[1] == 'T' && imp_buf[2] == 'B' && imp_buf[3] == 'K') {
        imp_ktbk((uint32_t)n);
        host->file_write("import.ktbk", done, 4);
    }
    if (imp_logn)
        host->file_write("import.log", imp_log, imp_logn);
}
