#!/bin/bash
# Builds geng165 = nauty's geng with the hooks of prune165.c.
# Usage: code/build_geng165.sh /path/to/nauty2_9_3 build/geng165
# nauty 2.9.3: https://pallini.di.uniroma1.it/  (file nauty2_9_3.tar.gz,
# SHA-256 9fc4edae04f88a0f5883985be3b39cf7f898fd6cc96e96b9ee25452743cc1b5b).
# Only the C sources are used; no ./configure is needed on a 64-bit system (default WORDSIZE 64 is not used:
# we compile with WORDSIZE=32 and MAXN=WORDSIZE, which suffices for n <= 32).
set -e
N=$1; OUT=$2; HERE=$(cd "$(dirname "$0")" && pwd)
[ -f "$N/nauty.h" ] || { echo "nauty source not found in $N (run its ./configure once if nauty.h is missing)"; exit 1; }
cc -O3 -I"$N" -DMAXN=WORDSIZE -DWORDSIZE=32 -DPRUNE=prune165 -DOUTPROC=out165 -o "$OUT" \
   "$N/geng.c" "$HERE/prune165.c" "$N/gtools.c" "$N/nauty.c" "$N/nautil.c" "$N/naugraph.c" \
   "$N/schreier.c" "$N/naurng.c" 2> "$OUT.build.log" || { cat "$OUT.build.log"; exit 1; }
