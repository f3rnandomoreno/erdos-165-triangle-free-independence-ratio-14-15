#!/usr/bin/env python3
"""Compare the referee's outputs (referee/src programs) with ours (standard library only).

Usage: compare_referee.py OUTDIR
Reads, when present, the logs written by run_checks.sh in OUTDIR and prints one line per comparison:
  referee_brute.log      vs witnesses.txt                  (alpha, Z, S, rho of every witness)
  referee_all_n1-13.log  vs methodA_n1-12.log + methodA_n13.log   (classes, min rho, number of minimizers)
  referee_all_n14.log    vs methodA_n14_K6.log             (min rho, minimizers; classes with alpha <= 6)
  referee_circ_5-48.log  vs circulants_5-48.log            (min rho per n; referee counts include S = {})
  referee_mckay.log      vs mckay_13-15.log / mckay_16-17.log
  referee_thm6_all_n1-9.log                                (Theorem 6 violations must be 0)
Exit status 1 if any comparison fails.
"""
import os
import re
import sys
from fractions import Fraction

D = sys.argv[1]
bad = 0


def rd(name):
    p = os.path.join(D, name)
    return open(p).read() if os.path.exists(p) else None


def say(ok, msg):
    global bad
    print(("OK   " if ok else "FAIL ") + msg)
    bad += not ok


def referee_blocks(text):
    """Split geng_eval output into blocks, one per run; return list of dicts."""
    out = []
    for blk in re.split(r"(?=^geng nout=)", text, flags=re.M):
        m = re.match(r"geng nout=(\d+) K=(\d+)", blk)
        if not m:
            continue
        d = {"nout": int(m.group(1)), "alpha": {}, "thm6": None}
        t = re.search(r"thm6_violations=(\d+)", blk)
        d["thm6"] = int(t.group(1))
        for a, c, r, ties in re.findall(r"^alpha=(\d+) classes=(\d+) min_rho=(\d+/\d+) \(\S+\) ties=(\d+)", blk, re.M):
            d["alpha"][int(a)] = (int(c), Fraction(r), int(ties))
        o = re.search(r"OVERALL min_rho=(\d+/\d+) at alpha=(\d+)", blk)
        d["min"] = Fraction(o.group(1))
        d["ties"] = d["alpha"][int(o.group(2))][2]
        # the witness for n: number of vertices from the graph6 of the first listed witness
        w = re.search(r"ties=\d+ (\S+)", blk)
        d["n"] = ord(w.group(1)[0]) - 63
        out.append(d)
    return out


def ours(text):
    res = {}
    for n, K, c, r, att in re.findall(r"^n=(\d+) K=(\d+) classes=(\d+) min_rho=(\d+/\d+) \(\S+\) alpha=\d+ Z=\d+ S=\d+ "
                                      r"classes_attaining=(\d+)", text, re.M):
        res[(int(n), int(K))] = (int(c), Fraction(r), int(att))
    return res


# 1. witnesses
t = rd("referee_brute.log")
if t is not None:
    claims = {}
    for line in open("witnesses.txt"):
        f = line.split()
        if not f or f[0].startswith("#"):
            continue
        key = f[1] if f[0] == "graph6" else f"C_{f[1]}({f[2]})"
        claims[key] = (int(f[-4]), int(f[-3]), int(f[-2]), Fraction(f[-1]))
    seen = 0
    for key, tf, a, Z, S, r in re.findall(r"^(\S+) n=\d+ trianglefree=(\w+) alpha=(\d+) Z=(\d+) S=(\d+) rho=(\S+)", t, re.M):
        seen += 1
        say(tf == "True" and claims.get(key) == (int(a), int(Z), int(S), Fraction(r)), f"witness {key}: referee brute force agrees")
    say(seen == len(claims), f"referee checked {seen} of {len(claims)} witnesses")

# 2. complete rows n <= 13 (and 14)
mine = {}
for name in ("methodA_n1-12.log", "methodA_n13.log", "methodA_n14_K6.log"):
    s = rd(name) or (open(os.path.join("logs", name)).read() if os.path.exists(os.path.join("logs", name)) else "")
    mine.update(ours(s))
for name in ("referee_all_n1-13.log", "referee_all_n14.log"):
    t = rd(name)
    if t is None:
        continue
    for b in referee_blocks(t):
        n = b["n"]
        if n <= 13:
            c, r, att = mine[(n, 99)]
            say(b["nout"] == c and b["min"] == r and b["ties"] == att,
                f"n={n}: referee (all {b['nout']} classes) min {b['min']} x{b['ties']}; ours {r} x{att} over {c}")
        else:
            c, r, att = mine[(n, 6)]
            c6 = sum(v[0] for a, v in b["alpha"].items() if a <= 6)
            say(c6 == c and b["min"] == r and b["ties"] == att,
                f"n={n}: referee (all {b['nout']} classes, no pruning) min {b['min']} x{b['ties']}, "
                f"{c6} classes with alpha<=6; ours (alpha<=6) {r} x{att} over {c}")
        say(b["thm6"] == 0, f"n={n}: referee finds {b['thm6']} violations of Theorem 6")

# 3. Theorem 6 on all graphs
t = rd("referee_thm6_all_n1-9.log")
if t is not None:
    for b in referee_blocks(t):
        say(b["thm6"] == 0, f"all graphs n={b['n']} ({b['nout']} classes): {b['thm6']} violations of Theorem 6")

# 4. circulants
t = rd("referee_circ_5-48.log")
u = rd("circulants_5-48.log")
if t is not None and u is not None:
    ref = {int(n): (int(c), Fraction(r)) for n, c, r in re.findall(r"^n=(\d+) sets=(\d+) evaluated=\d+ min_rho=(\d+/\d+)=", t, re.M)}
    our = {int(n): (int(c), Fraction(r)) for n, c, r in re.findall(r"^n=(\d+) orbits=(\d+) min_rho=(\d+/\d+) ", u, re.M)}
    ok = sorted(ref) == sorted(our) and all(ref[n][1] == our[n][1] and ref[n][0] == our[n][0] + 1 for n in our)
    say(ok, f"circulants 5<=n<=48: same minimum for every n, referee orbit counts = ours + 1 (empty set) [{len(our)} values of n]")

# 5. McKay lists
t = rd("referee_mckay.log")
if t is not None:
    u = (rd("mckay_13-15.log") or "") + (rd("mckay_16-17.log") or "")
    our = {int(n): (int(g), Fraction(r), int(a)) for n, g, r, a in
           re.findall(r"^n=(\d+) graphs=(\d+) .*?min_rho=(\d+/\d+) .*?attained_by=(\d+)", u, re.M)}
    for blk in re.split(r"(?=^lines=)", t, flags=re.M):
        m = re.match(r"lines=(\d+) n\(last\)=(\d+) viol289=(\d+)", blk)
        if not m:
            continue
        lines, n, v = map(int, m.groups())
        o = re.search(r"OVERALL min_rho=(\d+/\d+) at alpha=(\d+)", blk)
        r, a = Fraction(o.group(1)), int(o.group(2))
        ties = int(re.search(rf"^alpha={a} .*?ties=(\d+)", blk, re.M).group(1))
        if n in our:
            say(our[n] == (lines, r, ties), f"McKay n={n}: referee {lines} graphs, min {r} x{ties}; ours {our[n]}")
        say(v == 0, f"McKay n={n}: {v} violations of 289*mu < n+208*alpha")

print("all comparisons agree" if not bad else f"{bad} comparison(s) failed")
sys.exit(1 if bad else 0)
