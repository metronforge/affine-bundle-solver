"""Exact finite controls. The limiting argument is in README.md."""
from fractions import Fraction as F


def rank(rows):
    pivots = {}
    for row in rows:
        v = list(map(F, row))
        for j in range(len(v)):
            if not v[j]:
                continue
            if j not in pivots:
                pivots[j] = [z/v[j] for z in v]
                break
            v = [x-v[j]*y for x,y in zip(v, pivots[j])]
    return len(pivots)


def describe(n, rows):
    w = [v for v in rows if any(v)]
    s, r, k = len(w), rank([v[:-1] for v in w]), rank(w)
    status = 'C' if k > r else ('U' if r == n else 'I')
    limits = ''.join(t for t,ok in zip('UIC',(s >= n and k <= n, k < n, r < s)) if ok)
    assert status in limits
    return status, limits


controls = [
    (2, [], 'I', 'I'),
    (1, [(0,0)]*3, 'I', 'I'),
    (1, [(1,1),(0,0)], 'U', 'U'),
    (1, [(1,1),(1,1)], 'U', 'UC'),
    (2, [(1,0,1)], 'I', 'I'),
    (2, [(1,0,1)]*3, 'I', 'UIC'),
    (1, [(0,1)], 'C', 'UC'),
    (2, [(0,0,1)], 'C', 'IC'),
    (2, [(0,0,1)]*2, 'C', 'UIC'),
    (1, [(1,0),(1,1)], 'C', 'C'),
]
for n, rows, status, limits in controls:
    assert describe(n, rows) == (status, limits)
for j in range(1, 33):
    t = F(1, 2**j)
    assert describe(1, [(t,1)])[0] == 'U'
    assert describe(2, [(t,0,1)])[0] == 'I'
    assert describe(2, [(t,0,1),(0,t,1)])[0] == 'U'
    assert describe(2, [(t,0,1)]*2)[0] == 'I'
    assert describe(1, [(1,1+t),(1,1-t)])[0] == 'C'
print('10 source cases and 160 exact perturbations passed')
