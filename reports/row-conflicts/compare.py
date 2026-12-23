"""Offline reference experiment. Run with Python, NumPy and SciPy."""
import csv
from decimal import Decimal, ROUND_CEILING, ROUND_FLOOR, localcontext
from fractions import Fraction as Q
from itertools import combinations
import math
import sys
from time import perf_counter_ns
import numpy as np
from scipy.optimize import linprog


def outward(ratio, mode):
    with localcontext() as c:
        c.prec = 34
        c.rounding = mode
        return Decimal(ratio.numerator) / Decimal(ratio.denominator)


def bounds(rows, x, y):
    # For these small fixtures every input is an exact integer, Fraction
    # or stored float. Verify source identities before outward division.
    if not all(math.isfinite(v) for r in rows for v in r) or any(r[-1] <= 0 for r in rows):
        raise ValueError('invalid measurement')
    if len(rows) != len(y) or any(len(r) != len(x)+2 for r in rows):
        raise ValueError('shape')
    w = [tuple(map(Q, r)) for r in rows]
    x, y = tuple(map(Q, x)), tuple(map(Q, y))
    if any(sum(r[j]*v for r,v in zip(w,y)) for j in range(len(x))):
        raise ValueError('nonzero dual residual')
    cost = sum(r[-1]*abs(v) for r,v in zip(w,y))
    if not cost:
        raise ValueError('zero witness')
    lower = abs(sum(r[-2]*v for r,v in zip(w,y))) / cost
    upper = max(abs(sum(a*z for a,z in zip(r,x))-r[-2])/r[-1] for r in w)
    if lower != upper:
        raise AssertionError('reference pair does not attain the same value')
    return outward(lower, ROUND_FLOOR), outward(upper, ROUND_CEILING)


def controls():
    rows = [(1,b,1) for b in (0,0,0,10,11)]
    assert bounds(rows,[Q(11,2)],[-1,0,0,0,1]) == (Q(11,2),)*2
    h = Q(1e-12)
    d = h/(1+h)
    lo,hi = bounds([(1,0,1),(h,h,1)],[d],[-h,1])
    assert Q(lo) <= d <= Q(hi)
    for scale in (1,h,-h):
        assert bounds([(1,0,1),(scale,scale,abs(scale))],
                      [Q(1,2)],[-1,1/scale]) == (Q(1,2),)*2
    irregular = [(1,0,0,1), (1,1,1,1), (1,3,3,1)]
    assert reference(irregular) == (0,0,set())
    for sample in (irregular + [(1,5,7,1)], list(reversed(irregular + [(1,5,7,1)]))):
        lo, hi, _ = reference(sample)
        assert float(lo)-1e-12 <= independent(sample) <= float(hi)+1e-12
    try:
        reference(irregular + [irregular[0]])
    except ValueError:
        pass
    else:
        raise AssertionError("duplicate abscissa")
    # Full rank just before a rank drop. A small dual residual does
    # not justify a positive lower bound when the slope can grow.
    eps = Q(1,2**48)
    near = [(1,0,0,1),(1,eps,1,1)]
    assert [a*0+b/eps for a,b,_,_ in near] == [0,1]
    for test,x,y in [(near,[0,1/eps],[-1,1]),
                     ([(1,math.inf,1)],[0],[1]), ([(math.nan,0,1)],[0],[1]),
                     ([(1,0,math.inf)],[0],[1]), ([(1,0,0)],[0],[1])]:
        try:
            bounds(test,x,y)
        except ValueError:
            continue
        raise AssertionError('invalid pair accepted')
    assert bounds([(1,0,0,1),(1,0,1,1)],[Q(1,2),0],[-1,1]) == (Q(1,2),)*2


def reference(rows):
    u = [row[1] for row in rows]
    if len(u) < 3 or len(set(u)) != len(u) or any(row[0] != 1 for row in rows):
        raise ValueError('expected at least three distinct line abscissas')
    best, denom = -1, 1
    for i,j,k in combinations(range(len(rows)),3):
        ids = (i,j,k)
        v = (u[j]-u[k],u[k]-u[i],u[i]-u[j])
        num = sum(rows[r][2]*z for r,z in zip(ids,v))
        den = sum(rows[r][3]*abs(z) for r,z in zip(ids,v))
        if abs(num)*denom > best*den:
            best,denom = abs(num),den
            pair = ids, v if num >= 0 else tuple(-z for z in v)
    ids, v = pair
    y = [0]*len(rows)
    for r,z in zip(ids,v):
        y[r] = z
    i,j,_ = ids
    p,q = [rows[r][2] - (1 if y[r]>0 else -1)*rows[r][3]*Q(best,denom)
           for r in (i,j)]
    slope = (q-p)/(u[j]-u[i])
    lo,hi = bounds(rows,[p-u[i]*slope,slope],y)
    return lo,hi,set(ids) if best else set()


def independent(rows):
    data = np.array(rows,dtype=float)
    a,b,s = data[:,:2],data[:,2],data[:,3]
    result = linprog([0,0,1], np.vstack([np.c_[a,-s],np.c_[-a,-s]]),
                     np.r_[b,-b], bounds=[(None,None)]*2+[(0,None)],method='highs')
    if not result.success:
        raise RuntimeError(result.message)
    return result.fun


if __name__ == '__main__':
    controls()
    out = csv.writer(sys.stdout,lineterminator='\n')
    out.writerow('stream prefix corrupt suspect lower upper lp reference_ns lp_ns'.split())
    for case in range(18):
        bad = [(),(3,),(3,9,15)][case%3]
        rows = []
        for i in range(20):
            offset = (1 if i != 9 else -1)*(7+i+case) if i in bad else 0
            rows.append((1,i,case-7 + (case%5-2)*i + offset,1+(case+i)%3))
            if i < 2:
                continue
            start = perf_counter_ns()
            lo,hi,support = reference(rows)
            mid = perf_counter_ns()
            value = independent(rows)
            end = perf_counter_ns()
            corrupt = set(bad).intersection(range(i+1))
            assert (lo == 0 and not support) if not corrupt else support & corrupt
            assert float(lo)-1e-9 <= value <= float(hi)+1e-9
            def encode(indices):
                return ':'.join(map(str,sorted(indices)))
            out.writerow([case,i+1,encode(corrupt),encode(support),lo,hi,
                          value,mid-start,end-mid])
