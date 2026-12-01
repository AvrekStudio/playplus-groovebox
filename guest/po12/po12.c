/* PO-12 : invité Avrek OS natif, d'après l'émulateur web ulnd/po-12 (MIT, © Jake Chvatal : un PO-12 « rhythm » de
 * teenage engineering dans le navigateur). Code à nous (AvrekStudio), réécrit en C d'après le comportement du site
 * (src/hooks : usePattern, useSelectedPattern, useCurrentBeat, useBPM ; src/components/PocketOperator) ; aucun code du
 * site n'est repris (TypeScript / React). Les 16 sons : public/samples/1..16.wav du dépôt, intégrés par build_po12.py.
 *
 * Ce qui vient du site : 16 sons, 16 patterns de 16 pas (un pas = une double croche), SOUND puis un numéro (le son),
 * PATTERN puis un numéro (le pattern ; en lecture, il part à la fin du tour), WRITE (les numéros posent / retirent le
 * son choisi sur leurs pas), PLAY, BPM 80 -> 120 -> 140 (hip-hop, disco, techno), les patterns en JSON (même format que
 * l'export du site : /Guests/PO12/patterns.json). Ajouté ici (inactif sur le site) : potard A = hauteur du son choisi,
 * B = sa durée ; tempo fin, swing, métronome ; les combinaisons (page de câblage) : PATTERN + WRITE efface le pattern,
 * SOUND + WRITE retire le son choisi du pattern, BPM + A / B tempo fin / swing, SOUND + A volume du son, ✱ + PLAY
 * sauve, ✱ + WRITE recharge, ✱ + PATTERN copie (puis un numéro : colle), ✱ + BPM métronome, ✱ + SOUND écoute les 16.
 * FX : rien (comme sur le site).
 *
 * Câblage : /Guests/PO12/map.json (format de la page « Câblage firmware → Play+ », fm1-playplus-map/1), sinon celui du
 * propriétaire (docs/correspondance/po12.json, intégré). Un contrôle du PO peut être sur plusieurs du Play+. */
#include "pgi_guest.h"

extern const unsigned int po_snd_off[16], po_snd_len[16];
extern const short po_snd[];
extern const char po_map_default[];

typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
static const struct pgi_host *host;

/* ---------------- les contrôles du PO-12 (ids de la page de câblage) ---------------- */
enum { C_N1 = 0, C_SOUND = 16, C_PATTERN, C_BPM, C_SPECIAL, C_FX, C_PLAY, C_WRITE, C_KA, C_KB,
       C_TEMPO, C_SWING, C_SVOL, C_CLRPAT, C_CLRSND, C_SAVE, C_LOAD, C_COPY, C_METRO, C_AUDIT, NCTL };
static const char *const CTL_NAME[NCTL - 16] = {
    "PO_SOUND", "PO_PATTERN", "PO_BPM", "PO_SPECIAL", "PO_FX", "PO_PLAY", "PO_WRITE", "PO_KA", "PO_KB",
    "C:PO_BPM+PO_KA", "C:PO_BPM+PO_KB", "C:PO_SOUND+PO_KA", "C:PO_PATTERN+PO_WRITE", "C:PO_SOUND+PO_WRITE",
    "C:PO_SPECIAL+PO_PLAY", "C:PO_SPECIAL+PO_WRITE", "C:PO_SPECIAL+PO_PATTERN", "C:PO_SPECIAL+PO_BPM",
    "C:PO_SPECIAL+PO_SOUND"};
#define NONE 0xFFu
static u8 map_pad[2][160], map_btn[2][16], map_knob[2][16], map_enc[2];   /* [shift][...] -> contrôle */

/* ---------------- état ---------------- */
static u16 pat[16][16];               /* pat[p][pas] : bit s = le son s sur ce pas */
static volatile int cur_pat, queued = -1;
static int sel_snd, mode, write_on, copy_src = -1, metro;   /* mode : 0, 1 SOUND, 2 PATTERN, 3 coller */
static volatile int playing, step = -1;
static int bpm = 80, swing;            /* swing 0..50 % */
static float pitch[16], len[16], svol[16];
static u8 held[NCTL], used[NCTL];      /* tenu (compte des contrôles du Play+), « déjà servi comme combinaison » */
static int shift_held, bpm_changed = 1;
static volatile float beat_f;            /* currentBeat du site : pas écoulés depuis PLAY (avec la fraction) */
static volatile u32 n_audio, n_event;    /* (diagnostic) */
static volatile int peak;
static volatile u16 trig_mask;         /* sons partis depuis la dernière image (pour l'écran et les LED) */
static volatile int trig_last = -1;
static int dirty_pat, dirty_cfg;
static u32 dirty_ms;
static int audit = -1;
static u32 audit_ms;

static int str_eq(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }

/* ---------------- le son (sous interruption) ---------------- */
struct voice { float pos, rate, gain, lim; int on; };
static struct voice vo[16];
static float acc_pair;                 /* échantillons depuis le début de la paire de pas en cours */
static int pair_half;                  /* 0 : prochain pas = pair (début de paire), 1 : impair */
static float click_env, click_ph, click_inc;

static float pow2(float x)             /* 2^x sans libm (|x| <= 2) */
{
    int i = (int)(x + 8.0f) - 8;
    float f = x - (float)i, r = 1.0f + f * (0.6931472f + f * (0.2402265f + f * 0.0555041f));
    for (; i > 0; i--) r *= 2.0f;
    for (; i < 0; i++) r *= 0.5f;
    return r;
}
static void trig(int s)
{
    struct voice *v = &vo[s];
    v->rate = pow2(pitch[s] / 12.0f);
    v->lim = len[s] * (float)po_snd_len[s];
    v->gain = svol[s];
    v->pos = 0.0f;
    v->on = 1;
    trig_mask |= (u16)(1u << s);
    trig_last = s;
}
static void do_step(void)
{
    u16 m;
    int s;
    step = (step + 1) & 15;
    if (step == 0 && queued >= 0) {      /* le pattern choisi part au début du tour (useSelectedPattern) */
        cur_pat = queued;
        queued = -1;
    }
    m = pat[cur_pat][step];
    for (s = 0; s < 16; s++)
        if (m >> s & 1u)
            trig(s);
    if (metro && (step & 3) == 0) {
        click_env = 0.5f;
        click_ph = 0.0f;
        click_inc = (step == 0 ? 2000.0f : 1000.0f) / 44100.0f;
    }
}
static void audio(short *l, short *r, unsigned int n)
{
    unsigned int i;
    int s;
    float spstep = 44100.0f * 60.0f / ((float)bpm * 4.0f), off = spstep * (1.0f + (float)swing / 100.0f);
    n_audio++;
    for (i = 0; i < n; i++) {
        float x = 0.0f;
        if (playing) {
            if (pair_half == 0 && acc_pair <= 0.0f) {
                do_step();
                pair_half = 1;
            } else if (pair_half == 1 && acc_pair >= off) {
                do_step();
                pair_half = 2;
            }
            acc_pair += 1.0f;
            beat_f += 1.0f / spstep;
            if (pair_half == 2 && acc_pair >= 2.0f * spstep) {
                acc_pair -= 2.0f * spstep;
                pair_half = 0;
                if (acc_pair > 0.0f)
                    acc_pair = 0.0f;
            }
        }
        for (s = 0; s < 16; s++) {
            struct voice *v = &vo[s];
            int k;
            float a, g;
            if (!v->on)
                continue;
            k = (int)v->pos;
            if (v->pos >= v->lim || k + 1 >= (int)po_snd_len[s]) {
                v->on = 0;
                continue;
            }
            a = (float)po_snd[po_snd_off[s] + (u32)k];
            a += ((float)po_snd[po_snd_off[s] + (u32)k + 1u] - a) * (v->pos - (float)k);
            g = v->gain;
            if (v->lim - v->pos < 300.0f)  /* (fin coupée par B : un fondu de 300 échantillons) */
                g *= (v->lim - v->pos) / 300.0f;
            x += a * g;
            v->pos += v->rate;
        }
        if (click_env > 0.001f) {
            float p = click_ph * 2.0f - 1.0f;
            x += (p < 0 ? -p : p) * 2.0f * 9000.0f * click_env - 9000.0f * click_env;
            click_ph += click_inc;
            if (click_ph >= 1.0f)
                click_ph -= 1.0f;
            click_env *= 0.9985f;
        }
        x *= 0.8f;
        if (x > (float)peak) peak = (int)x;
        if (x > 32000.0f) x = 32000.0f;
        if (x < -32000.0f) x = -32000.0f;
        l[i] = r[i] = (short)x;
    }
}

/* ---------------- fichiers : patterns (JSON du site), réglages, câblage ---------------- */
static char fbuf[65536];              /* (patterns.json pleins : 16 x 16 pas x 16 sons, environ 50 Ko) */

static int pat_load(void)
{
    int n = host->file_read("patterns.json", fbuf, sizeof fbuf - 1), i, d = 0, pi = -1, pl = -1, key_note = 0;
    u16 tmp[16][16];
    if (n <= 0)
        return 0;
    fbuf[n] = 0;
    for (i = 0; i < 16; i++) {
        int k;
        for (k = 0; k < 16; k++)
            tmp[i][k] = 0;
    }
    for (i = 0; i < n; i++) {
        char c = fbuf[i];
        if (c == '"') {                  /* une chaîne : « note » attend un nombre */
            int j = i + 1;
            while (j < n && fbuf[j] != '"')
                j++;
            key_note = (j - i - 1 == 4 && fbuf[i + 1] == 'n' && fbuf[i + 2] == 'o' && fbuf[i + 3] == 't' && fbuf[i + 4] == 'e');
            i = j;
        } else if (c == '[' || c == '{') {
            d++;
            if (c == '{' && d == 2) { pi++; pl = -1; }
            if (c == '[' && d == 4) pl++;
        } else if (c == ']' || c == '}') {
            d--;
        } else if (c >= '0' && c <= '9' && key_note) {
            int v = 0;
            while (i < n && fbuf[i] >= '0' && fbuf[i] <= '9')
                v = v * 10 + (fbuf[i++] - '0');
            i--;
            key_note = 0;
            if (d == 5 && pi >= 0 && pi < 16 && pl >= 0 && pl < 16 && v >= 1 && v <= 16)
                tmp[pi][pl] |= (u16)(1u << (v - 1));
        }
    }
    if (pi != 15)
        return 0;                        /* (16 patterns, comme le site les exige) */
    for (i = 0; i < 16; i++) {
        int k;
        for (k = 0; k < 16; k++)
            pat[i][k] = tmp[i][k];
    }
    return 1;
}
static int put_s(char *o, int p, const char *s) { while (*s) o[p++] = *s++; return p; }
static int put_u(char *o, int p, int v)
{
    char t[8];
    int k = 0;
    if (v < 0) { o[p++] = '-'; v = -v; }
    do t[k++] = (char)('0' + v % 10); while ((v /= 10) && k < 7);
    while (k) o[p++] = t[--k];
    return p;
}
static void pat_save(void)
{
    int p = 0, i, k, s, first;
    fbuf[p++] = '[';
    for (i = 0; i < 16; i++) {
        p = put_s(fbuf, p, i ? ",{\"notes\":[" : "{\"notes\":[");
        for (k = 0; k < 16; k++) {
            fbuf[p++] = k ? ',' : '[';
            if (k) fbuf[p++] = '[';
            first = 1;
            for (s = 0; s < 16; s++)
                if (pat[i][k] >> s & 1u) {
                    p = put_s(fbuf, p, first ? "{\"note\":" : ",{\"note\":");
                    p = put_u(fbuf, p, s + 1);
                    fbuf[p++] = '}';
                    first = 0;
                }
            fbuf[p++] = ']';
        }
        p = put_s(fbuf, p, "]}");
    }
    fbuf[p++] = ']';
    fbuf[p++] = '\n';
    host->file_write("patterns.json", fbuf, (u32)p);
}
/* réglages : des entiers séparés par des espaces : bpm swing métronome son pattern, puis par son : hauteur (1/100 de
 * demi-ton), durée (%), volume (%) */
static void cfg_save(void)
{
    int p = 0, s;
    p = put_u(fbuf, p, bpm); fbuf[p++] = ' ';
    p = put_u(fbuf, p, swing); fbuf[p++] = ' ';
    p = put_u(fbuf, p, metro); fbuf[p++] = ' ';
    p = put_u(fbuf, p, sel_snd); fbuf[p++] = ' ';
    p = put_u(fbuf, p, cur_pat); fbuf[p++] = '\n';
    for (s = 0; s < 16; s++) {
        p = put_u(fbuf, p, (int)(pitch[s] * 100.0f + (pitch[s] < 0 ? -0.5f : 0.5f))); fbuf[p++] = ' ';
        p = put_u(fbuf, p, (int)(len[s] * 100.0f + 0.5f)); fbuf[p++] = ' ';
        p = put_u(fbuf, p, (int)(svol[s] * 100.0f + 0.5f)); fbuf[p++] = '\n';
    }
    host->file_write("po12.txt", fbuf, (u32)p);
}
static void cfg_load(void)
{
    int v[5 + 48], nv = 0, i, n = host->file_read("po12.txt", fbuf, sizeof fbuf - 1);
    if (n <= 0)
        return;
    for (i = 0; i < n && nv < 53;) {
        int neg = 0, x = 0, any = 0;
        while (i < n && !(fbuf[i] == '-' || (fbuf[i] >= '0' && fbuf[i] <= '9')))
            i++;
        if (i < n && fbuf[i] == '-') { neg = 1; i++; }
        while (i < n && fbuf[i] >= '0' && fbuf[i] <= '9') { x = x * 10 + (fbuf[i++] - '0'); any = 1; }
        if (any)
            v[nv++] = neg ? -x : x;
    }
    if (nv < 53)
        return;
    bpm = v[0] < 30 ? 30 : v[0] > 300 ? 300 : v[0];
    swing = v[1] < 0 ? 0 : v[1] > 50 ? 50 : v[1];
    metro = v[2] & 1;
    sel_snd = v[3] & 15;
    cur_pat = v[4] & 15;
    for (i = 0; i < 16; i++) {
        float p = (float)v[5 + 3 * i] / 100.0f, d = (float)v[6 + 3 * i] / 100.0f, g = (float)v[7 + 3 * i] / 100.0f;
        pitch[i] = p < -12.0f ? -12.0f : p > 12.0f ? 12.0f : p;
        len[i] = d < 0.05f ? 0.05f : d > 1.0f ? 1.0f : d;
        svol[i] = g < 0.0f ? 0.0f : g > 1.5f ? 1.5f : g;
    }
}
/* câblage : chaque lien (« fm1 », « playplus », « shift ») d'un objet de « links » */
static int ctl_of(const char *s, int n)
{
    char t[40];
    int i;
    if (n >= (int)sizeof t)
        return -1;
    for (i = 0; i < n; i++)
        t[i] = s[i];
    t[n] = 0;
    if (t[0] == 'P' && t[1] == 'O' && t[2] == '_' && t[3] >= '1' && t[3] <= '9') {
        int v = t[3] - '0';
        if (t[4] >= '0' && t[4] <= '9')
            v = v * 10 + t[4] - '0';
        return v >= 1 && v <= 16 ? v - 1 : -1;
    }
    for (i = 0; i < NCTL - 16; i++)
        if (str_eq(t, CTL_NAME[i]))
            return 16 + i;
    return -1;
}
static int num_at(const char *s, int n)
{
    int v = 0, i = 0;
    if (!n) return -1;
    for (; i < n; i++) {
        if (s[i] < '0' || s[i] > '9') return -1;
        v = v * 10 + s[i] - '0';
    }
    return v;
}
static void map_parse(const char *j, int n)
{
    int i, d = 0, ctl = -1, sh = 0, kind = -1, idx = -1, key = 0;   /* key 1 fm1, 2 playplus, 3 shift */
    for (i = 0; i < 2 * 160; i++) map_pad[i / 160][i % 160] = NONE;
    for (i = 0; i < 2 * 16; i++) map_btn[i / 16][i % 16] = map_knob[i / 16][i % 16] = NONE;
    map_enc[0] = map_enc[1] = NONE;
    for (i = 0; i < n; i++) {
        char c = j[i];
        if (c == '"') {
            int a = i + 1, b = a;
            while (b < n && j[b] != '"') b++;
            if (key == 1) ctl = ctl_of(j + a, b - a), key = 0;
            else if (key == 2) {
                const char *s = j + a;
                int m = b - a;
                if (m > 4 && s[0] == 'p' && s[1] == 'a' && s[2] == 'd' && s[3] == ':') kind = 0, idx = num_at(s + 4, m - 4);
                else if (m > 4 && s[0] == 'b' && s[1] == 't' && s[2] == 'n' && s[3] == ':') kind = 1, idx = num_at(s + 4, m - 4);
                else if (m > 5 && s[0] == 'k' && s[1] == 'n' && s[2] == 'o' && s[3] == 'b' && s[4] == ':') kind = 2, idx = num_at(s + 5, m - 5);
                else if (m == 3 && s[0] == 'e' && s[1] == 'n' && s[2] == 'c') kind = 3, idx = 0;
                key = 0;
            } else if (d == 3) {
                int m = b - a;
                const char *s = j + a;
                key = (m == 3 && s[0] == 'f' && s[1] == 'm' && s[2] == '1') ? 1
                    : (m == 8 && s[0] == 'p' && s[1] == 'l' && s[2] == 'a' && s[7] == 's') ? 2
                    : (m == 5 && s[0] == 's' && s[1] == 'h' && s[4] == 't') ? 3 : 0;
            }
            i = b;
        } else if (c == '{' || c == '[') {
            d++;
            if (c == '{' && d == 3) ctl = -1, sh = 0, kind = -1, idx = -1, key = 0;
        } else if (c == '}' || c == ']') {
            if (c == '}' && d == 3 && ctl >= 0 && idx >= 0) {
                if (kind == 0 && idx < 160) map_pad[sh][idx] = (u8)ctl;
                else if (kind == 1 && idx < 16) map_btn[sh][idx] = (u8)ctl;
                else if (kind == 2 && idx < 16) map_knob[sh][idx] = (u8)ctl;
                else if (kind == 3) map_enc[sh] = (u8)ctl;
            }
            d--;
        } else if (key == 3 && (c == 't' || c == 'f')) {
            sh = c == 't';
            key = 0;
        }
    }
}
static int strlen_(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void map_load(void)
{
    int n = host->file_read("map.json", fbuf, sizeof fbuf - 1);
    if (n > 0) {
        fbuf[n] = 0;
        map_parse(fbuf, n);
    } else
        map_parse(po_map_default, strlen_(po_map_default));
}

/* ---------------- la logique du PO ---------------- */
static u32 icon_ok_until, icon_fail_until;
static void say(int ok) { u32 t = host->millis() + 1000u; if (ok) icon_ok_until = t; else icon_fail_until = t; }   /* (icônes réussite / échec du LCD) */
static void touch_pat(void) { dirty_pat = 1; dirty_ms = host->millis(); }
static void touch_cfg(void) { dirty_cfg = 1; dirty_ms = host->millis(); }
static u32 q_until_set, q_t0_set;
static int q_show_set = -2;
static void choose_pattern(int p)
{
    if (playing) { queued = p; q_show_set = p; }   /* en lecture : à la fin du tour */
    else {                               /* à l'arrêt : tout de suite, le LCD montre l'attente un moment (60000 / bpm ms) */
        cur_pat = p; queued = -1; step = -1;
        q_show_set = p; q_t0_set = host->millis(); q_until_set = q_t0_set + (u32)(60000 / bpm);
    }
    touch_cfg();
}
static void ctl_down(int c)
{
    int k;
    if (c < 16) {                        /* les numéros */
        if (mode == 1 || held[C_SOUND]) { sel_snd = c; mode = 0; used[C_SOUND] = 1; trig(c); touch_cfg(); }
        else if (mode == 2 || held[C_PATTERN]) { choose_pattern(c); mode = 0; used[C_PATTERN] = 1; }
        else if (mode == 3) {
            for (k = 0; k < 16; k++) pat[c][k] = pat[copy_src][k];
            mode = 0; touch_pat(); say(1);
        } else if (write_on) {
            pat[cur_pat][c] ^= (u16)(1u << sel_snd);
            touch_pat();
            if (!playing) trig(sel_snd);
        } else
            trig(c);
        return;
    }
    switch (c) {
    case C_SOUND:
        if (held[C_SPECIAL]) { used[C_SPECIAL] = 1; audit = 0; audit_ms = 0; break; }
        mode = mode == 1 ? 0 : 1; used[C_SOUND] = 0; break;
    case C_PATTERN:
        if (held[C_SPECIAL]) { used[C_SPECIAL] = 1; copy_src = cur_pat; mode = 3; say(1); break; }
        mode = mode == 2 ? 0 : 2; used[C_PATTERN] = 0; break;
    case C_BPM:
        if (held[C_SPECIAL]) { used[C_SPECIAL] = 1; metro ^= 1; touch_cfg(); used[C_BPM] = 1; break; }
        used[C_BPM] = 0; break;          /* (le changement : au relâché, s'il n'a pas servi avec A ou B) */
    case C_PLAY:
        if (held[C_SPECIAL]) { used[C_SPECIAL] = 1; pat_save(); cfg_save(); dirty_pat = dirty_cfg = 0; say(1); break; }
        playing = !playing;
        if (playing) { step = -1; acc_pair = 0.0f; pair_half = 0; beat_f = 0.0f; }
        else step = -1;
        break;
    case C_WRITE:
        if (held[C_SPECIAL]) { used[C_SPECIAL] = 1; say(pat_load()); cfg_load(); break; }
        if (held[C_PATTERN]) { used[C_PATTERN] = 1; mode = 0; goto clrpat; }
        if (held[C_SOUND]) { used[C_SOUND] = 1; mode = 0; goto clrsnd; }
        write_on ^= 1; break;
    case C_CLRPAT:
    clrpat:
        for (k = 0; k < 16; k++) pat[cur_pat][k] = 0;
        touch_pat(); say(1); break;
    case C_CLRSND:
    clrsnd:
        for (k = 0; k < 16; k++) pat[cur_pat][k] &= (u16)~(1u << sel_snd);
        touch_pat(); say(1); break;
    case C_SAVE: pat_save(); cfg_save(); dirty_pat = dirty_cfg = 0; say(1); break;
    case C_LOAD: say(pat_load()); cfg_load(); break;
    case C_COPY: copy_src = cur_pat; mode = 3; say(1); break;
    case C_METRO: metro ^= 1; touch_cfg(); break;
    case C_AUDIT: audit = 0; audit_ms = 0; break;
    default: break;
    }
}
static void ctl_up(int c)
{
    if (c == C_SOUND && used[C_SOUND] && mode == 1) mode = 0;
    if (c == C_PATTERN && used[C_PATTERN] && mode == 2) mode = 0;
    if (c == C_BPM && !used[C_BPM]) {    /* useBPM : 80 -> 120 -> 140 -> 80 */
        bpm = bpm < 120 ? 120 : bpm < 140 ? 140 : 80;
        bpm_changed = 1;
        touch_cfg();
    }
}
static float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static void ctl_turn(int c, int n)
{
    if (c == C_KA && held[C_BPM]) { used[C_BPM] = 1; c = C_TEMPO; }
    else if (c == C_KB && held[C_BPM]) { used[C_BPM] = 1; c = C_SWING; }
    else if (c == C_KA && held[C_SOUND]) { used[C_SOUND] = 1; c = C_SVOL; }
    switch (c) {
    case C_KA: pitch[sel_snd] = clampf(pitch[sel_snd] + 0.25f * (float)n, -12.0f, 12.0f); break;
    case C_KB: len[sel_snd] = clampf(len[sel_snd] + 0.01f * (float)n, 0.05f, 1.0f); break;
    case C_TEMPO: bpm += n; bpm = bpm < 30 ? 30 : bpm > 300 ? 300 : bpm; bpm_changed = 1; break;
    case C_SWING: swing += n; swing = swing < 0 ? 0 : swing > 50 ? 50 : swing; break;
    case C_SVOL: svol[sel_snd] = clampf(svol[sel_snd] + 0.02f * (float)n, 0.0f, 1.5f); break;
    default: return;
    }
    touch_cfg();
}
static void press(u8 c, int down)
{
    if (c == NONE) return;
    if (down) {
        if (held[c] < 8) held[c]++;
        ctl_down(c);
    } else if (held[c]) {
        if (!--held[c]) ctl_up(c);
    }
}
static void event(unsigned int kind, unsigned int a, unsigned int b)
{
    n_event++;
    if (kind == PGI_EV_BUTTON && a == 10u && b != 2u)
        shift_held = b == 0u;
    if (kind == PGI_EV_PAD && a < 160u && b != 2u) {
        u8 c = shift_held && map_pad[1][a] != NONE ? map_pad[1][a] : map_pad[0][a];
        press(c, b == 0u);
    } else if (kind == PGI_EV_BUTTON && a < 16u && b != 2u) {
        u8 c = shift_held && a != 10u && map_btn[1][a] != NONE ? map_btn[1][a] : map_btn[0][a];
        press(c, b == 0u);
    } else if (kind == PGI_EV_KNOB && a < 16u) {
        u8 c = shift_held && map_knob[1][a] != NONE ? map_knob[1][a] : map_knob[0][a];
        if (c != NONE) ctl_turn(c, (int)b);
    } else if (kind == PGI_EV_ENCODER) {
        u8 c = shift_held && map_enc[1] != NONE ? map_enc[1] : map_enc[0];
        if (c != NONE) ctl_turn(c, (int)b);
    }
}

/* ---------------- LED : le bloc 1-16 et les fonctions, couleurs à nous ---------------- */
static u8 led_now[160][3];
static void led(int i, int r, int g, int b)
{
    if (led_now[i][0] == r && led_now[i][1] == g && led_now[i][2] == b) return;
    led_now[i][0] = (u8)r, led_now[i][1] = (u8)g, led_now[i][2] = (u8)b;
    host->led((u32)i, (u32)r, (u32)g, (u32)b);
}
static void leds(u32 now)
{
    static u8 want[160][3];
    int i, blink = (now / 200u) & 1u, st = step;
    for (i = 0; i < 160; i++) want[i][0] = want[i][1] = want[i][2] = 0;
    for (i = 0; i < 160; i++) {
        u8 c = map_pad[0][i];
        int r = 0, g = 0, b = 0;
        if (c == NONE) continue;
        if (c < 16) {
            if (mode == 1 || held[C_SOUND]) { r = 0; g = c == sel_snd ? 255 : 40; b = c == sel_snd ? 60 : 10; }
            else if (mode == 2 || held[C_PATTERN] || mode == 3) {
                int any = 0, k;
                for (k = 0; k < 16; k++) any |= pat[c][k];
                if (c == cur_pat) r = 60, g = 140, b = 255;
                else if (c == queued && blink) r = 60, g = 140, b = 255;
                else if (any) r = 0, g = 20, b = 90;
                else r = 5, g = 5, b = 20;
            } else if (write_on) {
                if (pat[cur_pat][c] >> sel_snd & 1u) r = 255, g = 90, b = 0; else r = 25, g = 12, b = 4;
                if (playing && c == st) r = g = b = 255;
            } else {
                r = g = b = 22;
                if (pat[cur_pat][c]) r = 70, g = 60, b = 50;
                if (playing && c == st) r = g = b = 255;
            }
        } else switch (c) {
            case C_SOUND: r = 0; g = mode == 1 ? 255 : 70; b = mode == 1 ? 60 : 15; break;
            case C_PATTERN: r = mode >= 2 ? 60 : 10; g = mode >= 2 ? 140 : 30; b = mode >= 2 ? 255 : 90; break;
            case C_BPM: r = 200; g = 170; b = 0;
                if (playing && (st & 3) == 0) r = g = 255, b = 120;
                break;
            case C_SPECIAL: r = held[C_SPECIAL] ? 200 : 60; g = 0; b = held[C_SPECIAL] ? 255 : 90; break;
            case C_FX: r = 0; g = 40; b = 40; break;
            case C_PLAY: r = 0; g = playing ? 255 : 50; b = 0; break;
            case C_WRITE: r = write_on ? 255 : 60; g = 0; b = 0; break;
            default: r = g = b = 30; break;
        }
        want[i][0] = (u8)r, want[i][1] = (u8)g, want[i][2] = (u8)b;
    }
    for (i = 0; i < 160; i++) led(i, want[i][0], want[i][1], want[i][2]);
}

/* ---------------- l'écran : le LCD de po-12 web, segment par segment ----------------
 * Les dessins sont ceux du site (src/components/LCD, SVG), capturés et recomposés dans le carré par lcd/capture.py et
 * lcd/compose.py (build/lcd.c) : un fond (le dessin fixe), puis 141 segments, chacun gris clair éteint (« hidden ») ou
 * presque noir allumé (« visible »), et le métronome (2 masques). Ce qui suit décide quels segments sont allumés,
 * comme les composants du site (les numéros = l'ordre des segments dans la page, segments.json) :
 *   0-2 modes HIP-HOP / DISCO / TECHNO (MetronomeAndMode) ; 3 le « 1 » partiel, 4-24 trois chiffres de 7 segments,
 *   25 AM, 26 PM (TimeBox, ClockDigit) ; 27-42 les 16 pas (BottomBeatIndicator) ; 43-46 lecture, écriture, échec,
 *   réussite (icons) ; 47-50 SpoolIndicator, 51-58 SpoolFeeder, 59-62 les bobines (useSpoolAnimator), 63-64 le pied
 *   haut / bas (SpoolStamp), 65-66 les éclairs (éteints sur le site), 67-68 la roue paire / impaire (SpinningWheel) ;
 *   69-94 le personnage (CoolFigure, useFigureAnimator) ; 95-124 les 4 indicateurs de pattern (PatternIndicators) ;
 *   125-132 bobine B niveaux 1-8, 133-140 bobine A (ABSoundTumblers) ; 141-142 le métronome (retourné, droit). */
extern const unsigned char po_lcd_static[], po_lcd_mask[];
extern const short po_lcd_seg[][5];
extern const int po_lcd_nseg;
#define NSEG 141
#define RGB(r, g, b) (u16)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3))
static u8 seg_on[NSEG + 2];
static u16 fb[240 * 240];               /* (l'hôte garde le pointeur et lit plus tard : une image entière) */

/* le personnage : useFigureAnimator (drapeaux, minuteries par piste, durée = 60000 / 16 / bpm ms) */
enum { F_KICK = 1, F_HH = 2, F_DRUM = 4, F_FDRUM = 8, F_CLAP = 16, F_FCLAP = 32, F_BELL1 = 64, F_BELL2 = 128 };
static u32 fig;
struct ftimer { u32 at; u8 track, kind; };    /* kind : 0 fin batterie, 1 fin clap, 2 fin charleston, 3 fin kick, 4 cloche bascule, 5 cloche fin */
static struct ftimer ft[24];
static int nft;
static void ft_clear(int track) { int i, j = 0; for (i = 0; i < nft; i++) if (ft[i].track != track) ft[j++] = ft[i]; nft = j; }
static void ft_add(int track, int kind, u32 at) { if (nft < 24) { ft[nft].at = at; ft[nft].track = (u8)track; ft[nft].kind = (u8)kind; nft++; } }
static int switching(u32 now);
static void fig_sounds(u32 mask, u32 now)       /* interpretSounds : bit s = son s + 1 */
{
    u32 iv = (u32)(60000 / 16 / bpm), bi = iv / 2;
    if (!mask || switching(now)) return;
    if (mask & ((1u << 3) | (1u << 6) | (1u << 7) | (1u << 12) | (1u << 13))) {    /* cloche : 4, 7, 8, 13, 14 */
        ft_clear(0); fig = (fig | F_BELL1) & ~(u32)F_BELL2;
        ft_add(0, 4, now + bi); ft_add(0, 4, now + 2 * bi); ft_add(0, 4, now + 3 * bi); ft_add(0, 5, now + 4 * bi);
    }
    if (mask & ((1u << 1) | (1u << 4) | (1u << 10) | (1u << 11))) {              /* batterie : 2, 5, 11, 12 */
        ft_clear(1); fig = (fig | F_DRUM) & ~(u32)(F_FDRUM | F_FCLAP); ft_add(1, 0, now + iv);
    }
    if (mask & ((1u << 5) | (1u << 8) | (1u << 9))) {                              /* clap : 6, 9, 10 */
        ft_clear(2); fig = (fig | F_CLAP) & ~(u32)(F_FCLAP | F_FDRUM); ft_add(2, 1, now + iv);
    }
    if (mask & (1u << 2)) {                                                          /* charleston : 3 */
        ft_clear(3); fig = (fig | F_HH) & ~(u32)(F_FDRUM | F_FCLAP); ft_add(3, 2, now + iv);
    }
    if (mask & 1u) { ft_clear(4); fig |= F_KICK; ft_add(4, 3, now + iv); }          /* kick : 1 */
}
static void fig_tick(u32 now)
{
    int i = 0;
    while (i < nft) {
        if ((int)(now - ft[i].at) >= 0) {
            switch (ft[i].kind) {
            case 0: fig = (fig & ~(u32)F_DRUM) | F_FDRUM; break;
            case 1: fig = (fig & ~(u32)F_CLAP) | F_FCLAP; break;
            case 2: fig = (fig & ~(u32)F_HH) | F_FDRUM; break;
            case 3: fig &= ~(u32)F_KICK; break;
            case 4: fig ^= F_BELL1 | F_BELL2; break;
            default: fig &= ~(u32)(F_BELL1 | F_BELL2); break;
            }
            ft[i] = ft[--nft];
        } else i++;
    }
}
/* data-anim-show / data-anim-hide des segments 69-94 (0 : pas animé) */
static const u8 FIG_SHOW[26] = {F_HH, F_FCLAP, F_FDRUM, F_CLAP, F_DRUM, F_FCLAP, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                F_BELL1, 0, F_BELL2, F_KICK, F_KICK, 0, 0, 0, F_BELL1, 0};
static const u8 FIG_HIDE[26] = {0, F_HH, 0, F_FDRUM, 0, F_DRUM, 0, 0, 0, 0, 0, 0, 0, 0, F_KICK, 0,
                                0, 0, 0, 0, 0, F_KICK, 0, F_BELL1, 0, F_BELL1};
/* les autres : 1 toujours, 2 si changement de pattern, 3 sinon, 0 jamais (CoolFigure : isSwitchingPatterns) */
static const u8 FIG_STATIC[26] = {0, 0, 0, 0, 0, 0, 2, 0, 2, 0, 0, 3, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0};

/* le pattern affiché, la bobine qui tourne : useSelectedPattern, useSpoolAnimator */
static int q_show = -1;                 /* pattern en attente montré (0..15), -1 aucun */
static u32 q_until, q_t0, bpm_ms;
static int switching(u32 now)
{
    if (playing) return queued >= 0 && step >= 12 ? 1 : 0;   /* (le site : en attente à partir du pas 13) */
    return q_show >= 0 && (int)(q_until - now) > 0;
}
static const u8 PAT_CFG[16] = {          /* bits : 0 topLeft, 1 topRight, 2 mid, 3 bottomLeft, 4 bottomRight, 5 bottom, 6 topVert, 7 bottomVert */
    1 | 2 | 8 | 16, 1 | 16, 1 | 4 | 64, 4 | 8 | 16 | 32, 1 | 2, 1 | 4 | 8, 2 | 4 | 16, 4 | 32, 8 | 16, 4, 8 | 16 | 32,
    4 | 32 | 64 | 128, 1 | 2 | 4 | 8 | 16, 4 | 64 | 128, 1 | 2 | 32, 4 | 8};
static const u8 DIG[12] = {0x77, 0x30, 0x5D, 0x79, 0x3A, 0x6B, 0x6F, 0x31, 0x7F, 0x3B, 0x08, 0x00};  /* digitMap, bit i = segment i */
static void digit(int base, int d) { int i; for (i = 0; i < 7; i++) seg_on[base + i] = (u8)(DIG[d] >> i & 1u); }

static int between(float x, float a, float b) { return x >= a && x < b; }
static float fmodp(float x, float m) { int k = (int)(x / m); float r = x - (float)k * m; return r < 0 ? r + m : r; }
static void lcd_state(u32 now)
{
    int i, k, sw = switching(now), cbi;
    float cb = playing ? beat_f : 0.0f;
    for (i = 0; i < NSEG + 2; i++) seg_on[i] = 0;
    seg_on[0] = bpm == 80; seg_on[1] = bpm == 120; seg_on[2] = bpm == 140;
    /* TimeBox : le tempo 2 s après un changement ; en lecture « -nn » (le son choisi) ; sinon l'heure sur le site
     * (pas d'horloge ici : le tempo) */
    if (now - bpm_ms < 2000u || !playing) {
        digit(4, bpm / 100 % 10); digit(11, bpm / 10 % 10); digit(18, bpm % 10);
        seg_on[3] = 0;
    } else {
        digit(4, 10); digit(11, (sel_snd + 1) / 10); digit(18, (sel_snd + 1) % 10);
        seg_on[3] = 1;
    }
    cbi = (int)fmodp(cb, 16.0f);
    seg_on[27 + cbi] = 1;
    seg_on[43] = (u8)playing; seg_on[44] = (u8)write_on;
    seg_on[45] = (int)(icon_fail_until - now) > 0; seg_on[46] = (int)(icon_ok_until - now) > 0;
    /* la machine à coudre */
    {
        float b7 = fmodp(cb, 7.0f), b8 = fmodp(cb, 8.0f);
        int ai = 0, inact = -1, sp = 0;
        if (between(b7, 2, 3) || between(b7, 6, 7)) ai = 1;
        else if (between(b7, 3, 4) || between(b7, 5, 6)) ai = 2;
        else if (between(b7, 4, 5)) ai = 3;
        seg_on[47 + ai] = 1;
        if (playing) inact = (int)b8;
        for (k = 0; k < 8; k++) seg_on[51 + k] = inact != 7 - k;
        if (sw) {
            if (playing) { float ph = fmodp(cb, 4.0f); sp = ph < 0.8f ? 1 : ph < 1.6f ? 2 : ph < 2.4f ? 3 : ph < 3.2f ? 2 : 1; }
            else {                                   /* 1, 2, 3, 2, 1, 0 toutes les 60000 / bpm / 6 ms */
                static const u8 SEQ[6] = {1, 2, 3, 2, 1, 0};
                int n = (int)((now - q_t0) / (u32)(60000 / bpm / 6));
                sp = n <= 0 ? 0 : n > 6 ? 0 : SEQ[n - 1];
            }
        }
        seg_on[59 + sp] = 1;
        seg_on[63] = fmodp(cb, 2.0f) < 1.0f; seg_on[64] = !seg_on[63];
        seg_on[67] = fmodp(cb, 0.125f) < 0.0625f; seg_on[68] = !seg_on[67];
    }
    /* le personnage */
    for (i = 0; i < 26; i++) {
        int on;
        if (FIG_SHOW[i] || FIG_HIDE[i] || i == 14) {
            on = FIG_SHOW[i] ? (fig & FIG_SHOW[i]) != 0 : 1;
            if (FIG_HIDE[i] && (fig & FIG_HIDE[i])) on = 0;
            if (sw) on = 0;
        } else
            on = FIG_STATIC[i] == 1 || (FIG_STATIC[i] == 2 && sw) || (FIG_STATIC[i] == 3 && !sw);
        seg_on[69 + i] = (u8)on;
    }
    /* les 4 indicateurs : le k-ième s'efface au pas 16 - k ; au-delà, il montre le pattern en attente */
    for (k = 0; k < 4; k++) {
        int base = 95 + k * 8, n = k == 3 ? 6 : 8, p = cur_pat, cfg;
        if (cbi == 15 - k) continue;
        if (cbi > 15 - k && sw && q_show >= 0) p = q_show;
        if (!playing && sw && q_show >= 0) p = q_show;
        cfg = PAT_CFG[p];
        for (i = 0; i < n; i++) seg_on[base + i] = (u8)(cfg >> i & 1u);
    }
    /* les bobines : A = la hauteur du son choisi, B = sa durée (0..8 niveaux) */
    {
        int la = (int)((pitch[sel_snd] + 12.0f) / 3.0f + 0.5f), lb = (int)(len[sel_snd] * 8.0f + 0.5f);
        for (i = 0; i < 8; i++) { seg_on[125 + i] = lb > i; seg_on[133 + i] = la > i; }
    }
    seg_on[NSEG + (fmodp(cb, 2.0f) < 1.0f ? 0 : 1)] = 1;
}
static void blend(u16 *p, int a, u16 col)
{
    int c = *p, r = c >> 11, g = (c >> 5) & 63, b = c & 31;
    r += ((col >> 11) - r) * a / 15; g += (((col >> 5) & 63) - g) * a / 15; b += ((col & 31) - b) * a / 15;
    *p = (u16)(r << 11 | g << 5 | b);
}
static void draw(u32 now)
{
    const u16 BEIGE = RGB(245, 245, 220), GHOST = RGB(210, 210, 200), INK = RGB(24, 24, 22);
    int y0, i, x, y;
    lcd_state(now);
    for (y0 = 0; y0 < 240; y0 += 24) {
        u16 *strip = fb + y0 * 240;
        for (i = 0; i < 240 * 24; i++) {
            int a = po_lcd_static[(y0 * 240 + i) >> 1];
            a = (i & 1) ? a & 15 : a >> 4;
            strip[i] = BEIGE;
            if (a) blend(&strip[i], a, INK);
        }
        for (i = 0; i < NSEG + 2; i++) {
            const short *sg = po_lcd_seg[i];
            int sx = sg[0], sy = sg[1], w = sg[2], h = sg[3];
            u16 col = seg_on[i] ? INK : GHOST;
            if (!w || sy >= y0 + 24 || sy + h <= y0) continue;
            if (i >= NSEG && !seg_on[i]) continue;   /* (le métronome n'a pas de gris) */
            for (y = sy < y0 ? y0 : sy; y < sy + h && y < y0 + 24; y++)
                for (x = 0; x < w; x++) {
                    int X = sx + x, j = (y - sy) * w + x, a;
                    if (X < 0 || X >= 240) continue;
                    a = po_lcd_mask[sg[4] + (j >> 1)];
                    a = (j & 1) ? a & 15 : a >> 4;
                    if (a) blend(&strip[(y - y0) * 240 + X], a, col);
                }
        }
    }
    host->screen(fb, 0, 240, 0);
}

/* ---------------- bandes latérales ---------------- */
static char b_bpm[6], b_pat[6], b_snd[6], b_sw[6], b_a[6], b_b[6];
static const char *bands[16] = {"BPM", b_bpm, "PAT", b_pat, "SON", b_snd, "SWG", b_sw,
                                "A", b_a, "B", b_b, 0, 0, 0, 0};
static void band_num(char *o, int v) { int p = put_u(o, 0, v); o[p] = 0; }

/* ---------------- diagnostic (02/12) : /Guests/PO12/diag.txt toutes les 2 s si /Guests/PO12/diag.on existe ---------------- */
static u32 n_tick, n_draw, diag_on = 2, diag_ms;
static void diag(u32 now)
{
    int p = 0;
    if (diag_on == 2) diag_on = host->file_read("diag.on", fbuf, 4) >= 0;
    if (!diag_on || now - diag_ms < 2000u) return;
    diag_ms = now;
    p = put_s(fbuf, p, "ms "); p = put_u(fbuf, p, (int)now);
    p = put_s(fbuf, p, "\ntick "); p = put_u(fbuf, p, (int)n_tick);
    p = put_s(fbuf, p, "\naudio "); p = put_u(fbuf, p, (int)n_audio);
    p = put_s(fbuf, p, "\nevent "); p = put_u(fbuf, p, (int)n_event);
    p = put_s(fbuf, p, "\ndraw "); p = put_u(fbuf, p, (int)n_draw);
    p = put_s(fbuf, p, "\nplaying "); p = put_u(fbuf, p, playing);
    p = put_s(fbuf, p, "\nstep "); p = put_u(fbuf, p, step);
    p = put_s(fbuf, p, "\npeak "); p = put_u(fbuf, p, peak);
    p = put_s(fbuf, p, "\nbpm "); p = put_u(fbuf, p, bpm);
    fbuf[p++] = '\n';
    host->file_write("diag.txt", fbuf, (u32)p);
}

/* ---------------- init, boucle ---------------- */
static int loaded;
static u32 last_led, last_draw;
static void init(const struct pgi_host *h)
{
    int s;
    host = h;
    for (s = 0; s < 16; s++) { len[s] = 1.0f; svol[s] = 1.0f; pitch[s] = 0.0f; }
    /* le pattern de démonstration du site (usePattern : pattern1) */
    {
        static const signed char D[16] = {1, 2, 0, 3, 0, 1, 0, 1, 1, 0, 3, 0, 1, 1, 0, 3};
        for (s = 0; s < 16; s++) if (D[s]) pat[0][s] = (u16)(1u << (D[s] - 1));
    }
    for (s = 0; s < 160; s++) led_now[s][0] = led_now[s][1] = led_now[s][2] = 1;   /* (tout réécrire au début) */
}
static void tick(void)
{
    u32 now = host->millis();
    n_tick++;
    if (!loaded) {                       /* (fichiers : boucle principale seulement) */
        loaded = 1;
        map_load();
        pat_load();
        cfg_load();
    }
    if (audit >= 0 && now - audit_ms >= 350u) {   /* ✱ + SOUND : les 16 sons à la suite */
        trig(audit);
        audit_ms = now;
        if (++audit >= 16) audit = -1;
    }
    if ((dirty_pat || dirty_cfg) && now - dirty_ms > 3000u) {   /* sauvegarde automatique, 3 s après le dernier changement */
        if (dirty_pat) pat_save();
        if (dirty_cfg) cfg_save();
        dirty_pat = dirty_cfg = 0;
    }
    {                                    /* le LCD : le personnage, l'attente de pattern, le tempo affiché */
        u32 m = trig_mask;
        trig_mask = 0;
        if (q_show_set != -2) { q_show = q_show_set; q_t0 = q_t0_set; q_until = q_until_set; q_show_set = -2;
            if (switching(now)) { nft = 0; fig = 0; } }
        if (playing && queued < 0 && q_show >= 0) q_show = -1;
        if (switching(now)) { nft = 0; fig = 0; }
        fig_sounds(m, now);
        fig_tick(now);
        if (bpm_changed) { bpm_changed = 0; bpm_ms = now; }
    }
    if (now - last_led >= 20u) { last_led = now; leds(now); }
    if (now - last_draw >= 33u) {
        last_draw = now;
        band_num(b_bpm, bpm); band_num(b_pat, cur_pat + 1); band_num(b_snd, sel_snd + 1); band_num(b_sw, swing);
        band_num(b_a, (int)(pitch[sel_snd] * (pitch[sel_snd] < 0 ? -1.0f : 1.0f)));
        if (pitch[sel_snd] < 0) { b_a[0] = '-'; band_num(b_a + 1, (int)-pitch[sel_snd]); }
        band_num(b_b, (int)(len[sel_snd] * 100.0f));
        draw(now);
        n_draw++;
    }
    diag(now);
}

PGI_GUEST_BANDS("PO12", init, audio, event, tick, bands);
