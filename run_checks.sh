#!/bin/bash
# Reproduces the computations of the paper and compares the output with the expected logs in logs/.
#
# Requirements: a C compiler (cc), python3 (>= 3.8, standard library only), and the source tree of
# nauty 2.9.3 (https://pallini.di.uniroma1.it/, nauty2_9_3.tar.gz; run ./configure once in it so that
# nauty.h exists).  Set NAUTY=/path/to/nauty2_9_3.
#
#   NAUTY=/path/to/nauty2_9_3 ./run_checks.sh          quick mode (about 1 minute)
#   FULL=1 NAUTY=/path/to/nauty2_9_3 ./run_checks.sh   adds the long runs (about 1.5 hours, see README.md)
#   MCKAY=/dir/with/r36_n.g6 ...                       also checks the alpha<=5 slices on McKay's lists
#   SKIP_N15=1 (with FULL=1)                           omits the 47-minute run for n = 15
#
# Everything runs as a single process at a time under nice.  Output goes to out/.
set -u
cd "$(dirname "$0")"
NICE="nice -n 15"
: "${NAUTY:?set NAUTY=/path/to/nauty2_9_3}"
mkdir -p build out
code/build_geng165.sh "$NAUTY" build/geng165 || { echo "building geng165 failed"; exit 1; }
cc -O3 -I"$NAUTY" -DMAXN=WORDSIZE -DWORDSIZE=32 -o build/ext165 code/ext165.c "$NAUTY/nauty.c" "$NAUTY/nautil.c" \
   "$NAUTY/naugraph.c" "$NAUTY/schreier.c" "$NAUTY/naurng.c" 2> build/ext165.build.log || { cat build/ext165.build.log; exit 1; }
cc -O3 -o build/circ165 code/circ165.c || exit 1
referee/src/build.sh "$NAUTY" build/referee 2> build/referee.build.log || { cat build/referee.build.log; exit 1; }

step() { local name=$1; shift; local t0=$SECONDS; echo "== $name"; "$@" > "out/$name.log" 2>&1; tail -n 3 "out/$name.log"; echo "   ($((SECONDS-t0)) s)"; }
A() { for n in "$@"; do $NICE build/geng165 -tq $n 2>&1 >/dev/null; done; }            # method A, no pruning
AK() { local k=$1; shift; for n in "$@"; do K165=$k $NICE build/geng165 -tq $n 2>&1 >/dev/null; done; }

step witnesses        $NICE python3 code/verify_witness.py witnesses.txt
step tamper           $NICE python3 code/verify_witness.py --tamper witnesses.txt
step methodA_n1-12    A 1 2 3 4 5 6 7 8 9 10 11 12
step methodA_n13      A 13
step methodA_n13_K5   AK 5 13
step methodB_n12      $NICE build/ext165 12 99
step circulants_5-48  $NICE build/circ165 5 48
# the referee's independent programs (referee/src); their CPU times go to stderr and are discarded
W6=(); while IFS= read -r x; do W6+=("$x"); done < <(grep '^graph6' witnesses.txt | awk '{print $2}')
RB() { $NICE python3 referee/src/brute.py g6 "${W6[@]}" && $NICE python3 referee/src/brute.py circ 13 1,5 &&
       $NICE python3 referee/src/brute.py circ 35 4,6,7,9; }
step referee_brute    RB
step referee_all_n1-13 bash -c 'for n in 1 2 3 4 5 6 7 8 9 10 11 12 13; do nice -n 15 build/referee/geng_eval -tq $n 2>/dev/null; done'
step referee_thm6_all_n1-9 bash -c 'for n in 1 2 3 4 5 6 7 8 9; do ALLZS=1 nice -n 15 build/referee/geng_eval -q $n 2>/dev/null; done'
step referee_circ_5-48 $NICE build/referee/circ 5 48
if [ -n "${MCKAY:-}" ]; then
  step referee_mckay  bash -c 'for n in 13 14 15 16 17; do nice -n 15 build/referee/evalg6 < "$MCKAY/r36_$n.g6"; done'
  step mckay_16-17    $NICE python3 code/mckay_slices.py 5 "$MCKAY/r36_16.g6" "$MCKAY/r36_17.g6"
fi
if [ "${FULL:-0}" = 1 ]; then
  step methodA_slices_K5    AK 5 14 15 16 17 18
  step methodA_n14_K6       AK 6 14
  step methodA_K6_n1-13     AK 6 1 2 3 4 5 6 7 8 9 10 11 12 13     # level counts to compare with methodB_n14_K6
  step methodB_n14_K6       $NICE build/ext165 14 6
  step methodB_n15_K5       $NICE build/ext165 15 5
  step check289_n1-14       bash -c 'for n in 1 2 3 4 5 6 7 8 9 10 11 12 13 14; do CHECK289=1 nice -n 15 build/geng165 -tq $n 2>&1 >/dev/null; done'   # about 17 minutes
  step referee_all_n14      bash -c 'nice -n 15 build/referee/geng_eval -tq 14 2>/dev/null'   # 8-13 minutes
  if [ "${SKIP_N15:-0}" != 1 ]; then step methodA_n15_K6 AK 6 15; fi   # about 47 minutes
  if [ -n "${MCKAY:-}" ]; then
    step mckay_13-15        $NICE python3 code/mckay_slices.py 5 "$MCKAY/r36_13.g6" "$MCKAY/r36_14.g6" "$MCKAY/r36_15.g6"
  fi
fi
step compare_referee  $NICE python3 code/compare_referee.py out
echo "== comparison with the expected logs in logs/"
st=0
if grep -q "^all comparisons agree" out/compare_referee.log; then echo "   referee vs ours: all comparisons agree"; else echo "   referee vs ours: FAILED (see out/compare_referee.log)"; st=1; fi
for f in out/*.log; do b=$(basename "$f"); if [ -f "logs/$b" ]; then
  if diff -q "$f" "logs/$b" >/dev/null; then echo "   $b: identical"; else echo "   $b: DIFFERS"; st=1; fi; fi; done
exit $st
