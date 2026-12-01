#!/usr/bin/env python3
"""Construit PO12.pgi : les 16 sons de ulnd/po-12 (public/samples/1..16.wav, 44,1 kHz, 16 bits, stéréo) changés en
mono 16 bits dans build/sons.c (pas dans git : on ne versionne pas les sons), le câblage par défaut\n(docs/correspondance/po12.json) dans build/carte.c, puis po12.c + sons.c + carte.c par guest/build.py.
Le dépôt : ~/src/po-12 (cloné s'il manque, commit fixé).
usage: python3 guest/po12/build_po12.py   ->  guest/po12/po12.pgi"""
import os
import subprocess
import sys
import wave
import array

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..'))
import build  # noqa: E402

REPO = os.path.expanduser('~/src/po-12')
COMMIT = 'f269d7f'


def main():
    if not os.path.isdir(REPO):
        subprocess.run(['git', 'clone', '-q', 'https://github.com/ulnd/po-12', REPO], check=True)
    subprocess.run(['git', '-C', REPO, 'checkout', '-q', COMMIT], check=True)
    bdir = os.path.join(HERE, 'build')
    os.makedirs(bdir, exist_ok=True)
    data, offs = [], []
    for k in range(1, 17):
        w = wave.open(os.path.join(REPO, 'public', 'samples', '%d.wav' % k))
        ch, sw, n = w.getnchannels(), w.getsampwidth(), w.getnframes()
        assert sw == 2 and w.getframerate() == 44100, (k, sw, w.getframerate())
        a = array.array('h', w.readframes(n))
        mono = [(a[i * ch] + a[i * ch + ch - 1]) // 2 for i in range(n)]
        offs.append((len(data), n))
        data += mono
    with open(os.path.join(bdir, 'sons.c'), 'w') as f:
        f.write('/* généré par build_po12.py depuis ulnd/po-12 public/samples (ne pas versionner) */\n')
        f.write('const unsigned int po_snd_off[16] = {%s};\n' % ', '.join(str(o) for o, _ in offs))
        f.write('const unsigned int po_snd_len[16] = {%s};\n' % ', '.join(str(n) for _, n in offs))
        f.write('const short po_snd[%d] = {\n' % len(data))
        for i in range(0, len(data), 24):
            f.write(','.join(str(x) for x in data[i:i + 24]) + ',\n')
        f.write('};\n')
    # le câblage par défaut : celui du propriétaire (docs/correspondance/po12.json), en chaîne C
    js = open(os.path.join(HERE, '..', '..', 'docs', 'correspondance', 'po12.json'), encoding='utf-8').read()
    with open(os.path.join(bdir, 'carte.c'), 'w') as f:
        f.write('/* généré par build_po12.py depuis docs/correspondance/po12.json */\nconst char po_map_default[] =\n')
        for ln in js.encode('utf-8').split(b'\n'):
            f.write('"' + ''.join(chr(c) if 32 <= c < 127 and c not in (34, 92) else '\\%03o' % c for c in ln) + '\\n"\n')
        f.write(';\n')
    # le LCD du site, segment par segment (lcd/capture.py : Chrome sur le site compilé ; lcd/compose.py : le carré)
    cap = os.path.join(bdir, 'lcd_capture')
    if not os.path.exists(os.path.join(cap, 'segments.json')):
        subprocess.run([sys.executable, os.path.join(HERE, 'lcd', 'capture.py'), cap], check=True)
    subprocess.run([sys.executable, os.path.join(HERE, 'lcd', 'compose.py'), cap, os.path.join(bdir, 'lcd.c')], check=True)
    link_sdram(os.path.join(HERE, 'po12.pgi'), [os.path.join(HERE, 'po12.c'), os.path.join(bdir, 'sons.c'),
                                                os.path.join(bdir, 'carte.c'), os.path.join(bdir, 'lcd.c')], bdir)


def link_sdram(out, sources, bdir):
    """(02/12) lié en SDRAM 2 Mo à 0x81E00000 (guest/loom/loom.ld), comme les invités Felucca qui tournent sur la
    machine : en OCRAM (472 Ko sur 512), PO12 n'avait ni image ni son sur la machine (au virtuel, tout allait)."""
    import struct
    objs = []
    for src in list(sources) + [os.path.join(HERE, '..', 'sdk', 'mini_libc.c')]:
        o = os.path.join(bdir, os.path.basename(src) + '.o')
        subprocess.run(['clang'] + build.CFLAGS + ['-DPGI_GUEST_BASE=PGI_SDRAM_BASE', '-c', src, '-o', o], check=True)
        objs.append(o)
    elf = os.path.join(bdir, 'po12.elf')
    subprocess.run(['ld.lld', '-T', os.path.join(HERE, '..', 'loom', 'loom.ld'), '--gc-sections', '-e', 'pgi_header',
                    '-u', 'pgi_header', '-o', elf] + objs, check=True)
    subprocess.run(['llvm-objcopy', '-O', 'binary', '--only-section=.text', '--only-section=.data', elf, out], check=True)
    img = open(out, 'rb').read()
    magic, abi, image_end, bss_end = struct.unpack_from('<4I', img, 0)
    base, = struct.unpack_from('<I', img, 48)
    if 0 < image_end - base - len(img) < 8:
        img += bytes(image_end - base - len(img))
        open(out, 'wb').write(img)
    if magic != 0x31494750 or base != 0x81E00000 or image_end != base + len(img) or bss_end > base + 0x1FE000:
        raise SystemExit('image incohérente : %#x %#x %#x %#x' % (magic, base, image_end, bss_end))
    print('%s : %d o, mémoire totale %d o / %d (SDRAM %#x)' % (out, len(img), bss_end - base, 0x1FE000, base))


if __name__ == '__main__':
    main()
