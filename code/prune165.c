/* prune165.c -- PRUNE and OUTPROC hooks for nauty's geng (Erdos problem #165 data).
 *
 * Compiled into geng (see code/build_geng165.sh).  Run as   K165=K geng165 -tq n
 * geng -t generates one representative of every isomorphism class of triangle-free
 * graphs on n vertices.  The PRUNE hook rejects every intermediate graph whose
 * independence number exceeds K; since alpha cannot increase under vertex deletion,
 * this outputs exactly the triangle-free graphs on n vertices with alpha <= K.
 * (If K165 is unset, K = 99: no pruning.)
 *
 * For every output graph G the OUTPROC hook computes, in exact integer arithmetic,
 *   alpha = alpha(G),  Z = number of independent sets (including the empty set),
 *   S = sum of their sizes,  so that  mu = S/Z  and  rho = alpha*Z/S,
 * and keeps the minimum of rho (compared exactly via 128-bit cross-multiplication),
 * the number of classes attaining it, and the minimum of rho for each value of alpha.
 * At exit it prints one summary line per n to stderr.
 *
 * If the environment variable CHECK289=1 is set, it also tests on every output graph the inequality
 * 289*mu < n + 208*alpha (i.e. 289*S < (n + 208*alpha)*Z), claimed without peer review in the GitHub
 * repository 1337isnot1337/solved-conjectures (PR #1934), and prints the number of graphs violating it.
 */
#include "gtools.h"
#include <stdlib.h>
#include <string.h>

static int K = 99;
static long long cnt = 0, cnt_alpha[64];
static long long bA = 0, bZ = 1, bS = 0, mult = 0;        /* global minimum */
static long long aZ[64], aS[64], amult[64];                /* minimum per alpha */
static char bg6[256];
static int nn = 0, check289 = 0;
static long long viol289 = 0;

static int alpha_set(graph *g, setword P) {            /* independence number of G[P] */
    if (!P) return 0;
    int v = FIRSTBITNZ(P); setword Q = P & ~bit[v];
    if (!(g[v] & Q)) return 1 + alpha_set(g, Q);           /* v isolated in P */
    int a = 1 + alpha_set(g, Q & ~g[v]), b = alpha_set(g, Q);
    return a > b ? a : b;
}
static int alpha_le(graph *g, setword P, int k) {       /* is alpha(G[P]) <= k ? */
    if (k < 0) return 0;
    if (POPCOUNT(P) <= k) return 1;
    int v = FIRSTBITNZ(P); setword Q = P & ~bit[v];
    if (!alpha_le(g, Q & ~g[v], k - 1)) return 0;
    return alpha_le(g, Q, k);
}
/* geng calls this for every intermediate graph on n vertices (vertex n-1 is the newest);
   its parent G-(n-1) already has alpha <= K, so an independent (K+1)-set must contain n-1. */
int prune165(graph *g, int n, int maxn) {
    if (n <= K) return 0;
    int v = n - 1; setword all = 0;
    for (int i = 0; i < v; i++) all |= bit[i];
    return !alpha_le(g, all & ~g[v], K - 1);
}
static void zs(graph *g, setword P, long long *Z, long long *S) {
    /* Z(P) = #independent subsets of P (incl. empty), S(P) = total size; recursion on v:
       sets avoiding v, plus sets containing v (= v + independent subset of P \ N[v]). */
    if (!P) { *Z = 1; *S = 0; return; }
    int v = FIRSTBITNZ(P); setword Q = P & ~bit[v];
    long long z1, s1, z2, s2;
    zs(g, Q, &z1, &s1); zs(g, Q & ~g[v], &z2, &s2);
    *Z = z1 + z2; *S = s1 + s2 + z2;
}
static int less(long long a1, long long z1, long long s1, long long a2, long long z2, long long s2) {
    return (__int128)a1 * z1 * s2 < (__int128)a2 * z2 * s1;   /* a1 z1/s1 < a2 z2/s2 */
}
void out165(FILE *f, graph *g, int n) {
    setword all = 0; for (int i = 0; i < n; i++) all |= bit[i];
    long long Z, S; zs(g, all, &Z, &S);
    int a = alpha_set(g, all);
    nn = n; cnt++; cnt_alpha[a]++;
    if (check289 && !((__int128)289 * S < (__int128)(n + 208 * a) * Z)) viol289++;
    if (bS == 0 || less(a, Z, S, bA, bZ, bS)) {
        bA = a; bZ = Z; bS = S; mult = 1;
        char *s = ntog6(g, 1, n); strncpy(bg6, s, 255); bg6[strcspn(bg6, "\n")] = 0;
    } else if (!less(bA, bZ, bS, a, Z, S)) mult++;
    if (aS[a] == 0 || less(a, Z, S, a, aZ[a], aS[a])) { aZ[a] = Z; aS[a] = S; amult[a] = 1; }
    else if (!less(a, aZ[a], aS[a], a, Z, S)) amult[a]++;
}
static long long gcdll(long long x, long long y) { while (y) { long long t = x % y; x = y; y = t; } return x; }
static void summary(void) {
    if (cnt == 0) { fprintf(stderr, "K=%d classes=0 (no graph was output)\n", K); return; }
    long long p = bA * bZ, q = bS, d = gcdll(p, q);
    fprintf(stderr, "n=%d K=%d classes=%lld min_rho=%lld/%lld (=%.10f) alpha=%d Z=%lld S=%lld classes_attaining=%lld witness=%s\n",
            nn, K, cnt, p / d, q / d, (double)p / q, (int)bA, bZ, bS, mult, bg6);
    if (check289) fprintf(stderr, "   check289: graphs=%lld violations of 289*mu < n+208*alpha: %lld\n", cnt, viol289);
    for (int a = 0; a < 64; a++) if (cnt_alpha[a]) {
        long long pp = a * aZ[a], qq = aS[a], dd = gcdll(pp, qq);
        fprintf(stderr, "   alpha=%d classes=%lld min_rho=%lld/%lld (=%.10f) attained_by=%lld\n",
                a, cnt_alpha[a], pp / dd, qq / dd, (double)pp / qq, amult[a]);
    }
}
__attribute__((constructor)) static void init165(void) {
    char *e = getenv("K165"); if (e) K = atoi(e);
    char *c = getenv("CHECK289"); if (c) check289 = atoi(c);
    atexit(summary);
}
