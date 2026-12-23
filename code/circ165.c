/* circ165.c -- rho = alpha*Z/S for all triangle-free circulant graphs C_n(S), n0 <= n <= n1.
 *
 * C_n(S): vertices Z_n, x ~ y iff y - x in S, where S = -S is a nonempty subset of Z_n \ {0}.
 * It is triangle-free iff S contains no a, b with a + b in S (a = b allowed).  Connection sets
 * that differ by multiplication by a unit of Z_n give isomorphic graphs; only the
 * lexicographically least representative of each such orbit is evaluated (this only removes
 * repetitions).  The printed count "orbits" is the number of such orbits of nonempty connection sets;
 * it is NOT the number of isomorphism classes of circulants: distinct orbits may still give
 * isomorphic graphs, since Adam's conjecture fails in general.  Z, S and alpha are computed
 * exactly (64-bit integers) by the recursion
 * Z(P) = Z(P - v) + Z(P - N[v]), with a memo table keyed by the full vertex set P.
 * Prints, for each n, the minimum of rho and one connection set attaining it.
 * Usage: circ165 n0 n1   (n1 <= 63)
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef uint64_t u64;
static u64 adj[64]; static int n;
#define HB 22
static u64 hk[1 << HB], hz[1 << HB], hs[1 << HB]; static unsigned char hu[1 << HB]; static int ha[1 << HB];
/* returns Z, S, alpha of G[P] */
static void zs(u64 P, u64 *Z, u64 *S, int *al) {
    if (!P) { *Z = 1; *S = 0; *al = 0; return; }
    u64 h = (P * 0x9E3779B97F4A7C15ULL) >> (64 - HB);
    if (hu[h] && hk[h] == P) { *Z = hz[h]; *S = hs[h]; *al = ha[h]; return; }
    int bv = -1, bd = -1; u64 Q = P;
    while (Q) { int v = __builtin_ctzll(Q); Q &= Q - 1; int d = __builtin_popcountll(adj[v] & P); if (d > bd) { bd = d; bv = v; } }
    u64 z1, s1, z2, s2; int a1, a2;
    zs(P & ~(1ULL << bv), &z1, &s1, &a1);
    zs(P & ~(1ULL << bv) & ~adj[bv], &z2, &s2, &a2);
    *Z = z1 + z2; *S = s1 + s2 + z2; *al = a1 > a2 + 1 ? a1 : a2 + 1;
    hu[h] = 1; hk[h] = P; hz[h] = *Z; hs[h] = *S; ha[h] = *al;
}
static u64 gcdu(u64 x, u64 y) { while (y) { u64 t = x % y; x = y; y = t; } return x; }
int main(int argc, char **argv) {
    int n0 = atoi(argv[1]), n1 = atoi(argv[2]);
    u64 gA = 0, gZ = 1, gS = 0; int gn = 0; long gm = 0;
    for (n = n0; n <= n1; n++) {
        int h = n / 2; u64 bA = 0, bZ = 1, bS = 0; long bm = -1, cnt = 0;
        for (long m = 1; m < (1L << h); m++) {
            int in[64] = {0};
            for (int i = 1; i <= h; i++) if (m >> (i - 1) & 1) { in[i] = 1; in[n - i] = 1; }
            int ok = 1;
            for (int a = 1; a < n && ok; a++) if (in[a]) for (int b = a; b < n; b++) if (in[b] && in[(a + b) % n]) { ok = 0; break; }
            if (!ok) continue;
            int canon = 1;
            for (int u = 2; u < n && canon; u++) {
                int g = u, t = n; while (t) { int r = g % t; g = t; t = r; }
                if (g != 1) continue;
                long mm = 0;
                for (int i = 1; i <= h; i++) if (in[i]) { int j = (int)((long)i * u % n); if (j > h) j = n - j; mm |= 1L << (j - 1); }
                if (mm < m) canon = 0;
            }
            if (!canon) continue;
            cnt++;
            for (int v = 0; v < n; v++) { adj[v] = 0; for (int i = 1; i < n; i++) if (in[i]) adj[v] |= 1ULL << ((v + i) % n); }
            for (long i = 0; i < (1L << HB); i++) hu[i] = 0;
            u64 Z, S; int a; u64 all = (n == 64) ? ~0ULL : ((1ULL << n) - 1);
            zs(all, &Z, &S, &a);
            if (bm < 0 || (unsigned __int128)a * Z * bS < (unsigned __int128)bA * bZ * S) { bA = a; bZ = Z; bS = S; bm = m; }
        }
        u64 p = bA * bZ, q = bS, d = gcdu(p, q);
        printf("n=%d orbits=%ld min_rho=%llu/%llu (=%.6f) alpha=%llu Z=%llu S=%llu S_half={", n, cnt,
               (unsigned long long)(p / d), (unsigned long long)(q / d), (double)p / q, (unsigned long long)bA,
               (unsigned long long)bZ, (unsigned long long)bS);
        for (int i = 1, f = 0; i <= h; i++) if (bm >> (i - 1) & 1) { printf(f ? ",%d" : "%d", i); f = 1; }
        printf("}\n"); fflush(stdout);
        if (gS == 0 || (unsigned __int128)bA * bZ * gS < (unsigned __int128)gA * gZ * bS) { gA = bA; gZ = bZ; gS = bS; gn = n; gm = bm; }
    }
    u64 p = gA * gZ, q = gS, d = gcdu(p, q);
    printf("overall minimum for %d<=n<=%d: n=%d rho=%llu/%llu (=%.6f)\n", n0, n1, gn,
           (unsigned long long)(p / d), (unsigned long long)(q / d), (double)p / q);
    return 0;
}
