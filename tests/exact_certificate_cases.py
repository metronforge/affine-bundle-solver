"""Independent §4 constructions on the exact rational values of binary64 inputs."""
import math
import sys
from fractions import Fraction as F


def cases():
    """Vary one input at a time without rescaling the rest of the witness."""
    maximum = sys.float_info.max
    values = (0., -0., 1., -1., 0.5, -0.5, math.ulp(0.), -math.ulp(0.),
              sys.float_info.min, -2.**-1000, 2.**600, -2.**600,
              math.nextafter(maximum, 0.), maximum, -maximum)
    conflict = dict(A=[[1., 0.], [1., 0.]], b=[0., 1.])
    baseline = {
        'unique': dict(A=[[1., 1.], [-1., 0.], [1., -1.]], b=[0., -1., 2.],
                       idx=[1, 0], perm=[1, 0], lu=[1., 1., -1., 1.],
                       scale=[1., 1.], x=[1., -1.]),
        'infinite': dict(**conflict, x=[1., 1.], z=[-0., 1.]),
        'inconsistent': dict(**conflict, y=[-1., 1.], pivot=0),
    }
    for kind, data in baseline.items():
        yield kind, 'control', data, True
        for field in ('A', 'b', 'x', 'z', 'y', 'lu', 'scale'):
            if field not in data:
                continue
            for index in range(len(data[field])):
                for v in values:
                    changed = list(data[field])
                    if field == 'A':
                        changed[index] = [v, -v]
                    else:
                        changed[index] = v
                    yield kind, f'{field}{index}/{v.hex()}', dict(data, **{field: changed}), False
    yield 'infinite', 'issue69', dict(**conflict, x=[maximum, maximum], z=[0., 1.]), False
    yield 'infinite', 'overflow-cancel', dict(A=[[maximum, -maximum], [0., -0.]],
        b=[0., -0.], x=[2., 2.], z=[1., 1.]), False
    yield 'inconsistent', 'cancel-pairing', dict(A=conflict['A'], b=[1., 1.],
        y=[maximum, -maximum], pivot=1), False
    yield 'inconsistent', 'framed-products', dict(A=[[maximum, 0.], [maximum, -0.]],
        b=[0., maximum], y=[-maximum, maximum], pivot=1), True
    yield 'unique', 'mixed-scales', dict(baseline['unique'], lu=[2.**600, 0., 0., 2.**-600],
        scale=[2.**600, 2.**-600]), True


def dot(a, b):
    return sum(u*v for u, v in zip(a, b))


def encloses(kind, d, radius, interval):
    """Reconstruct the target. Compare squares without sqrt or relative slack."""
    if not math.isfinite(radius) or radius < 0:
        return False
    A = [list(map(F, row)) for row in d['A']]
    b = list(map(F, d['b']))
    m, n = len(b), len(A[0])
    target = A.copy()
    rhs = b
    if kind == 'unique':
        idx, perm = d['idx'], d['perm']
        scales = list(map(F, d['scale']))
        lu = list(map(F, d['lu']))
        if (len(set(idx)) != n or not set(idx) <= set(range(m)) or
                sorted(perm) != list(range(n)) or min(scales) <= 0 or
                any(lu[i*n+i] == 0 for i in range(n))):
            return False
        for i, row in enumerate(idx):
            p = perm[i]
            lower = [lu[p*n+j] if j < p else int(j == p) for j in range(n)]
            target[row] = [scales[i]*sum(lower[k]*lu[k*n+j] for k in range(j+1))
                           for j in range(n)]
    elif kind == 'infinite':
        z = list(map(F, d['z']))
        zz = dot(z, z)
        if not zz:
            return False
        target = [[v-dot(a, z)*u/zz for v, u in zip(a, z)] for a in A]
        if any(dot(a, z) for a in target):
            return False
    else:
        y, k = list(map(F, d['y'])), d['pivot']
        lo, hi = interval
        pairing = dot(y, b)
        if (not y[k] or not pairing or not (lo > 0 or hi < 0) or
                not all(map(math.isfinite, interval))):
            return False
        # Check the returned interval in the documented shared exponent frame.
        exponent = max(math.frexp(u)[1]+math.frexp(v)[1]
                       for u, a, r in zip(d['y'], d['A'], d['b'])
                       for v in a+[r] if u and v)
        if not F(lo) <= pairing * F(2)**(-exponent) <= F(hi):
            return False
        h = [dot(y, col) for col in zip(*A)]
        target[k] = [a-v/y[k] for a, v in zip(A[k], h)]
        if any(dot(y, col) for col in zip(*target)):
            return False
    if kind != 'inconsistent':
        x = list(map(F, d['x']))
        rhs = [dot(a, x) for a in target]
    for a, r, t, s in zip(A, b, target, rhs):
        delta = [u-v for u, v in zip(t, a)] + [s-r]
        if dot(delta, delta) > F(radius)**2 * (dot(a, a) + r*r):
            return False
    return True
