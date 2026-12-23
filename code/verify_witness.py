#!/usr/bin/env python3
"""Independent check of the claimed minimizers (standard library only).

Each line of the witness file is either
    graph6 <g6> <n> <alpha> <Z> <S> <rho as p/q>
or
    circulant <n> <s1,s2,...> <alpha> <Z> <S> <rho as p/q>
(lines starting with # are ignored).

For graph6 lines the graph is decoded and every one of the 2^n vertex subsets is tested: this gives
alpha, Z = number of independent sets (including the empty set) and S = sum of their sizes with no
recursion and no shared code with the C programs.  Triangle-freeness is tested on all triples.
For circulant lines (n up to 64) a memoised recursion on vertex sets is used instead of 2^n subsets.
rho = alpha*Z/S is compared as an exact Fraction.  A line passes only if every quantity matches.

Usage: verify_witness.py FILE            check the file (exit status 1 if any line fails)
       verify_witness.py --tamper FILE   check altered copies: the vertex pair {0,1} toggled (graph6),
                                         the first connection element shifted by one (circulants), and
                                         the claimed rho changed; every altered line must be rejected
"""
import sys
from fractions import Fraction
from functools import lru_cache
from itertools import combinations


def decode_g6(s):
    d = [ord(c) - 63 for c in s]
    n = d[0]
    bits = []
    for x in d[1:]:
        bits += [(x >> (5 - i)) & 1 for i in range(6)]
    adj = [[False] * n for _ in range(n)]
    k = 0
    for j in range(1, n):
        for i in range(j):
            if bits[k]:
                adj[i][j] = adj[j][i] = True
            k += 1
    return n, adj


def brute(n, adj):
    tri = any(adj[a][b] and adj[b][c] and adj[a][c] for a, b, c in combinations(range(n), 3))
    nbr = [sum(1 << j for j in range(n) if adj[i][j]) for i in range(n)]
    Z = S = alpha = 0
    poly = [0] * (n + 1)
    for m in range(1 << n):
        if all(not (nbr[i] & m) for i in range(n) if m >> i & 1):
            c = bin(m).count("1")
            Z += 1
            S += c
            alpha = max(alpha, c)
            poly[c] += 1
    return (not tri), alpha, Z, S, poly[:alpha + 1]


def circulant(n, sset):
    conn = set()
    for s in sset:
        conn.add(s % n)
        conn.add((-s) % n)
    nbr = [sum(1 << ((v + s) % n) for s in conn) for v in range(n)]
    tri = any((a + b) % n in conn for a in conn for b in conn)

    @lru_cache(maxsize=None)
    def rec(P):
        if P == 0:
            return 1, 0, 0
        v = (P & -P).bit_length() - 1
        z1, s1, a1 = rec(P & ~(1 << v))
        z2, s2, a2 = rec(P & ~(1 << v) & ~nbr[v])
        return z1 + z2, s1 + s2 + z2, max(a1, a2 + 1)

    Z, S, alpha = rec((1 << n) - 1)
    return (not tri), alpha, Z, S, None


def check(line):
    f = line.split()
    if f[0] == "graph6":
        g6, n = f[1], int(f[2])
        n2, adj = decode_g6(g6)
        if n2 != n:
            return False, "wrong order"
        res = brute(n, adj)
        claim = f[3:]
    else:
        n = int(f[1])
        res = circulant(n, [int(x) for x in f[2].split(",")])
        claim = f[3:]
    tf, alpha, Z, S, poly = res
    rho = Fraction(alpha * Z, S)
    want = (int(claim[0]), int(claim[1]), int(claim[2]), Fraction(claim[3]))
    ok = tf and (alpha, Z, S, rho) == want
    extra = f" P(x)={poly}" if poly else ""
    return ok, f"triangle-free={tf} alpha={alpha} Z={Z} S={S} rho={rho}{extra}"


def tamper(line):
    f = line.split()
    out = []
    if f[0] == "graph6" and int(f[2]) >= 2:
        n, adj = decode_g6(f[1])
        adj[0][1] = adj[1][0] = not adj[0][1]  # toggle the pair {0,1}
        bits = [1 if adj[i][j] else 0 for j in range(1, n) for i in range(j)]
        bits += [0] * (-len(bits) % 6)
        s = chr(63 + n) + "".join(chr(63 + int("".join(map(str, bits[k:k + 6])), 2)) for k in range(0, len(bits), 6))
        out.append(" ".join([f[0], s] + f[2:]))
    if f[0] == "circulant":  # replace the connection set {s1,...,sk} by {s1+1,...,sk}
        ss = f[2].split(",")
        ss[0] = str(int(ss[0]) + 1)
        out.append(" ".join(f[:2] + [",".join(ss)] + f[3:]))
    r = Fraction(f[-1])
    out.append(" ".join(f[:-1] + [str(Fraction(r.numerator + 1, r.denominator))]))
    return out


def main():
    mode_tamper = sys.argv[1] == "--tamper"
    fn = sys.argv[2] if mode_tamper else sys.argv[1]
    lines = [l.strip() for l in open(fn) if l.strip() and not l.startswith("#")]
    bad = 0
    for l in lines:
        for t in (tamper(l) if mode_tamper else [l]):
            ok, info = check(t)
            name = " ".join(t.split()[:3])
            if mode_tamper:
                print(("REJECTED " if not ok else "ACCEPTED(!) ") + name + "  " + info)
                bad += ok
            else:
                print(("PASS " if ok else "FAIL ") + name + "  " + info)
                bad += not ok
    print("all altered witnesses rejected" if mode_tamper and not bad else
          "all witnesses verified" if not bad else f"{bad} problem(s)")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
