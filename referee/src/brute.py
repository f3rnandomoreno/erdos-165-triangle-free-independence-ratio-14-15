#!/usr/bin/env python3
"""Referee brute-force checker (independent of candidate code).
Usage: brute.py g6 <graph6>...   |  brute.py circ n s1,s2,...
For n <= 20: enumerates all 2^n vertex subsets, keeps independent ones, gives
alpha, Z, S, independence polynomial, rho, triangle-free check.
For larger n (circulants): memoized recursion on frozen bitmasks (different algorithm)."""
import sys
from fractions import Fraction
from functools import lru_cache

def g6_decode(s):
    n = ord(s[0]) - 63
    bits = []
    for ch in s[1:]:
        v = ord(ch) - 63
        for k in range(5, -1, -1):
            bits.append((v >> k) & 1)
    adj = [0] * n
    idx = 0
    for j in range(1, n):
        for i in range(j):
            if bits[idx]:
                adj[i] |= 1 << j
                adj[j] |= 1 << i
            idx += 1
    return n, adj

def brute(n, adj):
    poly = [0] * (n + 1)
    for U in range(1 << n):
        ok = True
        W = U
        while W:
            v = (W & -W).bit_length() - 1
            W &= W - 1
            if adj[v] & U:
                ok = False
                break
        if ok:
            poly[bin(U).count("1")] += 1
    return poly

def memo(n, adj):
    @lru_cache(maxsize=None)
    def rec(U):
        if U == 0:
            return (1, 0, 0)
        v = (U & -U).bit_length() - 1
        Z1, S1, a1 = rec(U & ~(1 << v))
        Z2, S2, a2 = rec(U & ~(1 << v) & ~adj[v])
        return (Z1 + Z2, S1 + S2 + Z2, max(a1, a2 + 1))
    return rec((1 << n) - 1)

def trianglefree(n, adj):
    for i in range(n):
        for j in range(i + 1, n):
            if adj[i] >> j & 1 and adj[i] & adj[j]:
                return False
    return True

def report(label, n, adj):
    tf = trianglefree(n, adj)
    if n <= 20:
        poly = brute(n, adj)
        alpha = max(k for k in range(n + 1) if poly[k])
        Z = sum(poly)
        S = sum(k * c for k, c in enumerate(poly))
        extra = " poly=" + "+".join(f"{c}x^{k}" for k, c in enumerate(poly) if c)
    else:
        Z, S, alpha = memo(n, adj)
        extra = ""
    rho = Fraction(alpha * Z, S)
    print(f"{label} n={n} trianglefree={tf} alpha={alpha} Z={Z} S={S} rho={rho} ~{float(rho):.6f}{extra}")

if __name__ == "__main__":
    if sys.argv[1] == "g6":
        for s in sys.argv[2:]:
            n, adj = g6_decode(s)
            report(s, n, adj)
    else:
        n = int(sys.argv[2])
        S = [int(x) for x in sys.argv[3].split(",")]
        D = set()
        for s in S:
            D.add(s % n); D.add((-s) % n)
        adj = [0] * n
        for i in range(n):
            for d in D:
                adj[i] |= 1 << ((i + d) % n)
        report(f"C_{n}({sys.argv[3]})", n, adj)
