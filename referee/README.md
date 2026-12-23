# Independent referee check

A second agent acted as referee. It had no access to our opinion of the result, and it wrote the programs in `src/` before reading ours (`code/prune165.c`, `code/ext165.c`). Its report found no error. This folder contains its code and its original outputs.

## Programs (`src/`)

| File | What it does |
|---|---|
| `core.h` | Exact α, Z = P(1), S = P'(1) by branching on a vertex of maximum degree. Records the minimum of ρ for each α and counts violations of DJPR Theorem 6 (ρ ≥ 1 + α/n). |
| `arbhook.c` | OUTPROC/SUMMARY hooks for nauty's `geng`, and an optional PRUNE hook (`-DARB_PRUNE`) that recomputes α of the whole graph at every node and rejects α > K. `ALLZS=1` evaluates every graph (used for the Theorem 6 check on all graphs). |
| `evalg6.c` | Reads graph6 lines (e.g. McKay's lists). Checks triangle-freeness, computes ρ, and tests the unreviewed inequality 289μ < n + 208α. |
| `extone.c` | Every one-vertex extension of a list of parents, without isomorph rejection (a geng-free probe). |
| `brute.py` | Brute force over all 2^n vertex subsets for a graph6 string (n ≤ 20), or memoised recursion for a circulant. Standard library only. |
| `circ.c` | All triangle-free circulants, one connection set per orbit under multiplication by units (the empty set included), with exact ρ. |
| `build.sh` | `build.sh /path/to/nauty2_9_3 OUTDIR` builds `geng_eval`, `geng_prune`, `evalg6`, `extone` and `circ`. |

The only change from the referee's own files concerns output and building:
- in `arbhook.c`, the summary now prints the CPU time to stderr and the statistics to stdout, so that stdout is reproducible;
- `build.sh` takes the nauty directory and output directory as arguments instead of local paths.

## What the referee did (outputs in `out/`, as produced, with CPU times)

- **Theorem 6 of DJPR.**
  - Checked in the TeX source of arXiv:1606.01043v2, and the proof (Moon–Moser, downward induction) reread.
  - Checked numerically, with no violation:
    - on all graphs with n ≤ 9, triangle-free or not (274,668 classes at n = 9);
    - on all triangle-free graphs with n ≤ 14;
    - on McKay's lists.
- **n ≤ 13.** Complete enumeration with ρ for every graph (`all_n1-12.txt`, `all_n13.txt`). It reproduces the class counts, the minima, the uniqueness and the minimizer polynomials of the EPD report and of our table.
- **n = 14, complete and without pruning or Theorem 6** (`all_n14.txt`, 482 s).
  - Exact ρ for all 467,871,369 triangle-free classes.
  - m(14) = 825/566, attained by a single class with α = 5.
  - Its own PRUNE with K = 6 (`prune_n14_K6.txt`) gives the same counts per α.
- **n = 15 with α ≤ 6** (`prune_n15_K6_part0..4.txt`). The referee's own PRUNE, with the run split into five `res/mod` parts of 496–674 s each.
  - It gives 1,078,421,860 classes: 64,732 with α = 5 and 1,078,357,128 with α = 6.
  - The minimum is 573/395, attained by a single class (α = 5).
  - The minimum for α = 6 is 22/15, attained only by 3C₅.
  - The generator is again `geng`: the part α = 6 of row 15 rests on `geng` in both our computation and the referee's.
- **McKay's lists of (3,6)-graphs, n = 13..17** (605,921 graphs, `mckay.txt`).
  - The minima of ρ for α ≤ 5 are the same as ours.
  - There is no violation of the unreviewed inequality 289μ < n + 208α.
  - With `labelg`, the McKay minimizers for n = 13, 14, 15 are isomorphic to our witnesses.
- **geng-free probe for n = 15** (`extone_from_mckay14.txt`). All 84,356,801 one-vertex extensions of McKay's 263,520 graphs on 14 vertices.
  - For α = 5 the minimum is again 573/395.
  - The α = 6 graphs reached this way (only those with a vertex lying in every maximum independent set) have minimum 1980/1297.
- **Witnesses.** `brute.py` checked all 17 graph6 witnesses of `witnesses.txt` and the circulants C₁₃(1,5) and C₃₅(4,6,7,9) (`brute_witnesses.txt`, `brute_circ.txt`).
- **Circulants.** For 5 ≤ n ≤ 48 the minima agree n by n with ours (`circ_5-30.txt`, `circ_31-48.txt`). The orbit counts are ours plus one, because the referee includes the empty connection set.
- **Prior work.** The referee searched arXiv, the web and the OEIS, and found:
  - arXiv:2608.16977 (refutes DJPR Conjecture 2, not Conjecture 1);
  - the unreviewed GitHub claim 289μ < n + 208α.
  - It found no earlier computation of m(14) or m(15).

## What `run_checks.sh` re-runs from here

Every run is followed by `code/compare_referee.py`, which compares the referee's results with ours.

Quick mode:
- `brute.py` on all witnesses;
- the complete enumeration for n ≤ 13;
- the Theorem 6 check on all graphs with n ≤ 9;
- the circulant scan;
- with `MCKAY=dir`, `evalg6` on McKay's lists.

`FULL=1` adds the complete enumeration for n = 14 (about 8 min). The five n = 15 parts, about 48 min in total, are not re-run: their outputs are in `out/`.
