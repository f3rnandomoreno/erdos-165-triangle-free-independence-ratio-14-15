/* ext165.c -- independent check of min rho over triangle-free graphs with alpha <= K on T vertices.
 *
 * Does NOT use geng.  It uses only nauty's canonical labelling (densenauty) to remove isomorphic
 * copies at the intermediate levels n < T.
 *
 *   level 1 = {K_1};  level n+1 is obtained from level n by adding a new vertex v whose
 *   neighbourhood N is an independent set of the parent H (so G = H + v is triangle-free),
 *   keeping G only if alpha(G) <= K and v has minimum degree in G.
 *
 * Completeness: let G be triangle-free on n+1 vertices with alpha(G) <= K and let v be a vertex of
 * minimum degree.  Then H = G - v is triangle-free with alpha(H) <= K, so (induction) a copy of H is
 * in level n, and the corresponding extension of that copy is isomorphic to G and passes the filter.
 * Hence level n+1 contains every isomorphism class (levels n < T are deduplicated exactly, by the
 * canonical form of nauty; keys store the full canonical adjacency matrix, so no hashing collision
 * can lose a graph).  The last level T is NOT deduplicated: every extension is evaluated, so the
 * minimum of rho over level T is exact (a class may be evaluated several times).
 *
 * rho(G) = alpha(G) * Z(G) / S(G), with Z = number of independent sets (incl. empty) and S = sum of
 * their sizes.  For a parent H with vertex set V and an independent set N:
 *   Z(G) = Z(V) + Z(V \ N),  S(G) = S(V) + S(V \ N) + Z(V \ N),  alpha(G) = max(alpha(V), 1+alpha(V \ N)),
 * where Z(U), S(U), alpha(U) refer to H[U] and are tabulated for all U by a subset recursion.
 *
 * Usage: ext165 T K      (T <= 15)
 */
#include "nauty.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

typedef struct { uint64_t a, b; } key_t2;            /* packed upper triangle, <= 105 bits */
static int T, K;

static key_t2 pack(const uint16_t *adj, int n) {
    key_t2 k = {0, 0}; int p = 0;
    for (int j = 1; j < n; j++) for (int i = 0; i < j; i++, p++)
        if (adj[j] >> i & 1) { if (p < 64) k.a |= 1ULL << p; else k.b |= 1ULL << (p - 64); }
    return k;
}
static void unpack(key_t2 k, uint16_t *adj, int n) {
    int p = 0; memset(adj, 0, sizeof(uint16_t) * 16);
    for (int j = 1; j < n; j++) for (int i = 0; i < j; i++, p++) {
        int e = p < 64 ? (k.a >> p & 1) : (k.b >> (p - 64) & 1);
        if (e) { adj[i] |= 1 << j; adj[j] |= 1 << i; }
    }
}
/* hash set of keys (open addressing); the all-zero key is the empty graph, stored via flag */
typedef struct { key_t2 *t; uint8_t *used; size_t cap, cnt; } set_t;
static void set_init(set_t *s, size_t cap) { s->cap = cap; s->cnt = 0; s->t = calloc(cap, sizeof(key_t2)); s->used = calloc(cap, 1);
    if (!s->t || !s->used) { fprintf(stderr, "out of memory\n"); exit(1); } }
static void set_free(set_t *s) { free(s->t); free(s->used); }
static void set_add(set_t *s, key_t2 k) {
    uint64_t h = (k.a * 0x9E3779B97F4A7C15ULL) ^ (k.b * 0xC2B2AE3D27D4EB4FULL); h ^= h >> 29;
    size_t i = h & (s->cap - 1);
    while (s->used[i]) { if (s->t[i].a == k.a && s->t[i].b == k.b) return; i = (i + 1) & (s->cap - 1); }
    s->used[i] = 1; s->t[i] = k; s->cnt++;
    if (s->cnt * 10 > s->cap * 7) {                       /* grow and rehash */
        set_t big; set_init(&big, s->cap * 2);
        for (size_t j = 0; j < s->cap; j++) if (s->used[j]) set_add(&big, s->t[j]);
        set_free(s); *s = big;
    }
}
static key_t2 canon(const uint16_t *adj, int n) {
    graph g[MAXN], cg[MAXN]; int lab[MAXN], ptn[MAXN], orb[MAXN];
    static DEFAULTOPTIONS_GRAPH(opt); statsblk st; opt.getcanon = TRUE;
    EMPTYGRAPH(g, 1, n);
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (adj[i] >> j & 1) ADDONEEDGE(g, i, j, 1);
    densenauty(g, lab, ptn, orb, &opt, &st, 1, n, cg);
    uint16_t a2[16] = {0};
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (ISELEMENT(GRAPHROW(cg, i, 1), j)) a2[i] |= 1 << j;
    return pack(a2, n);
}
static void g6(const uint16_t *adj, int n, char *out) {
    int p = 0, x = 0, c = 0; out[c++] = 63 + n;
    for (int j = 1; j < n; j++) for (int i = 0; i < j; i++) {
        x = (x << 1) | (adj[i] >> j & 1); if (++p == 6) { out[c++] = 63 + x; p = 0; x = 0; }
    }
    if (p) out[c++] = 63 + (x << (6 - p)); out[c] = 0;
}
static int lessr(uint64_t a1, uint64_t z1, uint64_t s1, uint64_t a2, uint64_t z2, uint64_t s2) {
    return (unsigned __int128)a1 * z1 * s2 < (unsigned __int128)a2 * z2 * s1;
}
static uint64_t gcdu(uint64_t x, uint64_t y) { while (y) { uint64_t t = x % y; x = y; y = t; } return x; }

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: ext165 T K\n"); return 1; }
    T = atoi(argv[1]); K = atoi(argv[2]);
    if (T < 2 || T > 15) { fprintf(stderr, "need 2 <= T <= 15\n"); return 1; }
    nauty_check(WORDSIZE, 1, T, NAUTYVERSIONID);
    set_t cur; set_init(&cur, 4); key_t2 k1 = {0, 0}; set_add(&cur, k1);   /* level 1: K_1 */
    static uint8_t indep[1 << 15], A[1 << 15]; static uint64_t Z[1 << 15], S[1 << 15];
    uint64_t bA = 0, bZ = 1, bS = 0, ext_total = 0;
    uint16_t *mins = NULL; size_t nmins = 0, capmins = 0;
    printf("level 1: 1 class\n");
    for (int n = 1; n < T; n++) {
        int last = (n + 1 == T);
        set_t nxt; size_t cap = 1; while (cap < 64 || cap < cur.cnt * 16) cap <<= 1;
        if (!last) set_init(&nxt, cap);
        uint32_t all = (1u << n) - 1;
        for (size_t slot = 0; slot < cur.cap; slot++) {
            if (!cur.used[slot]) continue;
            uint16_t adj[16]; unpack(cur.t[slot], adj, n);
            int deg[16]; for (int i = 0; i < n; i++) deg[i] = __builtin_popcount(adj[i]);
            indep[0] = 1; A[0] = 0; Z[0] = 1; S[0] = 0;
            for (uint32_t U = 1; U <= all; U++) {
                int v = __builtin_ctz(U); uint32_t U1 = U & (U - 1), U2 = U1 & ~(uint32_t)adj[v];
                indep[U] = indep[U1] && !(adj[v] & U1);
                A[U] = A[U1] > 1 + A[U2] ? A[U1] : 1 + A[U2];
                if (last) { Z[U] = Z[U1] + Z[U2]; S[U] = S[U1] + S[U2] + Z[U2]; }
            }
            for (uint32_t N = 0; N <= all; N++) {
                if (!indep[N]) continue;
                int k = __builtin_popcount(N), ok = 1;
                for (int u = 0; u < n && ok; u++) if (deg[u] + (int)(N >> u & 1) < k) ok = 0;
                if (!ok) continue;                                   /* v must have minimum degree */
                uint32_t R = all & ~N;
                int aG = A[all] > 1 + A[R] ? A[all] : 1 + A[R];
                if (aG > K) continue;
                uint16_t g2[16]; memcpy(g2, adj, sizeof g2); g2[n] = (uint16_t)N;
                for (int u = 0; u < n; u++) if (N >> u & 1) g2[u] |= 1 << n;
                if (!last) { set_add(&nxt, canon(g2, n + 1)); continue; }
                ext_total++;
                uint64_t zG = Z[all] + Z[R], sG = S[all] + S[R] + Z[R];
                if (bS == 0 || lessr(aG, zG, sG, bA, bZ, bS)) { bA = aG; bZ = zG; bS = sG; nmins = 0; }
                if (!lessr(bA, bZ, bS, aG, zG, sG)) {
                    if (nmins == capmins) { capmins = capmins ? 2 * capmins : 64; mins = realloc(mins, capmins * 16 * sizeof(uint16_t)); }
                    memcpy(mins + 16 * nmins, g2, 16 * sizeof(uint16_t)); nmins++;
                }
            }
        }
        set_free(&cur);
        if (!last) { cur = nxt; printf("level %d: %zu classes\n", n + 1, cur.cnt); fflush(stdout); }
    }
    /* distinct classes among the minimizers */
    set_t ms; size_t c2 = 64; while (c2 < nmins * 4) c2 <<= 1; set_init(&ms, c2);
    for (size_t i = 0; i < nmins; i++) set_add(&ms, canon(mins + 16 * i, T));
    uint64_t p = bA * bZ, q = bS, d = gcdu(p, q); char s[64]; g6(mins, T, s);
    printf("level %d: %llu extensions evaluated (with repetitions)\n", T, (unsigned long long)ext_total);
    printf("T=%d K=%d min_rho=%llu/%llu (=%.10f) alpha=%llu Z=%llu S=%llu evaluations_attaining=%zu distinct_classes_attaining=%zu example=%s\n",
           T, K, (unsigned long long)(p / d), (unsigned long long)(q / d), (double)p / q, (unsigned long long)bA,
           (unsigned long long)bZ, (unsigned long long)bS, nmins, ms.cnt, s);
    return 0;
}
