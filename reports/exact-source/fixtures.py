"""Small independent fixture oracle. No solver, float tolerance or production binding."""
from fractions import Fraction as Q
from itertools import permutations
import math


def minor(a):
    # Leibniz expansion is adequate for the one- and two-column controls.
    return sum((-1)**sum(i > j for k, i in enumerate(p) for j in p[k+1:])
               * math.prod(row[c] for row, c in zip(a, p))
               for p in permutations(range(len(a))))


def check(rows, tag, obj):
    if not rows or len(rows[0]) < 2 or any(len(r) != len(rows[0]) for r in rows):
        return 'invalid'
    if any(not math.isfinite(v) for r in rows for v in r):
        return 'invalid'
    m, n = len(rows), len(rows[0])-1
    if max(m, n) > 4:
        return 'refused'
    w = [[Q.from_float(float(v)) for v in r] for r in rows]
    a, b = [r[:-1] for r in w], [r[-1] for r in w]

    def integers(v, size):
        return (type(v) is tuple and len(v) == size and
                all(type(k) is int for k in v))

    def dot(r, v):
        return sum(x*y for x, y in zip(r, v))

    if tag == 'inconsistent':
        if not integers(obj, m):
            return 'invalid'
        valid = all(dot(c, obj) == 0 for c in zip(*a)) and dot(b, obj) != 0
    elif tag in ('unique', 'infinite'):
        if type(obj) is not tuple or len(obj) != 3:
            return 'invalid'
        p, d, aux = obj
        if not integers(p, n) or type(d) is not int or d <= 0 or not integers(aux, n):
            return 'invalid'
        valid = all(dot(r, p) == d*y for r, y in zip(a, b))
        if tag == 'unique':
            if len(set(aux)) != n or any(k < 0 or k >= m for k in aux):
                return 'invalid'
            valid = valid and minor([a[k] for k in aux]) != 0
        else:
            valid = valid and any(aux) and all(dot(r, aux) == 0 for r in a)
    else:
        return 'invalid'
    return tag if valid else 'unverified'


tiny = math.ulp(0.0)
near = math.nextafter(1., 2.)
cases = [
    ([(3, 1)], 'unique', ((1,), 3, (0,)), 'unique'),
    ([(3, 1)], 'unique', ((1,), 0, (0,)), 'invalid'),
    ([(1, 1), (1, 2)], 'unique', ((1,), 1, (0,)), 'unverified'),
    ([(1, 1), (1, 2)], 'inconsistent', (1, -1), 'inconsistent'),
    ([(1, 1), (1, 2)], 'inconsistent', (1, 0), 'unverified'),
    ([(1, 0, 1)], 'infinite', ((1, 0), 1, (0, 1)), 'infinite'),
    ([(1, 0, 1)], 'infinite', ((1, 0), 1, (0, 0)), 'unverified'),
    ([(1, 0, 1)], 'infinite', ((1, 0), 1, (1, 0)), 'unverified'),
    ([(1, 1, 1), (1, near, 1)], 'unique', ((1, 0), 1, (0, 1)), 'unique'),
    ([(1, 1, 1), (1, 1, 1)], 'unique', ((1, 0), 1, (0, 1)), 'unverified'),
    ([(1, 1, 1), (1, 1, 1)], 'infinite', ((1, 0), 1, (1, -1)), 'infinite'),
    ([(1, 1, 1), (1, 1, near)], 'inconsistent', (-1, 1), 'inconsistent'),
    ([(1, 1, 1), (1, near, 1)], 'unique', ((1, 0), 1, (0, 0)), 'invalid'),
    ([(tiny, 1)], 'unique', ((1 << 1074,), 1, (0,)), 'unique'),
    ([(-0., tiny)], 'inconsistent', (1,), 'inconsistent'),
    ([(float('nan'), 0)], 'inconsistent', (1,), 'invalid'),
    ([(float('inf'), 0)], 'unique', ((0,), 1, (0,)), 'invalid'),
    ([(1, 0)]*5, 'unique', ((0,), 1, (0,)), 'refused'),
]
for i, (rows, tag, obj, expected) in enumerate(cases):
    actual = check(rows, tag, obj)
    if actual != expected:
        raise AssertionError((i, actual, expected))
print(len(cases), 'exact-source fixtures passed')
