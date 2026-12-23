#!/bin/sh
# Builds the referee's programs.  Usage: referee/src/build.sh /path/to/nauty2_9_3 OUTDIR
#   geng_eval  = geng + referee OUTPROC/SUMMARY (no pruning; env AK=K evaluates only alpha <= K, ALLZS=1 evaluates all)
#   geng_prune = geng + referee PRUNE (full alpha recomputed at every node) + OUTPROC/SUMMARY
#   evalg6, extone, circ: stand-alone programs (no nauty)
set -e
N=$1; B=$2; S=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$B"
cc -O3 -DMAXN=WORDSIZE -DWORDSIZE=32 -I"$N" -I"$S" -DOUTPROC=arbout -DSUMMARY=arbsum -o "$B/geng_eval" \
   "$N/geng.c" "$S/arbhook.c" "$N/gtools.c" "$N/nauty.c" "$N/nautil.c" "$N/naugraph.c" "$N/schreier.c" "$N/naurng.c"
cc -O3 -DMAXN=WORDSIZE -DWORDSIZE=32 -I"$N" -I"$S" -DARB_PRUNE -DPRUNE=arbprune -DOUTPROC=arbout -DSUMMARY=arbsum \
   -o "$B/geng_prune" \
   "$N/geng.c" "$S/arbhook.c" "$N/gtools.c" "$N/nauty.c" "$N/nautil.c" "$N/naugraph.c" "$N/schreier.c" "$N/naurng.c"
cc -O3 -I"$S" -o "$B/evalg6" "$S/evalg6.c"
cc -O3 -I"$S" -o "$B/extone" "$S/extone.c"
cc -O3 -o "$B/circ" "$S/circ.c"
