# The API, without the manuscript

This document is written for someone who has not read `paper.tex` and wants to
call the library correctly. It covers what each entry point promises, what the
return values mean, and — the part that is easy to get wrong — what they do
*not* mean.

The following headers make up the public interface. Everything in `src/` is internal,
including `formation_guard.h`, whose symbols are visible in the fast library
only because that library is linked from strictly and loosely compiled objects
together.

| Header | Layer | Compiled with |
|---|---|---|
| `<affine_bundle/router.h>` | fast classification, untrusted | `-ffast-math` |
| `<affine_bundle/stream.h>` | incremental classification, untrusted | `-ffast-math` |
| `<affine_bundle/solve.h>` | numerical solution plus operational evidence | strict driver over the fast router and LAPACK |
| `<affine_bundle/candidate_check.h>` | caller-supplied candidate quality | `-frounding-math -fno-fast-math` |
| `<affine_bundle/certified_api.h>`, `<affine_bundle/status_certificate.h>` | proof objects and verifier, trusted | `-frounding-math -fno-fast-math` |

---

## 1. The question the library answers

Given a dense real system `Ax = b` with no assumption of consistency, full
rank, or uniqueness, the library answers **which of those it can establish**,
and hands back an object that can be checked independently of how it was
found.

The public operations deliberately answer different questions. `bsolve`
computes a numerical candidate and operational classification;
`abs_check_candidate` evaluates the quality of a concrete candidate; and
`bs_certify_candidate` attempts stronger nearby-system evidence. The legacy
combined APIs remain available for compatible existing clients.

## 2. Solve, check, and optionally certify

Operation is selected by the function called, not by a mode value:

```c
#include <affine_bundle/solve.h>
#include <affine_bundle/candidate_check.h>
#include <affine_bundle/certified_api.h>

BSSolveResultV1 solved;
BSCandidateCheckResultV1 checked;
BSCertificateResultV1 certified;
BSOperationalPolicyV1 policy;
double x[N];

bs_default_operational_policy(&policy);
bs_init_solve_result(&solved);
int solve_rc = bsolve(A, b, M, N, &policy, x, &solved);
if (solve_rc != BS_SOLVE_OK) {
    /* No successful numerical solve was produced. */
}

/* x may be used, stored, or replaced by a candidate from another source. */

bs_init_candidate_check_result(&checked);
int check_rc = abs_check_candidate(A, b, x, M, N, &policy, &checked);
if (check_rc == BS_CANDIDATE_CHECK_OK) {
    /* checked.verdict and its bounds are valid evidence about this x. */
}

bs_init_certificate_result(&certified);
int certify_rc = bs_certify_candidate(A, b, x, M, N, &certified);
if (certify_rc == BS_CERTIFY_OK) {
    /* certified.nearby_status_mask describes accepted nearby profiles. */
}
```

`bs_default_operational_policy` selects the unchanged defaults: dependence
`1e-13`, growth `1e-9`, compatibility `2e-10`, and quality `1e-14`.

### Numerical solve

`bsolve` writes a least-squares/minimum-norm candidate to caller-owned `x` and
returns operational information in `BSSolveResultV1`. The result is the same
versioned layout as `BSOperationalResultV1`, because the meanings are
identical. A successful solve does **not** imply that candidate checking or
nearby-system certification was performed.

Both solve entry points check every DGELSY component before publishing the
candidate. A nonfinite component gives `BS_SOLVE_NUMERICAL_FAILURE` and
zeros the output vector. The operational diagnostics remain available.

Most callers should use `bsolve`. It selects the documented router defaults:
sketch width `1`, verification passes `2`, acceptance scale `2`, and
deterministic seed `17`.

Call `bsolve_ex` only when one solve needs explicit router or reproducibility
controls:

```c
BSSolveOptionsV1 options;

bs_default_solve_options(&options);
options.seed = 12345ULL;
int solve_rc = bsolve_ex(A, b, M, N, &options, &policy, x, &solved);
```

`bsolve_ex` requires non-NULL options. `bs_default_solve_options` reproduces
`bsolve` exactly. `BSSolveOptionsV1` configures how the numerical solve is
executed; operational thresholds remain in `BSOperationalPolicyV1`, where
they define what the reported criteria mean. A non-default operational policy
selects the existing deterministic source-QRCP policy route; solve options are
still validated there, but its randomized-router controls do not affect that
route.

The legacy router's `full` parameter is absent from both new solve entry
points and from `BSSolveOptionsV1`. Normal routing no longer uses it
meaningfully; the released router symbols retain it only for ABI
compatibility, and the new solve implementation supplies compatibility value
zero internally.

### Candidate quality

`abs_check_candidate(A,b,x,...)` is stateless and accepts any finite candidate:
one returned by `bsolve`, loaded from storage, or produced by another solver.
It does not route or solve. It reports rigorous upper bounds for maximum
absolute residual and row-wise mixed-2-norm backward error.

The execution return and mathematical result are separate:

| Candidate verdict | Meaning |
|---|---|
| `BS_CANDIDATE_WITHIN_QUALITY_BOUND` | the mixed backward-error upper bound is at most `policy.quality_threshold` |
| `BS_CANDIDATE_NOT_ESTABLISHED` | that quality was not established; this is not proof that `x` is invalid |
| `BS_CANDIDATE_BOUND_UNAVAILABLE` | a required rigorous bound could not be represented |

A nonzero execution return means that no valid requested candidate evidence
was produced. In particular, invalid or non-finite input is an execution
error, not `NOT_ESTABLISHED`.

### Returning the batch route vector

Use `bsolve_router_candidate_api(A,b,xt,m,n,seed,out,x,x_capacity)`
to capture the exact vector used by the default batch route. It executes
the router once with width 1, two validation passes, scale 2 and full
mode off. It copies the vector before freeing route storage. A successful
repair replaces the provisional vector. The legacy 11 metadata fields
and their thresholds are unchanged. The optional reference `xt` affects
only `RELX`. The separate `bsolve` interface still reconstructs its own
least-squares candidate.

Use caller-owned, disjoint outputs of 11 and at least `n` doubles,
respectively, separate from all inputs. No storage is retained. Serialize
calls under the legacy router contract. Check the return value before
reading the vector.

| Return | Outputs |
|---|---|
| `ABS_BATCH_INVALID` | Invalid required pointer, shape or capacity. Both outputs untouched. |
| `ABS_BATCH_CANDIDATE` | Finite route vector for UNIQUE or INFINITE. Only deterministic UNIQUE carries the quality bound. |
| `ABS_BATCH_NO_CANDIDATE` | Metadata remains available. The first n vector slots are NaNs for INCONSISTENT, UNDECIDABLE, FAIL or an unavailable finite vector. |

A router resource refusal or nonfinite source produces FAIL. For a
delayed check, preserve the same source and returned vector, then pass
them to `abs_check_candidate` or `bs_certify_candidate`. No internal
router bound enters either check.

### Candidate-based nearby certification

`bs_certify_candidate(A,b,x,...)` attempts the established nearby unique,
infinite, and inconsistent profiles, using the supplied `x` in the
candidate-dependent witnesses. It neither calls the router nor reconstructs
`x` with a solver. Successful execution may still return an empty acceptance
mask; operation success never fabricates certificate acceptance.

The caller owns finite A, b and x for the duration of the call. Initialize
the result with `bs_init_certificate_result`. The unique construction
attaches a factorization to the given x. The infinite construction also
needs a nonzero null direction. The inconsistency construction uses an
independent left witness and is insensitive to the value of a valid x.
Inspect per-type generator and verifier codes on success. Invalid input
and allocation refusal return distinct errors. A failed candidate quality
check can coexist with acceptance for a more distant system.

The resulting finite eta values retain the existing meaning: independently
verified upper bounds on the distance to an exact **nearby** system of the
corresponding type. They are not proof of the exact status of the original
finite `A,b`; `exact_source_status` therefore remains `UNKNOWN` with
verification `NOT_VERIFIED`.

All three new result contracts use `struct_size`. Initialize them with their
`bs_init_*` function. `BSSolveOptionsV1` follows the same discipline through
`bs_default_solve_options`. An undersized structure is rejected; a known V1
prefix in a larger future structure is accepted without reading or writing
trailing bytes.

---

## 3. Two layers, and why the separation is load-bearing

The **router** is fast and untrusted. It proposes a classification. Nothing it
computes is evidence of anything. It is compiled with `-ffast-math`, under
which the compiler may reassociate arithmetic and fold `isfinite()` to a
constant — which it does, which is why the router's non-finite input check is
a bit-pattern test on the exponent field rather than a call to `isfinite`.

The **checker** is slow and trusted. It recomputes every bound from the source
data under directed rounding and owns every radius it reports. It never reads
a number the router produced.

Strict evidence requires gradual underflow throughout the call. Each direct
verifier and each UNIQUE worker checks its own control register before
computing bounds. x86 FTZ or DAZ and AArch64 FZ, AH or FIZ prevent that
thread from establishing evidence. Direct verification then returns a
nonzero code and an infinite radius. On a flushing caller thread,
`abs_check_candidate` and `bs_certify_candidate` return their respective
numerical-failure codes and leave evidence unavailable. The application
retains control of its floating-point mode.

A verifier that cannot allocate scratch returns `BS_VERIFY_ALLOCATION_FAILURE`.
This includes the permutation check and per-worker reconstruction buffers.
`bs_certify_candidate` propagates the refusal as `BS_CERTIFY_ALLOCATION_FAILURE`
and clears every partial profile, even if another witness succeeded.

A change that lets a router output feed a certificate is a change to the
soundness argument of the library, not an optimisation. This is the one
invariant to preserve when modifying anything here.

---

## 4. The status model

All router labels are operational under a finite-precision policy. The status
table describes mathematical intuition within that policy, not exact-source
theorems. Legacy calls use DEFAULT. The [policy API](operational-policy.md) exposes
four per-call values and reports exact-source UNKNOWN / NOT_VERIFIED. The three
thresholds below are DEFAULT rank/quality values; compatibility is separately
2e-10. Nearby proof acceptance does not establish exact-source status.

Five statuses, reported in `out[ABS_OUT_STATUS]`.

| Status | Value | What it asserts |
|---|---|---|
| `ABS_STATUS_UNIQUE` | 1 | the solution set is a single point |
| `ABS_STATUS_INFINITE` | 2 | consistent, solution set of dimension > 0 |
| `ABS_STATUS_INCONSISTENT` | 3 | no solution exists |
| `ABS_STATUS_FAIL` | 4 | **nothing about the data** — a refusal on resource grounds |
| `ABS_STATUS_UNDECIDABLE` | 5 | the data sits too close to a rank transition for a point answer |

### `FAIL` and `UNDECIDABLE` are opposite kinds of statement

This is the distinction the whole design rests on, and the one most likely to
be collapsed by a caller writing `if (status >= 4) goto error;`.

`FAIL` means the library ran out of a resource. There may well be a unique
solution; the library is not saying otherwise. The rank fields carry no
information and must not be read.

`UNDECIDABLE` means that the numerical policy withheld a point status.
Read the operational interval in `out[ABS_OUT_RANK_LO]` and
`out[ABS_OUT_RANK_HI]`. A grey rank decision can leave different endpoints.
A failed quality test can leave the same rank at both ends.
If mandatory source arbitration runs out of resources, the router reports
`FAIL` and withholds the provisional prefix rank. Each new call clears the
calling thread's diagnostics, including calls rejected at input validation.

Before `v0.4.0` both mapped onto the value 4 in `out[0]` and the raw class had
to be read from `out[9]`. The two fields now agree; `out[9]` is retained only
so that callers written against the old behaviour keep working.

### Certainty

`out[ABS_OUT_CERTAINTY]` reports how the status was reached:

- `ABS_CERTAINTY_DETERMINISTIC` (1) — acceptance rests on deterministic checks. Random proposals can precede them.
- `ABS_CERTAINTY_RANDOMISED` (2) — a randomised acceptance was used, and the
  rank interval widens to `[rank, min(m, n)]` to reflect it.
- `ABS_CERTAINTY_NONE` (3) — `FAIL` or `UNDECIDABLE`.

A randomized rank-deficient acceptance leaves room for a missing
direction. A later deterministic source check can resolve that uncertainty.

---

## 5. Reading the output vector

`bsolve_router_meta_api` writes `ABS_OUT_LEN` = 11 doubles. Fields carry
information only in the cases noted.

| Index | Name | Valid when |
|---|---|---|
| 0 | `ABS_OUT_STATUS` | always |
| 1 | `ABS_OUT_CERTAINTY` | always |
| 2 | `ABS_OUT_RANK` | point rank; meaningless on `FAIL`; on `UNDECIDABLE` the interval, not this field, is the answer |
| 3, 4 | `ABS_OUT_RANK_LO`, `ABS_OUT_RANK_HI` | the operational rank interval under the selected policy, unavailable on `FAIL` |
| 5 | `ABS_OUT_RELRES` | relative residual; `NaN` on `FAIL`/`UNDECIDABLE`. On `INCONSISTENT` it is a diagnostic, **not** a solution error — there is no solution |
| 6 | `ABS_OUT_RELX` | error against the reference `xt`; `NaN` for `INCONSISTENT`, `FAIL`, `UNDECIDABLE` |
| 7 | `ABS_OUT_SECONDS` | wall clock. Not reproducible. **Every build-to-build comparison must exclude this field** |
| 8 | `ABS_OUT_FALLBACK` | internal escalation indicator |
| 9 | `ABS_OUT_CLS` | raw class; equal to field 0; compatibility only |
| 10 | `ABS_OUT_BERR` | rowwise mixed-norm backward error; finite only for a deterministic `UNIQUE` |

`xt` is optional and feeds field 6 only. Pass `NULL` when there is no
reference solution.

On the legacy router APIs, `sp`, `qv` and `alpha` select sketch width, verification passes and
acceptance scale; `(1, 2, 2)` is what the manuscript reports and what the
test batteries use. The new `bsolve` applies those defaults internally, while
`bsolve_ex` gives them descriptive names in `BSSolveOptionsV1`. The field
`acceptance_scale` supplies `alpha` in the global sketch size
`max(1, min(m, alpha*(n+1)))`. Prefix-remainder and correction sketches
use the current augmented defect `n+1-r` and the remaining row count.

`full` is accepted and ignored by the legacy router APIs. It once selected a deterministic pass over
the whole source system instead of the randomised closure check. Every route
the router selects now does source-derived rank arbitration by itself where
the evidence requires it, so the choice is no longer the caller's; only the
embedded benchmark route still reads the flag. The parameter stays in the
signature because those entry points are exported. It is intentionally absent
from `bsolve`, `bsolve_ex`, and `BSSolveOptionsV1`. Passing 1 to a legacy
router does not buy a stricter answer, and passing 0 does not lose one.

**Non-finite entries** in `A` or `b` are rejected at the API boundary and
produce `FAIL`, with rank and residual carrying nothing.

**Not thread safe.** The diagnostic accessors (`bsolve_last_*`,
`bsolve_fg_counters_api`) read state left by the most recent call on any
thread.

---

## 6. The three thresholds

These are published in `router.h` because they are what a classification
*means*, not because they are convenient to expose.

```
ABS_DEPENDENCE_THRESHOLD  1e-13
ABS_GROWTH_THRESHOLD      1e-9
ABS_QUALITY_THRESHOLD     1e-14
```

### Dependence and growth decide the rank

Every routine that asks whether a direction is present in the row space builds
an a-posteriori interval for the distance and compares it against both
numbers:

- interval entirely **above** the growth threshold → the direction is present,
  the rank grows;
- interval entirely **below** the dependence threshold → the direction is
  absent, the row is dependent;
- otherwise → neither was established. This is where `UNDECIDABLE` comes from
  and where the streaming API defers a row.

The distances are measured on **row-normalised** data, so the thresholds are
scale-free: multiplying a row by a constant does not move it across them. This
is tested rather than assumed (`tests/test_threshold_contract.py`), because it
is the difference between a threshold that means something about the data and
one that means something about the units the data arrived in.

### Interpreting the operational rank interval

The interval describes the numerical route under the selected policy.
A lower bound on the exact rank of the stored source, a singular-value
count at a chosen relative cutoff and these two fields answer different
questions. For example, a small positive second diagonal can give exact
rank two and only one singular value above a chosen cutoff.

- Direct LU and full guarded prefixes can close on the source rows alone.
  A successful direct LU exit can have zero formation checks.
- A compressed rank is a proposal. Using rounded sketch, validation or
  correction rows to promote rank requires verified formation and
  factorization bounds. A failed check cannot authorize an increase.
  The router can check closure at the existing rank, try a source
  factorization or defer. Theorem 3.4 gives an exact source-rank lower
  bound under its hypotheses. A numerical cutoff needs a separation bound.
- On the normalized source QRCP path, count absolute diagonal entries
  above the growth threshold and at least the dependence threshold for
  the initial lower and upper endpoints. If the selected rows fail
  verification the supported lower endpoint can shrink.
- For an unresolved default result, the metadata prefer the available
  source interval, then the core interval, then the reported rank twice.
  Core SVD bands are separate from the source QRCP thresholds.
  A deterministic point result reports its operational rank twice.
  The randomized rule appears under [Certainty](#certainty).

The three `formation_guard_counters` entries count guard checks,
escalations and source QRCP calls during the operation. They describe
execution. The separate witness verifier in Theorem 4.2 bounds the
perturbation to a nearby system under valid arithmetic enclosures.
See [the route controls](../reports/router-evidence.md).

### Quality decides whether `UNIQUE` keeps its witness

After the router finds its internal witness, the rowwise mixed-2-norm backward error

```
berr = max over rows i of   |a_i . x - b_i| / ( |b_i| + ||a_i||_2 * ||x||_2 )
```

is compared against `ABS_QUALITY_THRESHOLD`. A zero numerator and zero
denominator contribute zero. Positive denominators retain their actual
scale, including subnormal values. For extreme magnitudes the router
uses normalized source QRCP and compares residuals and denominators in a
common power-of-two frame. If individual products exceed binary64 range,
cancellation alone cannot establish a usable witness.

Above the threshold, the router does not
return `UNIQUE`: it retries through the trusted source-QRCP backend, and if
that still cannot produce an acceptable witness the status becomes
`UNDECIDABLE`. So a `UNIQUE` that fails on quality is reported as a refusal to
decide, never as a poor `UNIQUE`.

The contract this gives a caller:

```
status == ABS_STATUS_UNIQUE
  && certainty == ABS_CERTAINTY_DETERMINISTIC
  && isfinite(out[ABS_OUT_BERR])
implies  out[ABS_OUT_BERR] <= ABS_QUALITY_THRESHOLD
```

This is a statement about the **witness**, not about the distance to a nearby
exact system. Those distances are the η profile of section 7 and are bounded
by a different mechanism.

### What does not follow from their being public

They are not tolerances a caller passes in. Changing them changes what a
classification asserts; a build that alters them is a different library with
the same name. Use `abs_thresholds()` and `abs_quality_threshold()` to read
what the loaded library was built with — if those disagree with the macros,
the header and the shared object are from different builds.

---

## 7. Certificates and the η profile

`bsolve_certified_api` runs the router and then, **independently of what the
router chose**, attempts all three proof-object types: unique, infinite,
inconsistent. Each is generated, then handed to a verifier that recomputes its
bound from `A` and `b` under directed rounding.

### What η is

`eta_unique`, `eta_infinite`, `eta_inconsistent` are **upper bounds on the
distance to a nearby exact system of that type**. A finite value means the
corresponding proof object was independently accepted; the initial value is
`+INFINITY` and stays there if it was not.

`accepted_status_mask` carries the same information as bits: 1 unique,
2 infinite, 4 inconsistent.

### What η is not

**Not a confidence score, and `argmin` is not a classification rule.** The
three exact status sets are not topologically separated. At a consistent
rank-deficient point all three distances vanish simultaneously, so an argmin
there is selecting noise. Several η can be finite at once, and when they are,
each is a true statement about a *different* nearby system — not competing
estimates of one truth.

This is precisely why the library returns a classification with a certificate
instead of returning the nearest type, and why `UNDECIDABLE` exists as an
outcome rather than being resolved by taking a minimum.

### The compatibility projection

`certified_status` and `eta_status` are a projection of the profile onto the
type the router happened to propose:

- `certified_status` is `0` when the router-selected proof object was **not**
  accepted — not an error code, just the absence of an acceptance;
- `eta_status` is `+INFINITY` in that case.

They are conveniences for callers written before the profile existed. The
router-independent fields are the primary semantics; prefer them.

### `eta_x` is not part of the η family

The deterministic UNIQUE gate tests the router's internal witness
`x_route`. Its diagnostic `router_meta[10]` (`ABS_OUT_BERR`) is copied
to the legacy `eta_x` field and is NaN outside deterministic UNIQUE.
The router's residual and reference diagnostics also belong to the route.
None of these fields bounds the error of a separately reconstructed vector.

`bsolve` and `bsolve_ex` return `x_out` via a separate DGELSY call on
the original scale with `rcond = 1e-12`. To check this vector, pass the
returned buffer to `abs_check_candidate`. Both outward bounds and the
quality verdict refer to that supplied vector. A row contributes zero
when its residual and denominator both vanish, including `x = 0` and
`b[i] = 0`. The nearby-status profile addresses a separate question.

For `A = diag(1, 2^-50)` and `b = (1, 2^-50)` the router can retain both
directions after normalization and report zero error. If DGELSY returns
`(1, 0)`, the second row gives mixed error `1/2`. Candidate selection can
depend on the backend. See [the public regression](../tests/test_candidate_check.c).

### Generator and verifier codes

`*_generator_code` and `*_verifier_code` are zero when the step succeeded and
nonzero otherwise. The nonzero values are diagnostics for reading the source,
not a stable enumeration; treat any nonzero as "this type was not accepted"
and do not branch on the specific value.

### Verifying a witness directly

`status_certificate.h` exposes the verifier without the driver:
`bs_verify_unique`, `bs_verify_infinite`, `bs_verify_inconsistent` return `0`
**only** when the object is accepted, and write the radius they own. For the
inconsistent case, `ytb_lo`/`ytb_hi` bound a positive power-of-two
normalisation of `yᵀb`; their **sign**, not their magnitude, is the certified
diagnostic. Witnesses are freed with the matching `bs_*_witness_free`.

---

## 8. Incremental classification

`stream.h` keeps the affine bundle as persistent state, costing `O(n·r)` per
row rather than the `O(m)` per row a caller pays by re-running the batch
router on each growing prefix.

```c
ABSStream *s = abs_stream_create(n);      /* NULL on bad n or allocation failure */
int rc = abs_stream_insert(s, row, rhs);
abs_stream_status(s, out);                /* out has the router.h layout */
abs_stream_destroy(s);
```

`abs_stream_create` allocates O(n) state and reusable insertion scratch.  The
row-major basis grows geometrically with independent rows and occupies O(n·r)
at rank r.  A constructor failure returns `NULL`; a later basis-growth failure
is distinct and leaves the row retryable.

| Insert code | Value | Meaning |
|---|---|---|
| `ABS_INSERT_ABSORB` | 0 | dependent and compatible; state unchanged apart from bookkeeping |
| `ABS_INSERT_GROW` | 1 | the row enlarged the row space |
| `ABS_INSERT_DEFER` | 2 | neither could be established; the row is **not** in the state and the stream stays open |
| `ABS_INSERT_CONTRA` | −1 | the row contradicts the accumulated system; the stream is now **closed** |
| `ABS_INSERT_EINVAL` | −2 | null argument or non-finite entry; nothing asserted, state unchanged |
| `ABS_INSERT_ENOMEM` | −3 | basis growth failed; row not counted, state unchanged, retry allowed |

Three properties worth knowing before designing around this:

**Deferral keeps the stream open.** A row can fall between the two rank
thresholds or require an unrepresentable normalized right-hand side or
solution update. In either case the stream counts one deferred row and
retains the previous basis and candidate. The rank becomes the interval `[r, r + deferred]`
capped at `n`, and the status becomes `UNDECIDABLE`. Both ends are sound: the
inserted rows are a subset of the rows seen, so their rank is a lower bound,
and `d` deferred rows can raise the rank by at most `d`.

With any row deferred the status is `UNDECIDABLE` **even when `r == n`**. A
deferred row is unresolved in both directions at once — it may have been
independent, and it may have been contradictory — so neither the rank nor the
consistency of the whole set has been established.

**Order matters.** Two permutations of the same rows can land on opposite
sides of a threshold, and a row deferred early may have been resolvable later.
This is a property of incremental classification, not of this implementation.
A caller needing an order-independent answer wants the batch router.

**After closure the counts stop.** A row offered to a closed stream is
rejected without being examined and does not count as processed, so
`abs_stream_counts` stops advancing while the caller may keep offering rows.
Compare against your own count if you need to know where the stream stopped
looking.

`abs_stream_status` fills status, certainty, rank, both interval ends and the
raw class; sets `ABS_OUT_RELRES`, `ABS_OUT_RELX` and `ABS_OUT_BERR` to `NaN`,
because a residual needs the whole system, which a stream does not retain; and
sets `ABS_OUT_SECONDS` to zero. `abs_stream_solution` writes `x` and returns 1
only when the stream is open with no deferred row.

**A stream answer is router-grade.** "Certified" in this context means the
decision carries an interval and a region of refusal. It does not mean the
strict floating-point contract: this code lives in the fast library. Proof
objects need the whole system at once and have no incremental form.

**One stream, one thread.**

---

## 9. Guarantees, and where they stop

What is guaranteed:

- The classification returned is the one the documented thresholds imply for
  the data as given, with `UNDECIDABLE` returned in preference to a point
  answer the thresholds do not support.
- A finite η means a verifier that reads only `A`, `b` and the witness
  accepted that witness under directed rounding.
- A deterministic `UNIQUE` with finite `berr` satisfies the quality bound for `x_route`.
- `FAIL` asserts nothing about the data, and no resource failure is ever
  converted into a status verdict.

What is not:

- **η magnitudes are platform-dependent** at machine scale — the same system
  yields values differing in the last digits across machines and BLAS builds.
  Structural claims (counts, statuses, acceptance masks) are exact and
  reproducible; measured radii are not. `tests/check_paper_claims.py` keeps
  the two apart on purpose.
- **The rounding contract rests on `-frounding-math`.** GCC silently ignores
  `#pragma STDC FENV_ACCESS`. Compiler-independent closure would need
  validated interval arithmetic or a formally verified checker. The strict
  layer is a research prototype in this specific sense.
- **Property-based testing falsifies; it does not prove.** The batteries
  (8 335 and 2 271 checks) rule out large classes of implementation error and
  are not a substitute for the manuscript's argument.
- **Resource failure is not numerical uncertainty.** Checked batch allocation
  failures return `FAIL`; stream basis-growth failure returns
  `ABS_INSERT_ENOMEM` without changing the rank or row count.  The allocation
  audit reports zero unchecked sites on library paths; see
  [`task8-allocation-checks.md`](task8-allocation-checks.md).
- **This is a dense solver.** Sparse problems need a different implementation.

Performance is not a guarantee of this API and is deliberately not summarised
here. Where the method is fast, where it is at parity and where it is far
slower is a measured question, kept in
[`benchmark-findings.md`](benchmark-findings.md) and
[`suitesparse-findings.md`](suitesparse-findings.md) with the harness that
produces each number.

---

## 10. A minimal legacy router call

```c
#include <affine_bundle/router.h>

double out[ABS_OUT_LEN];
bsolve_router_meta_api(A, b, NULL, m, n, 1, 2, 2, 0ULL, 0, out);

switch ((int)out[ABS_OUT_STATUS]) {
case ABS_STATUS_UNIQUE:
    /* a solution exists and is unique.  out[ABS_OUT_BERR] is bounded by
       ABS_QUALITY_THRESHOLD when certainty is DETERMINISTIC. */
    break;
case ABS_STATUS_INFINITE:
case ABS_STATUS_INCONSISTENT:
    /* rank and rank interval are meaningful */
    break;
case ABS_STATUS_UNDECIDABLE:
    /* a result: read [out[ABS_OUT_RANK_LO], out[ABS_OUT_RANK_HI]].
       Do not read out[ABS_OUT_RANK]. */
    break;
case ABS_STATUS_FAIL:
    /* not a statement about the data.  Read nothing else. */
    break;
}
```

Working programs are in `examples/`: `classify.c` for the status model,
`certify.c` for the η profile, `streaming.c` for incremental use. They link
only against the installed interface and never see `src/`.

---

## 11. Exported but not public

The library also exports `bsolve_fast_api`, `bsolve_auto_api`,
`bsolve_auto_qr_api`, `bsolve_block_api`, `bsolve_global_api`,
`bsolve_global_qr_api`, `bsolve_lapack_api`, `bsolve_seq_api` and
`bsolver_bench_embedded_main`.  The first two of the `global` pair are the
same route: `bsolve_global_api` forwards to `bsolve_global_qr_api`. These are individual routes and a benchmark
driver called from the manuscript's Python scripts. They run one strategy and
report what it produced; they do not classify, and they are deliberately
declared in no header. Presence in the dynamic symbol table is not the same as
being public API.

The same applies to the `fg_*` primitives of the formation guard.
