#!/bin/sh
# Le banc de captures de FM-1 SID sur PC (harness.c) : son module fm1-dock sur notre hôte (../hbhost.h), gcc / g++.
# Il faut d'abord guest/felucca_build.py fm1sid (dépôts clonés dans ~/src, en-têtes et paquet dans build/pp).
#   sh guest/fm1sid/captures/build_harness.sh  ->  ~/src/fm1-sid/build/pp/harness ; puis python3 run.py
set -e
G=$(cd "$(dirname "$0")/.." && pwd); R=~/src/fm1-sid; O=$R/build/pp; D=~/src/fm1-dock
I="-I$R/dock -I$R/firmware -I$R/src -I$R/player -I$R/ext/chips -I$O -I$D/modules/lib -I$D/firmware/dock -I$G"
mkdir -p "$O/n"
gcc -O1 -w -fno-builtin -DSID_COMB_CONST $I -c "$G/captures/harness.c" -o "$O/n/h.o"
for f in src/sid.c src/sidsynth.c player/psid.c player/gt2.c player/gt2edit.c build/pp/pack.c; do
    gcc -O1 -w -DSID_COMB_CONST $I -c "$R/$f" -o "$O/n/$(basename "$f" .c).o"
done
for f in "$R"/ext/resid-0.16/*.cc "$R/dock/resid_glue.cc"; do
    g++ -O1 -w -fno-exceptions -fno-rtti -c "$f" -o "$O/n/cc_$(basename "$f" .cc).o"
done
g++ -o "$O/harness" "$O"/n/*.o -lm
echo "$O/harness"
