#!/usr/bin/env python3
"""Construit l'invité PGI « LXR-02 » : le firmware officiel de la LXR-02 (Erica Synths, GPL-3.0, NON modifié) compilé
pour le Cortex-M7 du Play+, au-dessus de notre carte simulée (guest/lxr02/board.c), lancé par Avrek OS.

usage : guest/lxr02/build_lxr02.py [sortie.pgi]        → guest/lxr02/LXR-02.pgi et guest/lxr02/card.img

Étapes (tout dans guest/lxr02/build/, ignoré par git) :
  1. le dépôt d'Erica Synths cloné dans ~/src/lxr02 au commit FW_COMMIT (jamais modifié) ; sa propre configuration
     CMake donne la liste des fichiers et leurs options de compilation (compile_commands.json) ;
  2. en-têtes générés : gen/lxr_remap.h + lxr_remap.c (chaque périphérique de la STM32 devient une variable en RAM),
     gen/core_cm7.h (pareil pour SCB, NVIC, SysTick, DWT, FPU…), gen/map_lxr.h (la matrice
     docs/correspondance/lxr02.json en tables C) ;
  3. compilation par arm-none-eabi-gcc (le compilateur d'Erica Synths), avec ses options fichier par fichier, sauf les
     pilotes HAL de ST, le démarrage et syscalls/sysmem/delay (remplacés par hal.c, board.c, syscalls.c) ;
  4. édition des liens à 0x81800000 (lxr02.ld), newlib-nano ; image brute = .text + .data, vérifiée ;
  5. la carte SD de la LXR : une image FAT de 6 Mo avec le projet 0 rempli des 64 premiers kits d'usine de la LXR-02
     (fichiers .SND du dépôt Elixir, assets/kits/factory, distribués avec l'accord d'Erica Synths).

Licences : firmware GPL-3.0 (Erica Synths) ; le .pgi et card.img sont pour l'usage personnel du propriétaire, jamais
commités ni distribués. Outils : arm-none-eabi-gcc + newlib (paquets gcc-arm-none-eabi, libnewlib-arm-none-eabi),
cmake, ninja, mtools, mkfs.fat."""
import json
import os
import re
import shlex
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
SRC = os.path.expanduser('~/src')
FW_REPO, FW_URL, FW_COMMIT = os.path.join(SRC, 'lxr02'), 'https://github.com/erica-synths/lxr-desktop-app', '5de79e0'
KITS_REPO, KITS_URL, KITS_COMMIT = os.path.join(SRC, 'elixir'), 'https://github.com/dmajka/elixir', '243d14a'
B = os.path.join(HERE, 'build')
GEN = os.path.join(B, 'gen')
SDRAM8_BASE, SDRAM8_LIMIT, MAGIC = 0x81800000, 0x7FE000, 0x31494750
CARD_MB = int(os.environ.get('LXR_CARD_MB', '6'))   # (diagnostic 30/11 : LXR_CARD_MB=2 LXR_NAME=LXR2MB)
LXR_NAME = os.environ.get('LXR_NAME', 'LXR-02')
CC = 'arm-none-eabi-gcc'
ARCH = ['-mcpu=cortex-m7', '-mthumb', '-mfpu=fpv5-d16', '-mfloat-abi=hard', '-mfp16-format=ieee']

# remplacés par notre carte (comme lxr02-recomp, 2.engine/tools/firmware-sources.py) : la couche matérielle seulement
REPLACED_DIRS = ('Drivers/STM32F7xx_HAL_Driver/Src/', 'Core/Startup/')
REPLACED_FILES = ('Core/Src/syscalls.c', 'Core/Src/sysmem.c', 'Core/Src/delay.c')
DROP = ('-I', '-mcpu', '-mthumb', '-mfpu', '-mfloat-abi', '--specs', '-mfp16-format', '-o', '-c', '-MD', '-MT', '-MF', '-g')


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode:
        sys.stderr.write(r.stdout[-6000:] + r.stderr[-12000:])
        raise SystemExit('échec : %s' % ' '.join(cmd[:4]))
    return r


def repo(path, url, commit):
    if not os.path.isdir(path):
        run(['git', 'clone', '-q', url, path])
    run(['git', '-C', path, 'checkout', '-q', commit])


def compile_db():
    """les fichiers du firmware et leurs options, d'après la configuration CMake d'Erica Synths (sans la compiler)"""
    fwb = os.path.join(B, 'fw')
    db = os.path.join(fwb, 'compile_commands.json')
    if not os.path.exists(db):
        run(['cmake', '-S', FW_REPO, '-B', fwb, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_EXPORT_COMPILE_COMMANDS=ON'])
    up = os.path.realpath(FW_REPO)
    out = []
    for e in json.load(open(db)):
        f = os.path.realpath(e['file'])
        rel = os.path.relpath(f, up)
        if rel.startswith(REPLACED_DIRS) or rel in REPLACED_FILES or not f.endswith('.c'):
            continue
        toks = shlex.split(e['command'])[1:]
        flags, skip = [], False
        for t in toks:
            if skip:
                skip = False
                continue
            if t in ('-o', '-MF', '-MT'):
                skip = True
                continue
            if t.startswith(DROP) or t == f or t.endswith(('.c', '.s', '.S')):
                continue
            flags.append(t)
        out.append((f, rel, flags))
    return out


def gen_remap():
    """chaque « #define GPIOA ((GPIO_TypeDef *) GPIOA_BASE) » de l'en-tête de ST pointe sur une variable à nous ; les
    ports GPIO passent par lxr_gpio_access() (BSRR en écriture seule appliqué à ODR, décodage du LCD). GPIOx_REAL :
    la variable sans cet appel (pour la carte)."""
    src = os.path.join(FW_REPO, 'Drivers/CMSIS/Device/ST/STM32F7xx/Include/stm32f765xx.h')
    pat = re.compile(r'^#define\s+(\w+)\s+\(\(\s*(\w+)\s*\*\s*\)\s*(\w+)\s*\)\s*$')
    defs = []
    for line in open(src, encoding='latin-1'):
        m = pat.match(line.strip())
        if m and m.group(3).endswith('BASE'):
            defs.append(m.groups())
    h = ['/* généré par guest/lxr02/build_lxr02.py depuis stm32f765xx.h : ne pas modifier. */',
         '#ifndef LXR_REMAP_H', '#define LXR_REMAP_H', 'GPIO_TypeDef *lxr_gpio_access(GPIO_TypeDef *port);']
    c = ['/* généré par guest/lxr02/build_lxr02.py : une variable à zéro par périphérique. */', '#include "stm32f7xx.h"']
    seen = set()
    for name, typ, base in defs:
        h.append('extern %s lxrp_%s;' % (typ, base))
        h.append('#undef %s' % name)
        if typ == 'GPIO_TypeDef':
            h.append('#define %s (lxr_gpio_access(&lxrp_%s))' % (name, base))
            h.append('#define %s_REAL (&lxrp_%s)' % (name, base))
        else:
            h.append('#define %s (&lxrp_%s)' % (name, base))
        if base not in seen:
            seen.add(base)
            c.append('%s lxrp_%s;' % (typ, base))
    h.append('#endif')
    open(os.path.join(GEN, 'lxr_remap.h'), 'w').write('\n'.join(h) + '\n')
    open(os.path.join(GEN, 'lxr_remap.c'), 'w').write('\n'.join(c) + '\n')


def gen_core():
    """core_cm7.h de CMSIS avec SCB, NVIC, SysTick, DWT, FPU… en variables (lxr_core_<NOM>) ; les intrinsèques
    (__disable_irq, __get_FPSCR…) restent les vraies, celles de cmsis_gcc.h."""
    core = open(os.path.join(FW_REPO, 'Drivers/CMSIS/Include/core_cm7.h'), encoding='latin-1').read()
    pat = re.compile(r'^(\s*)#define\s+(\w+)\s+\(\(\s*(\w+)\s*\*\s*\)\s*(\w+)\s*\)(.*)$', re.M)
    ext = []

    def repl(m):
        ind, name, typ, base, rest = m.groups()
        if not base.endswith('_BASE'):
            return m.group(0)
        ext.append((typ, name))
        return '%s#define %s (&lxr_core_%s)%s' % (ind, name, name, rest)
    core2 = pat.sub(repl, core)
    decl = ''.join('extern %s lxr_core_%s;\n' % (t, n) for t, n in ext)
    first = core2.index('(&lxr_core_')
    ls = core2.rfind('\n', 0, first) + 1
    core2 = core2[:ls] + '/* (AvrekStudio) cœur du Cortex-M7 de la LXR en variables */\n' + decl + core2[ls:]
    open(os.path.join(GEN, 'core_cm7.h'), 'w').write('/* généré depuis core_cm7.h (CMSIS) par build_lxr02.py */\n' + core2)
    c = ['#include "stm32f7xx.h"'] + sorted({'%s lxr_core_%s;' % (t, n) for t, n in ext})
    open(os.path.join(GEN, 'lxr_core.c'), 'w').write('\n'.join(c) + '\n')
    return [n for _, n in ext]


# index des 41 boutons et LED de la LXR-02 (Core/Inc/buttonHandler.h, ledHandler.h : même ordre) -> groupe de couleur
def led_group(i):
    if i in (0, 40):
        return 3                                   # BAR
    if 1 <= i <= 7:
        return 1                                   # voix
    if 8 <= i <= 11 or 16 <= i <= 19:
        return 2                                   # SELECT (OSC, AEG…)
    if 24 <= i <= 27:
        return 4                                   # VOICE, PERF, LOAD, SAVE
    if 32 <= i <= 35:
        return 5                                   # SHIFT, PLAY, REC, COPY
    return 0                                       # pas 1..16


def gen_map():
    """docs/correspondance/lxr02.json (format lxr02-playplus-map/1 de la page de câblage) -> build/gen/map_lxr.h"""
    src = os.path.join(ROOT, 'docs', 'correspondance', 'lxr02.json')
    m = json.load(open(src))
    assert m.get('format') == 'lxr02-playplus-map/1', m.get('format')
    pad, btn, knob, led_pad = [-1] * 160, [-1] * 32, [-1] * 15, [-1] * 41
    ana = {'POT1': 0, 'POT2': 1, 'POT3': 2, 'POT4': 3, 'FADER1': 8, 'FADER2': 9, 'FADER3': 10, 'FADER4': 11,
           'FADER5': 12, 'FADER6': 13, 'FADER7': 20}
    enc = False
    for l in m['links']:
        if l.get('shift'):
            print('attention : couche Shift pas encore prise en charge, lien ignoré :', l['lxr'], l['playplus'])
            continue
        kind, _, n = l['playplus'].partition(':')
        x = l['lxr']
        if x == 'ENC':
            enc = kind == 'enc'
            continue
        if x in ana:
            if kind == 'knob':
                knob[int(n)] = ana[x]
            continue
        v = 41 if x == 'ENC_PUSH' else l.get('lxr_num')
        if v is None:
            continue
        if kind == 'pad':
            pad[int(n)] = v
            if v <= 40:
                led_pad[v] = int(n)
        elif kind == 'btn':
            btn[int(n)] = v
    arr = lambda t, n, a: 'static const %s %s[%d] = {%s};' % (t, n, len(a), ', '.join(str(x) for x in a))  # noqa: E731
    out = ['/* généré par guest/lxr02/build_lxr02.py depuis docs/correspondance/lxr02.json : ne pas modifier.',
           ' * map_pad[pad] / map_btn[bouton B] : bouton de la LXR-02 (0..40, ordre de buttonHandler.h), 41 = clic DATA ;',
           ' * map_knob[potard] : 0..3 POT1..4, 8..13 faders (index ADC), 20 = VOLUME ; map_led_pad[LED] : pad allumé. */',
           '#define MAP_ENC_PUSH 41', '#define MAP_VOLUME 20', '#define MAP_ENC %d' % int(enc),
           arr('signed char', 'map_pad', pad), arr('signed char', 'map_btn', btn), arr('signed char', 'map_knob', knob),
           arr('short', 'map_led_pad', led_pad), arr('unsigned char', 'map_led_grp', [led_group(i) for i in range(41)])]
    cols = [c for c in m.get('pad_colors', []) if 0 <= int(c.get('pad', -1)) < 160]
    if cols:                                       # (outil Peindre de la page : couleur et luminosité par état)
        hx = lambda v: int(str(v).lstrip('#')[:6] or '0', 16)  # noqa: E731
        out += ['#define MAP_HAS_COLORS 1', '#define MAP_NCOL %d' % len(cols),
                'static const unsigned int map_col[%d][5] = {%s};' % (len(cols), ', '.join(
                    '{%d, 0x%06X, %d, 0x%06X, %d}' % (int(c['pad']), hx(c.get('on', '#000000')), int(c.get('on_level', 100)),
                                                       hx(c.get('off', '#000000')), int(c.get('off_level', 100))) for c in cols))]
    open(os.path.join(GEN, 'map_lxr.h'), 'w').write('\n'.join(out) + '\n')


def make_card(out):
    """image FAT de CARD_MB Mo, sans table de partitions (comme une carte formatée par un Mac), disposée comme la
    sauvegarde de projet du firmware (presetManager.c, relevé par lxr02-recomp tools/mkcard-kit.sh) :
    /PROJ.IDX (projet 0), /PROJ00/PRJ.NFO (nom), /PROJ00/NN-NAME.SND (kits). GLO.CFG absent : le firmware l'écrit."""
    repo(KITS_REPO, KITS_URL, KITS_COMMIT)
    env = dict(os.environ, MTOOLS_SKIP_CHECK='1')
    if os.path.exists(out):
        os.remove(out)
    run(['mkfs.fat', '-C', '-n', 'LXR', '-S', '512', out, str(CARD_MB * 1024)])
    tmp = os.path.join(B, 'card_tmp')
    os.makedirs(tmp, exist_ok=True)
    open(os.path.join(tmp, 'proj.idx'), 'wb').write(b'\0')
    open(os.path.join(tmp, 'prj.nfo'), 'wb').write(b'factory ')
    run(['mmd', '-i', out, '::/PROJ00'], env=env)
    run(['mcopy', '-i', out, os.path.join(tmp, 'proj.idx'), '::/PROJ.IDX'], env=env)
    run(['mcopy', '-i', out, os.path.join(tmp, 'prj.nfo'), '::/PROJ00/PRJ.NFO'], env=env)
    kits = sorted(f for f in os.listdir(os.path.join(KITS_REPO, 'assets/kits/factory')) if f.upper().endswith('.SND'))[:64]
    for i, k in enumerate(kits):
        nm = re.sub(r'^\d+-', '', k)[:-4].upper()
        nm = re.sub(r'[^A-Z0-9_]', '_', nm)[:5]
        run(['mcopy', '-i', out, os.path.join(KITS_REPO, 'assets/kits/factory', k), '::/PROJ00/%02d-%s.SND' % (i, nm)], env=env)
    return len(kits)


def build(out=None):
    repo(FW_REPO, FW_URL, FW_COMMIT)
    os.makedirs(os.path.join(B, 'obj'), exist_ok=True)
    os.makedirs(GEN, exist_ok=True)
    out = out or os.path.join(HERE, 'LXR-02.pgi')
    units = compile_db()
    gen_remap()
    gen_core()
    gen_map()
    inc = ['-I', os.path.join(HERE, 'shim'), '-I', GEN, '-I', HERE, '-I', os.path.join(ROOT, 'guest', 'sdk'),
           '-I', os.path.join(ROOT, 'cfw', 'src')]
    up = FW_REPO
    for d in ['Core/Inc', 'Drivers/STM32F7xx_HAL_Driver/Inc', 'Drivers/STM32F7xx_HAL_Driver/Inc/Legacy',
              'Drivers/CMSIS/Device/ST/STM32F7xx/Include', 'Drivers/CMSIS/Include', 'Middlewares/Third_Party/FatFs/src',
              'FATFS/App', 'FATFS/Target', 'Middlewares/JS/STM32_USB_Device_Library/Core/Inc',
              'Middlewares/JS/STM32_USB_Device_Library/Class/CDC/Inc', 'USB_DEVICE_MIDI/App', 'USB_DEVICE_MIDI/Target']:
        inc += ['-I', os.path.join(up, d)]
    board = ['-DDWT_STM32_DELAY_H', '-ffunction-sections', '-fdata-sections']
    jobs = []
    for f, rel, flags in units:
        o = os.path.join(B, 'obj', rel.replace('/', '_')[:-2] + '.o')
        jobs.append(([CC] + flags + ARCH + board + inc + ['-c', f, '-o', o], o, rel))
    common = ['-DSTM32F765xx', '-DUSE_HAL_DRIVER', '-O3', '-std=gnu11', '-ffast-math', '-freciprocal-math', '-Wall',
              '-Wno-unused-function', '-DPGI_GUEST_BASE=PGI_SDRAM8_BASE',
              '-DLXR_CARD_MB=%du' % CARD_MB, '-DLXR_NAME="%s"' % LXR_NAME]
    for s in ['board.c', 'hal.c', 'syscalls.c', os.path.join(GEN, 'lxr_remap.c'), os.path.join(GEN, 'lxr_core.c')]:
        p = s if os.path.isabs(s) else os.path.join(HERE, s)
        o = os.path.join(B, 'obj', 'plat_' + os.path.basename(p)[:-2] + '.o')
        jobs.append(([CC] + common + ARCH + board + inc + ['-c', p, '-o', o], o, os.path.basename(p)))

    def comp(j):
        cmd, o, rel = j
        r = subprocess.run(cmd, capture_output=True, text=True)
        return rel, o, r
    fails = []
    objs = []
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
        for rel, o, r in ex.map(comp, jobs):
            if r.returncode:
                fails.append((rel, r.stderr))
            objs.append(o)
    if fails:
        for rel, err in fails[:8]:
            sys.stderr.write('--- %s\n%s\n' % (rel, err[-3000:]))
        raise SystemExit('%d fichiers en échec' % len(fails))
    elf = os.path.join(B, 'lxr02.elf')
    run([CC] + ARCH + ['--specs=nano.specs', '-nostartfiles', '-T', os.path.join(HERE, 'lxr02.ld'), '-Wl,--gc-sections',
                       '-Wl,-e,pgi_header', '-Wl,-u,pgi_header', '-Wl,-Map,' + os.path.join(B, 'lxr02.map'), '-o', elf]
        + objs + ['-lm', '-lc', '-lgcc'])
    run(['arm-none-eabi-objcopy', '-O', 'binary', '--only-section=.text', '--only-section=.data', elf, out])
    img = open(out, 'rb').read()
    magic, abi, image_end, bss_end = struct.unpack_from('<4I', img, 0)
    base, = struct.unpack_from('<I', img, 48)
    if 0 < image_end - base - len(img) < 8:
        img += bytes(image_end - base - len(img))
        open(out, 'wb').write(img)
    if magic != MAGIC or base != SDRAM8_BASE or image_end != base + len(img) or bss_end > base + SDRAM8_LIMIT:
        raise SystemExit('image incohérente : magie %#x base %#x fin %#x bss %#x taille %d' % (magic, base, image_end, bss_end, len(img)))
    print('%s : %d o, mémoire totale %d o / %d (SDRAM %#x), %d fichiers du firmware' % (
        out, len(img), bss_end - base, SDRAM8_LIMIT, base, len(units)))
    card = os.path.join(os.path.dirname(out), 'card.img')
    n = make_card(card)
    print('%s : %d Mo, %d kits d’usine dans /PROJ00' % (card, CARD_MB, n))
    return out


if __name__ == '__main__':
    build(sys.argv[1] if len(sys.argv) > 1 else None)
