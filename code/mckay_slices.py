#!/usr/bin/env python3
"""Minimum of rho over a list of graphs in graph6 format (standard library only).

Intended input: B. D. McKay's published lists of Ramsey (3,6)-graphs (triangle-free, alpha <= 5),
https://users.cecs.anu.edu.au/~bdm/data/ramsey.html, files r36_n.g6 (gunzipped).  This uses
neither geng nor any of our C code: it checks, for every graph, that it is triangle-free and has
alpha <= ALPHAMAX, computes alpha, Z, S by a memoised recursion on vertex subsets, and reports the
number of graphs, the minimum of rho = alpha*Z/S as an exact fraction, and how many graphs attain it.

Usage: mckay_slices.py ALPHAMAX FILE...
"""
import sys
from fractions import Fraction


def decode(s):
    d = [ord(c) - 63 for c in s]
    n = d[0]
    bits = []
    for x in d[1:]:
        bits += [(x >> (5 - i)) & 1 for i in range(6)]
    nbr = [0] * n
    k = 0
    for j in range(1, n):
        for i in range(j):
            if bits[k]:
                nbr[i] |= 1 << j
                nbr[j] |= 1 << i
            k += 1
    return n, nbr


def zsa(nbr, P, memo):
    """(Z, S, alpha) of the subgraph induced by the vertex set P."""
    if P == 0:
        return 1, 0, 0
    r = memo.get(P)
    if r is not None:
        return r
    # branch on a vertex of maximum degree inside P
    v, best, Q = -1, -1, P
    while Q:
        u = (Q & -Q).bit_length() - 1
        Q &= Q - 1
        d = bin(nbr[u] & P).count("1")
        if d > best:
            best, v = d, u
    if best == 0:
        c = bin(P).count("1")
        r = (1 << c, c << (c - 1), c)
    else:
        z1, s1, a1 = zsa(nbr, P & ~(1 << v), memo)
        z2, s2, a2 = zsa(nbr, P & ~(1 << v) & ~nbr[v], memo)
        r = (z1 + z2, s1 + s2 + z2, max(a1, a2 + 1))
    memo[P] = r
    return r


def main():
    amax = int(sys.argv[1])
    for fn in sys.argv[2:]:
        cnt, best, att, ex, order = 0, None, 0, None, None
        for line in open(fn):
            s = line.strip()
            if not s or s.startswith(">"):
                continue
            n, nbr = decode(s)
            order = n
            for u in range(n):  # triangle-free: no edge inside a neighbourhood
                N = nbr[u]
                while N:
                    w = (N & -N).bit_length() - 1
                    N &= N - 1
                    if nbr[w] & nbr[u]:
                        sys.exit(f"{fn}: graph {s} has a triangle")
            Z, S, a = zsa(nbr, (1 << n) - 1, {})
            if a > amax:
                sys.exit(f"{fn}: graph {s} has alpha {a} > {amax}")
            r = Fraction(a * Z, S)
            cnt += 1
            if best is None or r < best:
                best, att, ex = r, 1, (s, a, Z, S)
            elif r == best:
                att += 1
        print(f"n={order} graphs={cnt} (all triangle-free, alpha<={amax}) min_rho={best} (={float(best):.10f}) "
              f"attained_by={att} example={ex[0]} alpha={ex[1]} Z={ex[2]} S={ex[3]}", flush=True)


if __name__ == "__main__":
    main()
