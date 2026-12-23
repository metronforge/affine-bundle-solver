# Exact source certificates (#50)

## Claim and trust boundary

For a nonempty finite binary64 system of shape m by n, interpret each
stored entry as its exact dyadic rational. Both signed zeros represent
zero. Decode subnormals without flushing them. Unknown measurement errors
and unrounded source expressions are outside this model. The example
3x = 1 already requires a rational witness that need not fit binary64.

No existing status or radius changes. The router and proof producer are
untrusted. The checker reads the caller's immutable source, dimensions and
the tagged object, recomputes every equality exactly, and returns only a
verified tag on success. A digest or generator assertion cannot replace
reading the data. Bind any stored verdict to the same immutable source.
A future serialized object must carry a schema version and dimensions,
use bounded lengths and canonical integers, and reject extra fields,
unknown tags, repeated indices and malformed integers before arithmetic.

## Objects and proof review

Write a rational solution as p/d, with integer vector p and positive
integer d. Rational denominators in a homogeneous witness can be cleared.

| Tag | Exact checks | Why sufficient |
|---|---|---|
| Unique | Ap = db and an ordered list of n distinct in-range rows with nonzero determinant on all n columns | The selected square system has at most one solution. The primal identity supplies one for every row. |
| Infinite | Ap = db and a nonzero integer z with Az = 0 | The line p/d + t z solves the system for every real t. |
| Inconsistent | An integer y with transpose(y) A = 0 and transpose(y) b nonzero | Any solution would make the nonzero scalar vanish. |

These alternatives are exhaustive over the reals for rational data.
Gaussian elimination over the rationals uses the same nonzero pivots as
over the reals. A compatible system admits a rational solution by setting
free variables to zero. Full column rank supplies a nonsingular minor.
Otherwise a free variable set to one supplies a nonzero rational null
vector. An inconsistent echelon row has zero coefficients and nonzero
right-hand side. Its row-operation coefficients give a rational left
witness. Clearing denominators completes the construction.

The critical negative checks follow from the proofs. A nonsingular minor
alone misses an inconsistent trailing row. A zero z proves no freedom.
A small left residual proves no exact annihilation. An accepted nearby
construction may have none of these identities for the original data.

## Refusal and costs

A verifier can multiply each augmented row by a positive power of two
to clear denominators. For a left witness either verify against the original
rows or transform y inversely with those factors. Never leave y unchanged
when independently scaling source rows. Compute the selected determinant
by pivoted fraction-free elimination with exact division and swap parity.
Refuse on a failed equality, unsupported uncertainty model, nonfinite
entry, malformed shape, arithmetic failure or exhausted resource budget.
Report invalid input, unverified proof and resource refusal separately.
None implies a different exact status. A rank tolerance is unnecessary.
For a measured interval containing zero and a nonzero scalar, even the
one-row equation ax = 0 admits different statuses across realizations.

Compared with a floating-point residual scan, the primal and null checks
require O(mn) arbitrary-precision operations. The minor check additionally
uses O(n³) arithmetic and O(n²) entries. This is comparable in arithmetic
count to dense LU reconstruction in the nearby unique checker, with a
different bit cost. Binary64 clearing can require up to 2098 magnitude
bits per entry. For entries below 2^B in magnitude, Hadamard bounds
a k-minor by k^(k/2) 2^(kB). Intermediate products require further
headroom. Bound dimensions, integer sizes, temporary memory and work
before decoding, allocating or multiplying. Exact proof generation can
itself cost a full elimination. No latency claim follows from operation counts.

**Recommendation.** Feasible for bounded audit cases. Keep this design
outside the production ABI until an independent integer backend, input
limits, serialization and failure policy have been qualified. The current
eta profile remains a collection of nearby existence bounds.

## Independent controls

Run `python3 reports/exact-source/fixtures.py`. The small fixture oracle
uses exact fractions and permutation expansion, with a dimension cap of
four. It accepts trusted in-memory test values only. Its cases include a
one-ulp change that changes rank, a one-ulp change that destroys consistency,
a repeated pivot, a nonsingular subsystem with an inconsistent extra row,
zero and false null witnesses, malformed and nonfinite data and a budget
refusal. The smallest positive subnormal times 2^1074 equals one exactly,
although that solution overflows binary64. Signed zero times any vector
cannot equal even the smallest nonzero right-hand side.
