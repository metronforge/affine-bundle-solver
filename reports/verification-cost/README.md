# Strict verification and staged candidate checks

[Protocol frozen before measurement](https://github.com/metronforge/affine-bundle-solver/blob/68badc439df465d71540cd9584fdc01f42b100a9/reports/verification-cost/protocol.md)
on the corrected solver with the batch API at `73c52095`. The measurements
support keeping both production paths unchanged on this workload.

## Strict verification (#48)

The first column of timings below uses the uninstrumented library.
Percentages are medians of per-trial shares in a separate instrumented
run. They include clock overhead. Other work includes source scans,
directed norms, residuals, worker setup and the final reduction.

| Order | Unique verification, median ns | Two row passes | Finite-bound loop | Rounding calls | malloc calls |
|---:|---:|---:|---:|---:|---:|
| 64 | 142545 | 32.22% | 6.25% | 15.96% | 0.06% |
| 257 | 6596899 | 71.92% | 3.32% | 2.30% | 0.02% |
| 512 | 47254419 | 86.54% | 2.15% | 0.63% | <0.01% |

- **Wider dispatch.** The directed passes dominate at larger orders.
  GCC 14.2 reports no vector type at line 247 under all three target
  settings. The portable loop uses scalar mulsd/addsd and both v3 and
  v4 use scalar vmulsd/vaddsd. Dispatch among those generated versions
  has no wider packed loop to select. Explicit SIMD remains untested and
  would require a new implementation and full arithmetic qualification.
- **Fewer rounding calls.** The share including instrumentation exceeds
  15% only at 64. At 257 and 512 even eliminating that entire measured
  component falls short. Batching would also require preserving each
  accumulator's direction and order.
- **Branchless finite checks.** Even the full interval conversion and
  validation loop is below the threshold. Removing checks would break
  the overflow refusal contract.
- **Scratch reuse.** Allocation calls contribute below 0.1% at each
  order. Pooling would change lifetime and allocation-failure behavior.
- **PGO or LTO.** No pinned training/holdout and cross-toolchain
  qualification for the rounding boundaries is available in this study.
  Neither was enabled.

No strict candidate passed screening for timing. No verdict, generated
proof, compiler flag or production source changed. These observations
do not bound what a separately qualified hand-vectorized kernel could do.

## Reusing source row norms (#51)

Recomputing downward source norms consumed 49.43%, 48.96% and 45.72%
of diagnostic candidate-check time at orders 64, 257 and 512.
The isolated prototype therefore stores just those norms alongside
a private source snapshot. Both paths include one solve. The snapshot
path pays for construction, copying and destruction within each trial.
Positive savings indicate a smaller median elapsed time.

| Order | Checks | Stateless ns | Snapshot ns | Savings | Extra live payload, bytes |
|---:|---:|---:|---:|---:|---:|
| 64 | 1 | 85609 | 88784 | −3.71% | 33792 |
| 64 | 8 | 468466 | 292580 | 37.55% | 33792 |
| 257 | 1 | 1689756 | 2258563 | −33.66% | 532504 |
| 257 | 8 | 9827707 | 5899036 | 39.98% | 532504 |
| 512 | 1 | 8666830 | 9812242 | −13.22% | 2105344 |
| 512 | 8 | 35980318 | 23589132 | 34.44% | 2105344 |

All eight-check cases clear the material-gain threshold. All one-check
cases miss the 3% non-regression requirement. Stop here. The table
counts 8(n² + 2n) extra payload bytes, excluding allocator overhead,
the shared input arrays and the common row scratch. It does not measure RSS.

The experiment is serial, with a single live snapshot. It checks fresh
candidate values and policy against that snapshot, even after caller
mutation. Bounds agreed bit for bit on the solved and zero vectors and
verdicts agreed. A changed source requires a new snapshot. The prototype
frees it after the last check and aborts on allocation or environment
failure. A public context would require explicit ownership, isolation
between callers, a stable arithmetic environment and recoverable refusal
on creation failure. No result or intermediate is supplied to a certificate
verifier. The existing stateless API retains its resource errors.

## Reproduction

Linux x86-64, AMD EPYC 9V74 virtual CPU, Debian GCC 14.2.0, GNU objdump
2.44 and SciPy OpenBLAS. The portable build passed the rounding,
MXCSR and contraction checks. The virtual host can introduce scheduling
noise. Conclusions are restricted to the registered inputs and medians.
Trial −1 is warmup. All observations, assembly and compiler remarks are
in [raw](raw). The profile and timing scripts use separate executables.

```sh
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 ABS_CERT_UNIQUE_THREADS=1
ARCH_FLAGS='' bash build.sh
d=reports/verification-cost
out=$(mktemp -d)
bash "$d/profile.sh" "$out"
bash "$d/time.sh" "$out"
python3 "$d/summary.py" "$out"
python3 "$d/summary.py"    # committed observations
```

The scripts require CPU 0 in the allowed affinity mask. They generate
diagnostic sources in temporary directories and never overwrite the
library. The timing executable uses the installed stateless entry point
from the local build and a private experimental copy of the same check
with the single row-norm expression replaced.
