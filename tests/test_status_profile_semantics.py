import os
import hashlib
from fractions import Fraction
import ctypes
import math
from pathlib import Path
from library_paths import library_path
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
# Shared objects are looked up in ABS_LIB_DIR when it is set, so that CTest
# can run this battery against a CMake build tree without touching the
# repository root.  Unset, it falls back to the root, which is where
# build.sh leaves them.
LIBDIR = Path(os.environ.get("ABS_LIB_DIR", str(ROOT)))
cert = ctypes.CDLL(str(library_path("certified_solver")))
ver = ctypes.CDLL(str(library_path("status_verifier")))
DP = ctypes.POINTER(ctypes.c_double)

class Result(ctypes.Structure):
    _fields_ = [
        ('fast_status', ctypes.c_int), ('fast_certainty', ctypes.c_int),
        ('rank_estimate', ctypes.c_int), ('rank_lo', ctypes.c_int), ('rank_hi', ctypes.c_int),
        ('eta_x', ctypes.c_double), ('certified_status', ctypes.c_int),
        ('eta_status', ctypes.c_double), ('generator_code', ctypes.c_int), ('verifier_code', ctypes.c_int),
        ('accepted_status_mask', ctypes.c_int),
        ('eta_unique', ctypes.c_double), ('eta_infinite', ctypes.c_double), ('eta_inconsistent', ctypes.c_double),
        ('unique_generator_code', ctypes.c_int), ('unique_verifier_code', ctypes.c_int),
        ('infinite_generator_code', ctypes.c_int), ('infinite_verifier_code', ctypes.c_int),
        ('inconsistent_generator_code', ctypes.c_int), ('inconsistent_verifier_code', ctypes.c_int),
    ]

class InconsistentWitness(ctypes.Structure):
    _fields_ = [('m', ctypes.c_int), ('y', DP), ('pivot_row', ctypes.c_int)]

cert.bsolve_certified_api.argtypes = [
    DP, DP, DP, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int,
    ctypes.c_ulonglong, ctypes.c_int, ctypes.POINTER(Result)
]
cert.bsolve_certified_api.restype = ctypes.c_int
ver.bs_verify_inconsistent.argtypes = [
    DP, DP, ctypes.c_int, ctypes.c_int, ctypes.POINTER(InconsistentWitness),
    ctypes.POINTER(ctypes.c_double), ctypes.POINTER(ctypes.c_double), ctypes.POINTER(ctypes.c_double)
]
ver.bs_verify_inconsistent.restype = ctypes.c_int

def arr(a):
    return np.ascontiguousarray(a, dtype=np.float64)

def ptr(a):
    return a.ctypes.data_as(DP)

def call(A, b, x):
    A, b, x = arr(A), arr(b), arr(x)
    out = Result()
    rc = cert.bsolve_certified_api(ptr(A), ptr(b), ptr(x), A.shape[0], A.shape[1],
                                   1, 2, 2, 12345, 0, ctypes.byref(out))
    assert rc == 0
    return out

def exact_rank(matrix):
    """Column elimination by exact pivots on the stored binary64 values."""
    rows = [list(map(Fraction.from_float, map(float, r))) for r in matrix]
    rank = 0
    for j in range(matrix.shape[1]):
        pivot = next((i for i in range(rank, len(rows)) if rows[i][j]), None)
        if pivot is None:
            continue
        rows[rank], rows[pivot] = rows[pivot], rows[rank]
        for i in range(rank + 1, len(rows)):
            if rows[i][j]:
                f = rows[i][j] / rows[rank][j]
                rows[i] = [x-f*y for x, y in zip(rows[i], rows[rank])]
        rank += 1
    return rank


def fixture(name, A, b, expected):
    W = np.column_stack((A, b)).astype('<f8')
    ranks = exact_rank(A), exact_rank(W)
    print(f'{name} ranks={ranks} augmented_sha256={hashlib.sha256(W.tobytes()).hexdigest()}')
    assert ranks in expected, ranks


# Integer identity block and nonzero tail. All products and sums are exact.
T = np.arange(40*8).reshape(40, 8) % 7 - 3
Ai = arr(np.vstack((np.eye(8), T)))
xi = arr(np.arange(1, 9))
bi = Ai @ xi
assert np.array_equal(bi, Ai.astype(np.int64) @ xi.astype(np.int64))
fixture('integer-control', Ai, bi, [(8, 8)])
control = call(Ai, bi, xi)
assert control.accepted_status_mask & 1 and control.eta_unique < 1e-12


# Numerical near-compatibility. Round the product once before adding any
# deliberate perturbation to the last stored entry.
rng = np.random.default_rng(3)
A = arr(rng.standard_normal((48, 8)))
x = arr(rng.standard_normal(8))
b0 = arr(A @ x)
fixture('rounded-product', A, b0, [(8, 8), (8, 9)])
errors = [abs(sum(Fraction(float(a))*Fraction(float(t)) for a, t in zip(row, x))
              - Fraction(float(v))) for row, v in zip(A, b0)]
print(f'initial product max absolute error={float(max(errors)):.6e}')
scale = max(1.0, np.linalg.norm(A[-1]))

epsilons = [1e-12, 1e-9, 1e-6, 1e-3, 1e-1]
rows = []
for eps in epsilons:
    b = b0.copy()
    b[-1] += eps * scale
    fixture(f'last-row-{eps:g}', A, b, [(8, 9)])
    r = call(A, b, x)
    assert r.accepted_status_mask & 1
    assert r.accepted_status_mask & 4
    assert math.isfinite(r.eta_unique)
    assert math.isfinite(r.eta_inconsistent)
    rows.append((eps, r.eta_unique, r.eta_inconsistent))

# The compatibility/unique radius tracks contradiction scale, while the
# inconsistent radius is essentially a machine-scale left-null correction.
assert rows[0][1] < rows[-1][1] * 1e-8
inc = np.array([q[2] for q in rows])
assert inc.max() < 1e-12
assert inc.max() / inc.min() < 10.0
# The manuscript prints this table's digits for the reference platform only.
# What is reproducible across BLAS/LAPACK builds is pinned here: the unique
# radius follows the compatibility defect (eta_unique/eps is 0.763-0.799 on
# the reference platform), and the inconsistent radius stays at machine scale.
uniq_ratio = [eu / eps for eps, eu, _ in rows]
assert all(0.75 <= q <= 0.81 for q in uniq_ratio), uniq_ratio
assert inc.max() < 1e-14, inc

# For exact compatibility the projection onto the exact left kernel is
# zero and cannot be normalized. Here the product and QR are rounded.
# Offer the numerical projection only when nonzero, then the basis columns.
Q, _ = np.linalg.qr(A, mode='complete')
Qn = Q[:, A.shape[1]:]
src = np.sqrt(np.sum(A * A, axis=1) + b0 * b0)

proj = Qn @ (Qn.T @ b0)
proj_norm = float(np.linalg.norm(proj))
candidates = []
if proj_norm > 0.0:
    candidates.append(proj / proj_norm)
candidates += [Qn[:, j] for j in range(Qn.shape[1])]

lo = ctypes.c_double(); hi = ctypes.c_double(); eta = ctypes.c_double()


def offer(A_, b_, y_raw):
    """Offer one left-null candidate to the checker and report what it said."""
    y = arr(y_raw)
    s_ = np.sqrt(np.sum(A_ * A_, axis=1) + b_ * b_)
    k = int(np.argmax(np.abs(y) * s_))
    w = InconsistentWitness(A_.shape[0], ptr(y), k)
    rc = ver.bs_verify_inconsistent(ptr(A_), ptr(b_), A_.shape[0], A_.shape[1],
                                    ctypes.byref(w), ctypes.byref(lo),
                                    ctypes.byref(hi), ctypes.byref(eta))
    return rc, lo.value, hi.value, eta.value


# An exact left-null vector for the integer control pairs to exactly zero.
yi = np.zeros(len(bi))
yi[:8], yi[8] = -Ai[8], 1
assert not np.any(yi @ Ai) and yi @ bi == 0
code, lower, upper, bound = offer(Ai, bi, yi)
assert code != 0 and lower == upper == 0 and bound == math.inf


# ---------------------------------------------------------------------------
# A refusal is legitimate if the interval includes zero. Availability
# depends on both the stored RHS and the numerical proposal. The separate
# positive control below protects against a checker that always refuses.
accepted = 0
best_eta = math.inf
first_rc, first_lo, first_hi = None, None, None
for y_raw in candidates:
    rc, l, h, e = offer(A, b0, y_raw)
    if first_rc is None:
        first_rc, first_lo, first_hi = rc, l, h
    if rc == 0:
        accepted += 1
        assert e < 1e-12, e
        best_eta = min(best_eta, e)

# Measurement, not an assertion.  Reported so a reproduction on other hardware
# has the number rather than a bare pass.
print(f"degenerate case: ||P_null b0|| = {proj_norm:.3e}, "
      f"{accepted} of {len(candidates)} candidates accepted, "
      f"first interval [{first_lo:.3e}, {first_hi:.3e}]")

# ---------------------------------------------------------------------------
# Part two: a system that is inconsistent by a controlled amount.
#
# b0 is pushed off the column space along a left-null direction by delta,
# chosen far above any rounding-level effect and far below the scale of the
# data.  Now y^T b is delta rather than noise, the interval must clear zero on
# any machine, and the checker is required to certify.  This is what stops
# part one's one-sided assertion from being vacuous.
# ---------------------------------------------------------------------------
# The direction comes from the exact left-null basis, not from the projection
# of b0: that projection is rounding noise, so it is a different vector on
# every machine and the pivot row chosen from it differs too.  The verdict was
# never in doubt either way -- the margin is seven orders -- but the reported
# interval came out a factor of two apart on two platforms for no reason worth
# having.
u = arr(Qn[:, 0] / np.linalg.norm(Qn[:, 0]))
delta = 1e-8 * float(np.linalg.norm(b0))
b_inc = arr(b0 + delta * u)

rc, l, h, e = offer(A, b_inc, u)
print(f"controlled case: delta = {delta:.3e}, rc={rc}, "
      f"interval [{l:.3e}, {h:.3e}], eta = {e:.3e}")

assert rc == 0, (
    f"the checker refused a system inconsistent by delta={delta:.3e}, which is "
    f"{delta / max(proj_norm, 1e-300):.1e} times the machine-scale left-null "
    f"projection; interval [{l:.3e}, {h:.3e}]")
assert l > 0.0, f"verified interval straddles zero at delta={delta:.3e}: [{l:.3e}, {h:.3e}]"
assert math.isfinite(e), e
assert e < 1e-6, (
    f"certificate radius {e:.3e} is not tight for a system inconsistent by "
    f"delta={delta:.3e}")

# Left as infinity when nothing was accepted: the controlled case's radius
# belongs to a different system and must not be reported under this label.

for eps, eu, ei in rows:
    print(f'eps={eps:.0e} eta_unique={eu:.3e} eta_inconsistent={ei:.3e}')
if accepted:
    print(f'rounded-product-adversarial eta_inconsistent={best_eta:.3e} '
          f'({accepted}/{len(candidates)} candidates accepted, '
          f'||P_null b0||={proj_norm:.2e})')
else:
    print(f'rounded-product-adversarial eta_inconsistent=not observed '
          f'(0/{len(candidates)} candidates accepted, '
          f'||P_null b0||={proj_norm:.2e}); the rounding-level residual did '
          f'not clear the verifier envelope on this platform')
print('PRIMARY PASS')

# Mirror case: an exactly compatible tall system with exact rank 4 < n=6.
# The data are built from small integers so the two column dependencies and the
# chosen right-hand side are exact properties of the stored binary64 values.
# At such an exact-infinite source point all three exact status-set distances
# have zero infimum: infinite trivially, unique by arbitrarily small rank
# completion that preserves compatibility, and inconsistent by the tall
# left-null perturbation mechanism.
rng2 = np.random.default_rng(17)
base = rng2.integers(-8, 9, size=(40, 4)).astype(np.float64)
for i in range(base.shape[0]):
    if not np.any(base[i]):
        base[i, 0] = 1.0
A2 = arr(np.column_stack([
    base,
    base[:, 0] + base[:, 1],
    2.0 * base[:, 2] - base[:, 3],
]))
x2 = arr(np.array([1.0, 2.0, 0.0, 0.0, 0.0, 0.0]))
b2 = arr(A2[:, 0] + 2.0 * A2[:, 1])
fixture('integer-mirror', A2, b2, [(4, 4)])
assert np.max(np.abs(A2 @ x2 - b2)) == 0.0
r2 = call(A2, b2, x2)
assert r2.accepted_status_mask == 7, (
    r2.accepted_status_mask,
    r2.unique_generator_code, r2.unique_verifier_code,
    r2.infinite_generator_code, r2.infinite_verifier_code,
    r2.inconsistent_generator_code, r2.inconsistent_verifier_code,
)
mirror = np.array([r2.eta_unique, r2.eta_infinite, r2.eta_inconsistent])
assert np.all(np.isfinite(mirror))
assert mirror.max() < 1e-12, mirror
# Paper: (1.08e-15, 6.63e-16, 1.75e-15) on the reference platform; the
# trailing digits are build dependent, the machine scale is not.
assert mirror.max() < 1e-14, mirror
print('rank-deficient-compatible '
      f'eta_unique={r2.eta_unique:.3e} '
      f'eta_infinite={r2.eta_infinite:.3e} '
      f'eta_inconsistent={r2.eta_inconsistent:.3e}')
print('MIRROR PASS')
