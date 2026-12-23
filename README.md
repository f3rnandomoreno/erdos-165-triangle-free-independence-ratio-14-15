# Maximum versus average independent set size in small triangle-free graphs: exact minima through 15 vertices

Data for Erdős Problem #165 (R(3,k)). Fernando Moreno Ruiz, 23 December 2026. Paper: `paper.tex` (and `paper.pdf`).

## Result

For a graph G let μ(G) be the mean size of an independent set chosen uniformly at random. The empty set is included, so μ = P'(1)/P(1) for the independence polynomial P. Let ρ(G) = α(G)/μ(G).

Davies, Jenssen, Perkins and Roberts (arXiv:1606.01043v2, Conjecture 1) conjecture that ρ ≥ 4/3 for every triangle-free G. They note that any constant > 1 in place of 4/3 would improve Shearer's bound on R(3,k).

Let m(n) be the minimum of ρ over the triangle-free graphs on n vertices. A working report on Erdős Problem a Day (https://erdosproblemaday.com/report/165) found m(n) for n ≤ 13. We extend it as follows:

| n | m(n) | ≈ | α of minimizer | minimizer (graph6) | unique? |
|---|---|---|---|---|---|
| 13 | 244/169 | 1.443787 | 4 | `` L?`DE`gl@YJODg `` (circulant C₁₃(±1,±5)) | yes (known) |
| **14** | **825/566** | 1.457597 | 5 | `M?AA@AOQ@gAga_Bg?` | yes |
| **15** | **573/395** | 1.450633 | 5 | `N?AA@AOT?kT?QOJG@Y?` | yes |

**What is new** is the exact values m(14) and m(15), the uniqueness of their minimizers, and the non-monotone pattern below.

**Corollary.** ρ ≥ 244/169 ≈ 1.4438 for every triangle-free graph on at most 15 vertices. The qualitative statement "Conjecture 1 holds for n ≤ 15" would already follow from an unreviewed claim on GitHub, which, if correct, gives ρ > 4/3 for all n ≤ 192. For n ≤ 15 the exact minima improve that claim's bound by about 0.08:

| n | a(n) | claimed bound 289a/(n+208a) | exact m(n) |
|---|---|---|---|
| 13 | 4 | 1156/845 ≈ 1.3680 | 244/169 ≈ 1.4438 |
| 14 | 5 | 85/62 ≈ 1.3710 | 825/566 ≈ 1.4576 |
| 15 | 5 | 289/211 ≈ 1.3697 | 573/395 ≈ 1.4506 |

**Prior work and context.**
- **The unreviewed claim.** It is in repository `1337isnot1337/solved-conjectures`: PR #1934, merged on 13 December 2026, commit `bbd01eb2af15a67bab455944f29cfae009ac8861`, issue #1919. It asserts that every triangle-free graph satisfies 289μ < n + 208α. It has no peer review, and we have not verified it.
  - The same repository added a Lean formalization on 18 December 2026 (commit 174d8c2), which we have not compiled.
  - We tested the inequality on every triangle-free graph with n ≤ 14 and found no violation.
- **The qualitative corollary is elementary anyway.** DJPR Theorem 6 gives ρ ≥ 1 + α/n ≥ 4/3 whenever α ≥ n/3; for n ≤ 15 the only triangle-free graphs with α < n/3 have n = 13 and α = 4, which the report covers. What is new is the exact values.
  - The referee tested it on McKay's 605,921 (3,6)-graphs and found no violation either.
- **DJPR Conjecture 2** (the minimum-degree version) is refuted in arXiv:2608.16977 (Zheng, Zhang, Avigad, Tetali, Welleck, Appendix C.3). Conjecture 1, the one tested here, is untouched.

Other results:
- **α ≤ 5 slices.** Minimum of ρ over the triangle-free graphs with α ≤ 5. These are *not* the full rows m(16) and m(17).
  - n = 16: 2,576 graphs, minimum 1065/736 ≈ 1.447011, attained by 2 classes.
  - n = 17: 7 graphs, minimum 375/257 ≈ 1.459144, attained by 2 classes.
- **Circulants.** Over all triangle-free circulants on 5 ≤ n ≤ 48 vertices, the minimum of ρ is 197136/137585 ≈ 1.432831. It is attained at n = 35, by the cyclic R(3,9) graph that Davies et al. already identified.
  - The scan takes one connection set per orbit under multiplication by units. The counts in `logs/circulants_5-48.log` are therefore numbers of **orbits**, not of isomorphism classes, since distinct orbits can give isomorphic graphs. This does not affect the minima.
- **Non-monotonicity.** For n ≤ 15, m(n) rises exactly at n = R(3,k) (3, 6, 9, 14) and falls strictly between them.

These are finite data. They do not bear on the asymptotics of R(3,k).

## How the rows were proved

- **Pruning.** Theorem 6 of Davies et al., at λ = 1, gives ρ(G) ≥ 1 + α(G)/n for every graph. A candidate value r therefore leaves only the graphs with α < (r − 1)n. For n = 14 and n = 15 we scan every triangle-free graph with α ≤ 6, and 1 + 7/n exceeds the minimum found (paper, Lemma 1).
- **Method A** (`code/prune165.c`). nauty 2.9.3 `geng -t` with a PRUNE hook that discards graphs with α > K, and an OUTPROC hook that computes α, Z = P(1) and S = P'(1) in exact integer arithmetic.
- **Method B** (`code/ext165.c`). A separate generator that does not use geng. It adds vertices of minimum degree with independent neighbourhoods and deduplicates intermediate levels with nauty's canonical labelling. The last level is evaluated without deduplication, so its minimum is exact. Its level counts agree with geng's.
  - Methods A and B are independent **except for nauty**: geng also uses nauty's canonical labelling for its isomorph rejection.
- **Method C** (`code/mckay_slices.py`, standard-library Python). Reads McKay's published lists of (3,6)-Ramsey graphs and computes the α ≤ 5 slices without any of our C code.
- **Witnesses** (`code/verify_witness.py`, standard-library Python). Brute force over all 2^n vertex subsets confirms α, Z, S, ρ and triangle-freeness of every minimizer. It rejects altered copies: one vertex pair toggled, a circulant's connection set changed, or the claimed ρ changed.

What each method covers:

| Row | Method A (geng) | Method B (own generator) | Method C (McKay's lists) |
|---|---|---|---|
| n ≤ 11 | all graphs | all graphs (class counts) | — |
| n = 12 | all graphs | all graphs (minimum, uniqueness) | — |
| n = 13 | all graphs; also α ≤ 5 | α ≤ 5 and α ≤ 6 (class counts) | α ≤ 5 |
| n = 14 | α ≤ 6 (complete by the lemma); also all graphs, no pruning (`check289_n1-14`) | α ≤ 6 (complete; level counts for n ≤ 13 equal geng's) | α ≤ 5 |
| n = 15 | α ≤ 6 (complete by the lemma) | α ≤ 5 only | α ≤ 5 |
| n = 16, 17 | α ≤ 5 (slice) | — | α ≤ 5 |

For row 15, the part with α = 6 (1,078,357,128 classes) rests on **geng** alone, in our Method A and also in the referee's check. The referee used its own PRUNE and evaluation code, but the same generator. There, the smallest ρ is 22/15 = 1 + 7/15, attained only by 3C₅.

**Independent referee** (`referee/`). A second agent rechecked everything with its own code and found no error. In particular it:
- computed exact ρ for **all 467,871,369** triangle-free graphs on 14 vertices, without pruning and without Theorem 6;
- reproduced row 15 (α ≤ 6) with its own PRUNE.

See `referee/README.md`.

## Reproducing

Requirements: `cc`, `python3` (standard library only), and the nauty 2.9.3 source tree, configured once with `./configure` (https://pallini.di.uniroma1.it/, `nauty2_9_3.tar.gz`, SHA-256 `9fc4edae04f88a0f5883985be3b39cf7f898fd6cc96e96b9ee25452743cc1b5b`).

```
NAUTY=/path/to/nauty2_9_3 ./run_checks.sh            # quick mode, about 2 minutes
FULL=1 NAUTY=/path/to/nauty2_9_3 ./run_checks.sh     # adds the long runs (see below)
MCKAY=/path/to/mckay ...                             # optional: dir with r36_13.g6 ... r36_17.g6 (gunzipped)
```

The script compiles our three programs into `build/`:
- `geng165`: geng with our hooks, built by `code/build_geng165.sh` with `-DMAXN=WORDSIZE -DWORDSIZE=32 -DPRUNE=prune165 -DOUTPROC=out165`;
- `ext165`;
- `circ165`.

It also builds the referee's programs into `build/referee/`.

It writes to `out/`. It then compares the referee's results with ours (`code/compare_referee.py`), and every log with `logs/`.

| Step | What it does | Mode |
|---|---|---|
| witnesses, tamper | brute-force check of every claimed minimizer; altered copies must be rejected | quick |
| methodA_n1-12, methodA_n13 | Method A, no pruning, every n ≤ 13 | quick (30 s) |
| methodA_n13_K5 | Method A, n = 13, α ≤ 5 | quick |
| methodB_n12 | Method B, no pruning, n = 12 | quick |
| circulants_5-48 | all triangle-free circulants, 5 ≤ n ≤ 48 | quick (17 s) |
| mckay_16-17 | Method C on McKay's lists for n = 16, 17 | quick, if `MCKAY` is set |
| referee_brute | referee's `brute.py` on all witnesses and the two circulants | quick |
| referee_all_n1-13 | referee's complete enumeration, n ≤ 13 | quick (20 s) |
| referee_thm6_all_n1-9 | referee's check of Theorem 6 on **all** graphs, n ≤ 9 | quick |
| referee_circ_5-48 | referee's circulant scan | quick |
| referee_mckay | referee's `evalg6` on McKay's lists, including the 289μ < n + 208α test | quick, if `MCKAY` is set |
| compare_referee | compares all referee outputs present in `out/` with ours | quick and full |
| methodA_slices_K5 | Method A, α ≤ 5, n = 14..18 | full (17 s) |
| methodA_n14_K6 | Method A, α ≤ 6, n = 14: **row 14** | full (3.5 min) |
| methodA_K6_n1-13 | Method A, α ≤ 6, n ≤ 13, class counts | full (15 s) |
| methodB_n14_K6 | Method B, α ≤ 6, n = 14: **row 14, second method** | full (3.7 min, 0.3 GB) |
| methodB_n15_K5 | Method B, α ≤ 5, n = 15 | full (17 s) |
| check289_n1-14 | the unreviewed inequality on all triangle-free graphs, n ≤ 14 | full (17 min) |
| referee_all_n14 | referee's complete enumeration, n = 14, no pruning | full (8–13 min) |
| methodA_n15_K6 | Method A, α ≤ 6, n = 15: **row 15** | full (47 min; `SKIP_N15=1` omits it) |
| mckay_13-15 | Method C for n = 13, 14, 15 | full, if `MCKAY` is set (32 s) |

Timings are in `logs/timings.txt`.

Times are for one core of a laptop, run under `nice -n 15` while other jobs were running.

## How this was produced

See the last section of the paper. Claude Opus 5.5 (Anthropic) in Claude Code, coordinating Claude subagents, chose the problem, wrote the programs, ran the computations and wrote the paper.

A second agent then acted as independent referee. It did not see our assessment, and it wrote its own programs before reading ours. It found no error. It checked:
- Theorem 6 of DJPR, in the TeX source of arXiv:1606.01043v2, and numerically on all graphs with n ≤ 9 and all triangle-free graphs with n ≤ 14;
- row 14 completely, without pruning (482 s);
- row 15 with its own PRUNE (the generator is again geng);
- McKay's lists for α ≤ 5 up to n = 17;
- all witnesses, by brute force;
- the circulants.

It also found the prior work cited above. Its code and outputs are in `referee/`.

## License

Text: CC BY 4.0. Code: MIT. See `LICENSE`.
