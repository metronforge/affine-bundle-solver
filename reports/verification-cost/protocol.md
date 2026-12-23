# Verification cost protocol for #48 and #51

Freeze before measurements. Baseline is 73c5209567cdbbc4b7db1720d09c7b73cb08f42a.
Use the corrected checker, GCC on Linux x86-64, the portable build, strict
-O2 -frounding-math -fno-fast-math -ffp-contract=off, no LTO or PGO.
Pin to CPU 0, one OpenMP, verifier and BLAS thread. Use monotonic elapsed
nanoseconds. No historical timings enter this experiment.

## Cases and comparisons

Use square orders 64, 257 and 512, including a partial vector tail.
A is unit upper triangular with every strict upper entry 1/1024.
The solution is all ones, b is the exact row sum. Supply the matrix
as packed LU with identity permutations, unit scales and L = I.
Require acceptance with zero radius and rejection of a duplicate pivot
index. Validate the quality verdict for both the solution and zero.

1. Measure the uninstrumented strict unique verification. Separately time
   the two directed row passes, finite-bound loop, rounding transitions
   and scratch allocation with diagnostic timers. Include timer overhead
   in the latter observations. Collect vectorization diagnostics and
   disassembly. Screen each hypothesis separately. A component consuming
   less than 15% of elapsed time even under instrumentation cannot justify
   a change on this evidence. Wider SIMD additionally needs compiler
   evidence of wider packed operations on the actual hot loop under the
   strict flags. Do not weaken flags, reorder, or assume width implies speed.
   PGO/LTO requires a reproducible training/build contract first.
2. Measure one default batch solve (seed 17) and 1 or 8 delayed checks
   of that same vector. Profile the repeated source norms in a separate
   diagnostic build first. If material, compare one isolated experimental
   change, reuse of downward source row norms. Include creation, ownership
   of an immutable copy of A and b, all checks and destruction. Count live
   payload bytes above the common solver and stateless row scratch.
   Bind checks to the snapshot. Read x and policy anew. Verify bitwise
   bounds and identical verdicts on original and wrong x, plus mutation,
   before timing. No cached input may enter the certificate checker.

## Decision rule

One untimed warmup per case, then nine trials per case and path. Alternate
paired order starting with baseline. Report median elapsed time and
1 − median(candidate) / median(baseline) for each cell. Keep all raw
observations. No selected repeats or outlier trimming. Stop at a missing
observation or correctness failure. Keep profiling separate from timing.
A change must save at least 15% at both larger orders on the target
workload (eight checks for reuse), with at most 3% slowdown on any cell
including a single delayed check. No pooling across shapes or workloads.

If a strict hypothesis passes screening, require the full #48 differential,
strict FP, build, sanitizer, failure, determinism, ABI and independent
review gates before recommending qualification. Otherwise stop at the
evidence for exclusion. Any numerical difference stops the reuse study.
No production integration or release changes in this PR.
