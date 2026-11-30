#!/usr/bin/env python3
"""Fichier de bibliothèque pour l'invité Elixir (le même que fabrique la page de câblage, partie « Bibliothèque ») :
des kits LXR-02 (.SND, ou dossiers qui en contiennent) -> import.ktlb, à poser dans /Guests/ELIXIR/ sur la carte du
Play+. Format : celui des sauvegardes de bibliothèque d'Elixir (web/library.js packKitLib), place 255 = « première
place libre, pas si le nom y est déjà » (lu par guest/elixir/plat_elixir.c, elixir_import).

usage : guest/elixir/make_import.py SORTIE.ktlb FICHIER.SND|DOSSIER ..."""
import os
import re
import struct
import sys

LXR_PARAMS = 247


def snd_kits(paths):
    files = []
    for p in paths:
        if os.path.isdir(p):
            for dp, _, fs in sorted(os.walk(p)):
                files += [os.path.join(dp, f) for f in sorted(fs) if f.upper().endswith('.SND')]
        else:
            files.append(p)
    out = []
    for f in files:
        b = open(f, 'rb').read()
        if len(b) < 24 or len(b) > 8 + LXR_PARAMS + 64:
            continue
        name = ''.join(chr(c) if 32 <= c < 127 else ' ' for c in b[:8]).strip()
        m = re.match(r'^(\d+)-(.*)\.snd$', os.path.basename(f), re.I)
        if not name and m:
            name = m.group(2).rstrip('_')
        if re.match(r'^(init|initk|initkit|empty)$', name, re.I):
            continue
        out.append((name or 'Kit', b[8:8 + min(LXR_PARAMS, len(b) - 8)]))
    return out


def pack(kits):
    o = bytearray(b'KTLB' + struct.pack('<I', len(kits)))
    for name, data in kits:
        nm = (name.encode('ascii', 'replace')[:8]).ljust(8, b' ')
        o += bytes([1, 255]) + nm + struct.pack('<H', len(data)) + data
    return bytes(o)


if __name__ == '__main__':
    kits = snd_kits(sys.argv[2:])
    open(sys.argv[1], 'wb').write(pack(kits))
    print('%s : %d kits' % (sys.argv[1], len(kits)))
