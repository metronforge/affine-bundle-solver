# Strict verifier correction and stored-data replay

The [first corrected checker](https://github.com/metronforge/affine-bundle-solver/commit/a18712da78785769b759bf24eae3066cb513c46e)
precedes the [expanded tests and manuscript](https://github.com/metronforge/affine-bundle-solver/commit/93f4ef9ac342cbd8465b069fb6f39d15c1a923fe).
The base was `a3d815f9`. Its checker and candidate API sources match
[v0.5.0](https://github.com/metronforge/affine-bundle-solver/tree/9e189869b55dbe0d95adcac92c796cee708ed269).
This record covers the correction on Linux x86-64, Debian 13, GCC 14.2.0,
Python 3.12.16, NumPy 2.3.5, SciPy 1.17.0 and SciPy OpenBLAS
`libscipy_openblas-6cdc3b4a.so`. The release archive is unchanged.

## Arithmetic

For the contradictory rows in [#69](https://github.com/metronforge/affine-bundle-solver/issues/69),
the old direct call returned success with zero radius for a candidate
with two DBL_MAX components. Its first row costs DBL_MAX. One extreme
component also suffices in the tested family. With the other component
equal to one, either sign and either position triggered a false acceptance.
The five failures disappeared when unavailable intermediate bounds caused
explicit refusal.

In all four rounding modes, the corrected call returns infinity and failure.
The profile keeps mask 4, including after the DGESDD retry. The candidate
(1,1) retains mask 6 and infinite-status radius 1. The rounding and MXCSR
probes passed, and the contraction scan found zero fused instructions in
all four strict sources. The range test passed 219,070 checks. Its negative
control detected the intentional rounding leak. The UNIQUE differential
compared 1,502,768 entries without failure.

[Certificate results](certificates.json) use seed 20260813 for the original
2,271 checks. The additional 428 cases are deterministic. The oracle
reconstructs each target over rationals from the stored values, checks
witness conditions and compares squared augmented changes against squared
bounds. A refusal must return positive infinity. Required controls must
succeed.

| Construction | Accepted | Refused | Accepted with invalid proof or bound |
|---|---:|---:|---:|
| UNIQUE | 150 | 62 | 0 |
| INFINITE | 105 | 18 | 0 |
| INCONSISTENT | 70 | 23 | 0 |

These results cover sampled inputs on the stated build. Lean's theorem
continues to require valid enclosures for every use.

## Translated systems

The 8,335 orbit checks use seed 20260812. The generated JSON includes all
1,000 translations in original draw order. [Disagreements](translations.csv)
retains the 155 whose classification differs from the original. The shift
is the integer draw times two to the indicated exponent. The hash covers
row-major A followed by the stored right-hand side as little-endian binary64.
Status codes 1, 2 and 3 mean UNIQUE, INFINITE and INCONSISTENT.

| Exponent | Exact shift | Changed RHS still inconsistent | Changed RHS now compatible |
|---|---:|---:|---:|
| 30 | 35 | 0 | 0 |
| 40 | 40 | 0 | 0 |
| 50 | 5 | 35 | 0 |
| 60 | 0 | 13 | 27 |

Integer replay gives 27 correct INFINITE classifications on rank-three
systems with four unknowns. The remaining 128 disagree with the exact
stored status. They are unattributed. No per-execution cause is inferred
without row, anchor, residual, threshold, route and final-check traces.

The [154-case record](../../results/pbt_integrated_8335.json) entered Git at
`48b9fce6`. Its JSON does not identify the producing build or platform.
[Earlier review notes](../../docs/task9-validation-notes.md) document 155
at `223bd2b8` in GCC portable/native and Clang portable CI.
The [v0.5.0 qualification](../scientific-v2/qualification.md) recorded 155
in `e421993e` on a release-preparation branch based on `9c5336e1`.
It does not pin the local hardware for that count. Neither historical
result was replaced.

## Profile controls

[Fixture hashes, exact ranks and measured radii](fixtures.txt) use SHA-256
over the little-endian row-major augmented matrix. The rounded 48 by 8
product at seed 3 already gives ranks (8,9) here. The original laptop's
unperturbed arrays were unavailable for an exact rank check. The new
integer control gives (8,8), and the seed-17 mirror gives (4,4).
The five perturbations reproduce the scale bounds in the paper. Last
digits of numerical proposals are backend-dependent.

## Public contract and timing checks

On the diagonal control in [#71](https://github.com/metronforge/affine-bundle-solver/issues/71)
the default route returned deterministic UNIQUE with interval [2,2] and
zero router error. The output buffer held (1,0). The independent quotient
and the public checker both gave 0.5. The regression uses the actual buffer,
since another backend can retain the smaller direction. An all-zero
candidate with zero RHS gave zero error.

The [recorded timer](https://github.com/metronforge/affine-bundle-solver/blob/67eef1fbda6f7486357cba200f01c9f355ac854a/experiments/synthetic_bench.py#L1126-L1145)
calls `bsolve_router_meta_api`. Both archived SHA-256 checks passed. We
recomputed the two medians, the two median absolute deviations and the
ratio of comparator to router median time for all 29 rows from 11 samples per side.
All five printed timing rows matched after rounding to three decimals.
No new timings were collected.

For [#73](https://github.com/metronforge/affine-bundle-solver/issues/73),
the kernel control in #109 was retained. Both stream runs grew then
detected a contradiction. Across all 11 full-rank shifts, the thresholds
coincided. The third insertion was contradictory through exponent 30 and
redundant from 31 through 34. This control does not attribute any of the
128 discrepancies above to a particular policy decision.

## Reproduction

```sh
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
bash build.sh
python3 tests/test_verifier_adversarial.py
python3 tests/test_status_profile_semantics.py
python3 tests/pbt_certificate_equivariance.py --strict --output /tmp/certificates.json
python3 tests/pbt_equivalence_orbits.py --strict --output /tmp/orbits.json
python3 experiments/affine_translation_policy_gate.py --check-only
python3 tests/check_paper_claims.py
cmake -S . -B build -DABS_BUILD_TESTING=ON -DABS_BLAS=scipy-openblas
cmake --build build --target abs_candidate_check_test abs_infinite_fastpath_test abs_verifier_bounds_test \
  abs_unique_verifier_rows_test abs_range_rounding_test abs_range_rounding_negative
ctest --test-dir build -R 'test_candidate_check$|infinite_fastpath|verifier_bounds|unique_verifier_rows|range_rounding' --output-on-failure
```
