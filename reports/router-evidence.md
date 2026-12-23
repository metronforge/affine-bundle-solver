# Router evidence for the manuscript

These controls exercise the solver at `38010da84a64f9b40d8a281920ed1fee21b98b06`
with the public regression added in this revision. The observations are from
Linux x86-64, GCC 14.2 and SciPy OpenBLAS. BLAS used one thread throughout.
No timing or distributional claim follows from these examples.

## Rank evidence (#76)

Run from the repository root with the build dependencies installed.

```sh
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
bash build.sh
cc -std=c11 -O2 -Iinclude -frounding-math -fno-fast-math -ffp-contract=off tests/test_solve_api.c -L. -laffine_bundle_solver -lcertified_solver -Wl,-rpath,"$PWD" -lm -o /tmp/abs-solve && /tmp/abs-solve
python3 tests/test_core_rank_boundary.py
python3 tests/test_threshold_contract.py
python3 tests/test_blockprefix_guard.py
```

[The public regression](../tests/test_solve_api.c) uses the default operational
policy and all-ones right-hand sides. Counters are formation checks,
escalations and source QRCP fallbacks, in that order.

| Input and route | Counters | Deterministic output | Operational interval |
|---|---|---|---|
| Identity of order 48, direct LU via `bsolve` | 0 / 0 / 0 | UNIQUE | [48,48] |
| Three copies of (1,0), then (1,2⁻⁵⁰), `bsolve_ex` with seed 11 | 1 / 1 / 0 | INFINITE | [1,1] |

The second prefix consumes two rows and has rank one. The two remaining
rows enter the same bucket with opposite signs. Normalizing the tiny
difference gives a core QR proposal of rank two. Its formation check fails.
The fallback flag is set and the source check finds no resolved growth.
The failed proposal contributes nothing to the lower endpoint. The exact
matrix has rank two. The operational interval describes a policy decision,
and does not enclose every possible definition of rank. Neither call issues
a separately checked status certificate.

## Diagnostic controls (#79 and #80)

The following are observations from a temporary instrumented build of
[the router](../src/bsolver.c). To repeat them, enable `ABS_TAIL_DIAGNOSTICS`,
record the branch in `project_cgs2`, log prefix length, current rank and
row count at each `sketch_remainder` call, and sum the hit flags before the
first hit is consumed in each parallel window. Use zero-based coordinate
vectors, zero right-hand sides, width 1, two validation passes, scale 2,
seed 17 and full mode off. Use one OpenMP thread except for the window case.

### Screening and retries

Use 192 columns and 5,624 rows. The first 192 rows are two cycles of
e₀ through e₉₅. Append 32 copies of e₀ and 5,400 copies of e₉₆.
Run `solve_router` with two OpenMP threads and dynamic teams disabled.

The rank-96 state produced 2,048 hits in a single 2,048-row window.
Only the first caused an insertion. The other 2,047 screens were stale
and the suffix was screened again serially. Final rank was 97.

| Work | Serial | Parallel | Total |
|---|---:|---:|---:|
| Screen evaluations | 5,431 | 2,048 | 7,479 |
| Rows contributing to validation | 3,384 | 2,048 | 5,432 |

There was one guarded attempt and one increase. To isolate the other
extreme, replay `bs_insert_tail_guarded` 64 times on the saved rank-96
prefix with e₀ + 2⁻³⁶ e₉₆, tolerance 2e-10 and successive indices starting
at 192. All 64 calls returned the grey result (2), with no growth. This
is an explicit stress control. The normal tail exits on its first grey
result. A hit, a guarded attempt and an increase count different work.

### CGS2 and sketch sizes

For dimension 100 take the first r coordinate vectors as basis rows
and project (1,2,…,100) using `project_cgs2`. At r = 95 the explicit
loops ran. At r = 96 the BLAS path ran. Both zeroed exactly the leading
r entries and preserved the suffix.

| Control | Observed size |
|---|---|
| `solve_auto_qr`, four copies of e₀ in dimension 8, stall 1 | Prefix length 2, rank 1. The augmented defect is 8 and the remainder caps 13 at 2. |
| `solve_global_qr`, twelve copies of e₀ in dimension 8 | The global row count caps 2 × 9 at 12. |
| `solve_router`, 640 rows in dimension 272 | Prefix length 272, rank 4. Defect 269 gives 306 rows. At rank 60 the correction uses defect 213, hence min(306,368,243) = 243 rows. Final rank is 64. |

For the last control set row i of the prefix to e indexed by i modulo
4, append e₄ through e₆₃ once each, then fill with e₀. The branch
threshold and sketch formulas are implementation choices. Intermediate
ranks and window decisions are observations for this build.
