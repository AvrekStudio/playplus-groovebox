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
static int shift_held;
static volatile u16 trig_mask;         /* sons partis depuis la dernière image (pour l'écran et les LED) */
static volatile int trig_last = -1;
static int dirty_pat, dirty_cfg;
static u32 dirty_ms, msg_ms;
static const char *msg;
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
        if (x > 32000.0f) x = 32000.0f;
        if (x < -32000.0f) x = -32000.0f;
        l[i] = r[i] = (short)x;
    }
}

/* ---------------- fichiers : patterns (JSON du site), réglages, câblage ---------------- */
static char fbuf[65536];              /* (patterns.json pleins : 16 x 16 pas x 16 sons, environ 50 Ko) */

static void pat_load(void)
{
    int n = host->file_read("patterns.json", fbuf, sizeof fbuf - 1), i, d = 0, pi = -1, pl = -1, key_note = 0;
    u16 tmp[16][16];
    if (n <= 0)
        return;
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
        return;                          /* (16 patterns, comme le site les exige) */
    for (i = 0; i < 16; i++) {
        int k;
        for (k = 0; k < 16; k++)
            pat[i][k] = tmp[i][k];
    }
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
        msg = "MAP SD";
    } else
        map_parse(po_map_default, strlen_(po_map_default));
}

/* ---------------- la logique du PO ---------------- */
static void say(const char *m) { msg = m; msg_ms = host->millis(); }
static void touch_pat(void) { dirty_pat = 1; dirty_ms = host->millis(); }
static void touch_cfg(void) { dirty_cfg = 1; dirty_ms = host->millis(); }
static void choose_pattern(int p)
{
    if (playing) queued = p;             /* en lecture : à la fin du tour */
    else { cur_pat = p; queued = -1; step = -1; }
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
            mode = 0; touch_pat(); say("COLLE");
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
        if (held[C_SPECIAL]) { used[C_SPECIAL] = 1; copy_src = cur_pat; mode = 3; say("COPIE"); break; }
        mode = mode == 2 ? 0 : 2; used[C_PATTERN] = 0; break;
    case C_BPM:
        if (held[C_SPECIAL]) { used[C_SPECIAL] = 1; metro ^= 1; touch_cfg(); used[C_BPM] = 1; break; }
        used[C_BPM] = 0; break;          /* (le changement : au relâché, s'il n'a pas servi avec A ou B) */
    case C_PLAY:
        if (held[C_SPECIAL]) { used[C_SPECIAL] = 1; pat_save(); cfg_save(); dirty_pat = dirty_cfg = 0; say("SAUVE"); break; }
        playing = !playing;
        if (playing) { step = -1; acc_pair = 0.0f; pair_half = 0; }
        else step = -1;
        break;
    case C_WRITE:
        if (held[C_SPECIAL]) { used[C_SPECIAL] = 1; pat_load(); cfg_load(); say("CHARGE"); break; }
        if (held[C_PATTERN]) { used[C_PATTERN] = 1; mode = 0; goto clrpat; }
        if (held[C_SOUND]) { used[C_SOUND] = 1; mode = 0; goto clrsnd; }
        write_on ^= 1; break;
    case C_CLRPAT:
    clrpat:
        for (k = 0; k < 16; k++) pat[cur_pat][k] = 0;
        touch_pat(); say("EFFACE"); break;
    case C_CLRSND:
    clrsnd:
        for (k = 0; k < 16; k++) pat[cur_pat][k] &= (u16)~(1u << sel_snd);
        touch_pat(); say("SON RETIRE"); break;
    case C_SAVE: pat_save(); cfg_save(); dirty_pat = dirty_cfg = 0; say("SAUVE"); break;
    case C_LOAD: pat_load(); cfg_load(); say("CHARGE"); break;
    case C_COPY: copy_src = cur_pat; mode = 3; say("COPIE"); break;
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
    case C_TEMPO: bpm += n; bpm = bpm < 30 ? 30 : bpm > 300 ? 300 : bpm; break;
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

/* ---------------- l'écran : un LCD façon PO, dessiné à nous ---------------- */
static u16 fb[240 * 240];
#define RGB(r, g, b) (u16)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3))
#define BG RGB(214, 218, 196)
#define INK RGB(22, 24, 18)
#define GHOST RGB(192, 197, 175)
static void rect(int x, int y, int w, int h, u16 c)
{
    int i, j;
    for (j = y; j < y + h; j++)
        if (j >= 0 && j < 240)
            for (i = x; i < x + w; i++)
                if (i >= 0 && i < 240) fb[j * 240 + i] = c;
}
static void dot(int x, int y, int t, u16 c) { rect(x - t / 2, y - t / 2, t, t, c); }
static void line(int x0, int y0, int x1, int y1, int t, u16 c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        int e2;
        dot(x0, y0, t, c);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * e;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
static const char FONT_CH[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-%:+.?/*";
static const u8 FONT[][7] = {
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{31,2,4,2,1,17,14},{2,6,10,18,31,2,2},
    {31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{28,18,17,17,17,18,28},{31,16,16,30,16,16,31},
    {31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,2,18,12},
    {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,17,25,21,19,17,17},{14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,17,10,4,4,4},
    {31,1,2,4,8,16,31},{0,0,0,31,0,0,0},{24,25,2,4,8,19,3},{0,12,12,0,12,12,0},{0,4,4,31,4,4,0},{0,0,0,0,0,12,12},
    {14,17,1,2,4,0,4},{0,1,2,4,8,16,0},{0,4,21,14,21,4,0}};
static int text(int x, int y, const char *s, int sc, u16 c)
{
    for (; *s; s++, x += 6 * sc) {
        int k, r, b;
        for (k = 0; FONT_CH[k] && FONT_CH[k] != *s; k++) {}
        if (!FONT_CH[k]) continue;
        for (r = 0; r < 7; r++)
            for (b = 0; b < 5; b++)
                if (FONT[k][r] >> (4 - b) & 1u) rect(x + b * sc, y + r * sc, sc, sc, c);
    }
    return x;
}
/* un chiffre à 7 segments (l'afficheur du tempo), w x h ; éteints en GHOST comme sur un vrai LCD */
static void seg7(int x, int y, int w, int h, int d)
{
    static const u8 SEG[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    int t = 4, m = d < 0 ? 0 : SEG[d % 10], hh = h / 2;
    rect(x + t, y, w - 2 * t, t, m & 1 ? INK : GHOST);
    rect(x + w - t, y + t, t, hh - t, m & 2 ? INK : GHOST);
    rect(x + w - t, y + hh, t, hh - t, m & 4 ? INK : GHOST);
    rect(x + t, y + h - t, w - 2 * t, t, m & 8 ? INK : GHOST);
    rect(x, y + hh, t, hh - t, m & 16 ? INK : GHOST);
    rect(x, y + t, t, hh - t, m & 32 ? INK : GHOST);
    rect(x + t, y + hh - t / 2, w - 2 * t, t, m & 64 ? INK : GHOST);
}
static int pose, pose_t;
static void figure(int cx, int cy, int p)   /* le petit danseur : 4 poses, une par coup */
{
    static const signed char ARM[4][4] = {{-14, -10, 14, -10}, {-12, 8, 14, -14}, {-14, -14, 12, 8}, {-10, 10, 10, 10}};
    static const signed char LEG[4][4] = {{-8, 22, 8, 22}, {-12, 20, 6, 22}, {-6, 22, 12, 20}, {-10, 18, 10, 18}};
    dot(cx, cy - 22, 10, INK);                     /* tête */
    line(cx, cy - 16, cx, cy + 6, 3, INK);          /* corps */
    line(cx, cy - 10, cx + ARM[p][0], cy - 10 + ARM[p][1], 3, INK);
    line(cx, cy - 10, cx + ARM[p][2], cy - 10 + ARM[p][3], 3, INK);
    line(cx, cy + 6, cx + LEG[p][0], cy + 6 + LEG[p][1], 3, INK);
    line(cx, cy + 6, cx + LEG[p][2], cy + 6 + LEG[p][3], 3, INK);
}
static void spool(int x, int y, const char *lab, float v)   /* A / B : une bobine qui se remplit (0..1) */
{
    int h = 48, f = (int)(v * (float)h), i;
    text(x + 4, y, lab, 2, INK);
    rect(x, y + 18, 20, 3, INK);
    rect(x, y + 18 + h + 4, 20, 3, INK);
    for (i = 0; i < h; i += 4) rect(x + 3, y + 22 + h - i - 2, 14, 2, i < f ? INK : GHOST);
}
static void draw(u32 now)
{
    int i, k, st = step, blink = (now / 250u) & 1u;
    char t[24];
    rect(0, 0, 240, 240, BG);
    /* tempo : HIP-HOP / DISCO / TECHNO (useBPM), puis l'afficheur */
    text(8, 8, "HIP-HOP", 1, bpm == 80 ? INK : GHOST);
    text(8, 18, "DISCO", 1, bpm == 120 ? INK : GHOST);
    text(8, 28, "TECHNO", 1, bpm == 140 ? INK : GHOST);
    seg7(150, 8, 22, 34, bpm >= 100 ? bpm / 100 : -1);
    seg7(176, 8, 22, 34, bpm / 10 % 10);
    seg7(202, 8, 22, 34, bpm % 10);
    /* les 16 patterns en 4 x 4 (PatternIndicators) */
    for (i = 0; i < 16; i++) {
        int x = 10 + (i & 3) * 15, y = 52 + (i >> 2) * 15, any = 0;
        for (k = 0; k < 16; k++) any |= pat[i][k];
        if (i == cur_pat || (i == queued && blink)) rect(x, y, 12, 12, INK);
        else {
            rect(x, y, 12, 12, any ? INK : GHOST);
            rect(x + 2, y + 2, 8, 8, BG);
            if (any) rect(x + 4, y + 4, 4, 4, INK);
        }
    }
    /* le danseur, qui change de pose à chaque coup */
    if (trig_mask) { pose = (pose + 1 + (trig_last & 1)) & 3; trig_mask = 0; pose_t = (int)now; }
    figure(112, 86, playing || (int)now - pose_t < 300 ? pose : 3);
    /* A et B : hauteur et durée du son choisi */
    spool(166, 50, "A", (pitch[sel_snd] + 12.0f) / 24.0f);
    spool(200, 50, "B", len[sel_snd]);
    /* icônes : lecture, écriture, métronome ; le son choisi ; le mode en cours */
    if (playing) for (i = 0; i < 12; i++) rect(10 + i / 2 * 0 + i, 128 + i / 2, 1, 12 - i, INK);
    else for (i = 0; i < 12; i++) rect(10 + i, 128 + i / 2, 1, 12 - i, GHOST);
    for (i = 0; i < 12; i++) for (k = 0; k < 12; k++) {
        int dx = i - 6, dy = k - 6;
        if (dx * dx + dy * dy <= 30) fb[(128 + k) * 240 + 30 + i] = write_on ? INK : GHOST;
    }
    text(50, 130, "MET", 1, metro ? INK : GHOST);
    t[0] = 'S'; t[1] = 'O'; t[2] = 'N'; t[3] = ' '; t[4] = (char)('0' + (sel_snd + 1) / 10); t[5] = (char)('0' + (sel_snd + 1) % 10); t[6] = 0;
    text(10, 152, t, 2, INK);
    t[0] = 'P'; t[1] = 'A'; t[2] = 'T'; t[3] = ' '; t[4] = (char)('0' + (cur_pat + 1) / 10); t[5] = (char)('0' + (cur_pat + 1) % 10); t[6] = 0;
    text(130, 152, t, 2, INK);
    {
        int p = 0;
        p = put_s(t, p, "SW ");
        p = put_u(t, p, swing);
        t[p++] = '%';
        t[p] = 0;
        text(10, 176, t, 1, swing ? INK : GHOST);
    }
    if (mode == 1 && blink) text(80, 176, "SON ?", 1, INK);
    else if (mode == 2 && blink) text(80, 176, "PATTERN ?", 1, INK);
    else if (mode == 3 && blink) text(80, 176, "COLLER ?", 1, INK);
    else if (write_on) text(80, 176, "WRITE", 1, INK);
    if (msg && now - msg_ms < 1200u) { rect(60, 190, 120, 16, INK); text(66, 194, msg, 1, BG); }
    /* les 16 pas (BottomBeatIndicator) : pleins = des sons, celui en cours en grand */
    for (i = 0; i < 16; i++) {
        int x = 8 + i * 14, on = write_on ? (int)(pat[cur_pat][i] >> sel_snd & 1u) : pat[cur_pat][i] != 0;
        rect(x, 220, 12, 8, on ? INK : GHOST);
        if (playing && i == st) rect(x, 212, 12, 4, INK);
    }
    host->screen(fb, 0, 240, 0);
}

/* ---------------- bandes latérales ---------------- */
static char b_bpm[6], b_pat[6], b_snd[6], b_sw[6], b_a[6], b_b[6];
static const char *bands[16] = {"BPM", b_bpm, "PAT", b_pat, "SON", b_snd, "SWG", b_sw,
                                "A", b_a, "B", b_b, 0, 0, 0, 0};
static void band_num(char *o, int v) { int p = put_u(o, 0, v); o[p] = 0; }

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
    if (now - last_led >= 20u) { last_led = now; leds(now); }
    if (now - last_draw >= 33u) {
        last_draw = now;
        band_num(b_bpm, bpm); band_num(b_pat, cur_pat + 1); band_num(b_snd, sel_snd + 1); band_num(b_sw, swing);
        band_num(b_a, (int)(pitch[sel_snd] * (pitch[sel_snd] < 0 ? -1.0f : 1.0f)));
        if (pitch[sel_snd] < 0) { b_a[0] = '-'; band_num(b_a + 1, (int)-pitch[sel_snd]); }
        band_num(b_b, (int)(len[sel_snd] * 100.0f));
        draw(now);
    }
}

PGI_GUEST_BANDS("PO12", init, audio, event, tick, bands);
