#!/bin/sh
# L'émulateur de ChoralRoot (tools/emu, prévu pour macOS) compilé pour Linux, sans fenêtre : pour les captures d'écran
# de la page de câblage (scenarios.py, run.py). Code à nous : linemu/ (os/lock.h = un mutex pthread, MIDI vide).
# Il faut libsdl2-dev et Pillow ; le dépôt dans ~/src/ChoralRootFM1 (guest/felucca_build.py choralroot le clone et
# génère build/gen).   sh guest/choralroot/captures/build_emu.sh  ->  ~/src/choral/linemu/emu
set -e
H=$(cd "$(dirname "$0")" && pwd); R=~/src/ChoralRootFM1; O=~/src/choral/linemu
mkdir -p "$O"; cd "$R"
VER=$(sed -n 's/^#define FELUCCA_VERSION "\(.*\)".*/\1/p' firmware/src/choralroot.c | head -1)
gcc -O2 -w -I"$H/linemu" -Ibuild/gen -Ifirmware/src "-DFELUCCA_VERSION=\"$VER\"" -c tools/emu/emu_fw.c -o "$O/emu_fw.o"
for f in emu keymap emu_img; do gcc -O2 -w $(sdl2-config --cflags) -c tools/emu/$f.c -o "$O/$f.o"; done
gcc -c "$H/linemu/emu_midi_stub.c" -o "$O/emu_midi.o"
gcc -o "$O/emu" "$O/emu.o" "$O/keymap.o" "$O/emu_img.o" "$O/emu_midi.o" "$O/emu_fw.o" $(sdl2-config --libs) -lz -lm -lpthread
echo "$O/emu"
