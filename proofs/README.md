# ABS proofs in Lean 4

[Proof index](INDEX.md) · [Epic #84](https://github.com/metronforge/affine-bundle-solver/issues/84) · [Proof CI](../.github/workflows/proofs.yml) · [Verification record and CI run](https://github.com/metronforge/affine-bundle-solver/issues/84#issuecomment-7975348102)

The project models rectangular real systems, including empty index types.
[ABS/System.lean](ABS/System.lean) defines the solution set, Euclidean rows and
the three exact statuses. Its trichotomy proof uses an injective real line
through two distinct solutions. The inconsistency criterion uses the orthogonal
complement of the range. [ABS/Examples.lean](ABS/Examples.lean) checks four
small systems against these definitions.

[Bundle](ABS/Bundle.lean) and [Insertion](ABS/Insertion.lean) prove the canonical
representation and exact insertion for any finite-dimensional real inner product
space. A covering list of rows connects the result to the matrix solution set.
[Screening](ABS/Screening.lean) proves monotone redundancy and deterministic
probe updates. [Translation](ABS/Translation.lean) proves the corrected
fixed-prefix bounds from [#73](https://github.com/metronforge/affine-bundle-solver/issues/73).
The canonical representative after translation uses the projected shift. A
transported solution may have a nonzero kernel component, even for a pure
kernel shift. The bounds concern one dependent row with a fixed prefix.
Attribution of individual solver outcomes requires separate traces (#74).

[Operator](ABS/Operator.lean) defines the induced Euclidean and Frobenius norms.
[TwoPass](ABS/TwoPass.lean) proves Lemma 3.3 for the computed column space.
[Provenance](ABS/Provenance.lean) proves Theorem 3.4 for exact source rank
given verified error bounds and a strict margin. [RankExamples](ABS/RankExamples.lean)
includes a counterexample at zero margin.

[Gaussian](ABS/Gaussian.lean), [ChiSquare](ABS/ChiSquare.lean) and
[ProbeLaw](ABS/ProbeLaw.lean) prove Lemma 5.1 for a fixed nonzero tangent
direction under independent standard Gaussian draws. The exact two-probe
probability comes from integrating the joint density over a disk. The proof
does not cover selection based on the same draw or the production generator.

[Cost](ABS/Cost.lean) takes the maximum relative Euclidean change of augmented
rows. A changed zero row has infinite cost. [Primal](ABS/Primal.lean) constructs
UNIQUE and INFINITE systems, and [Dual](ABS/Dual.lean) constructs INCONSISTENT
systems. [Soundness](ABS/Soundness.lean) combines the three witnesses in
Theorem 4.2. Valid enclosures are premises. The conclusion concerns a nearby
system, which can have a different status from the input. [Scaling](ABS/Scaling.lean)
covers signed rescaling on the active support. [Closure](ABS/Closure.lean)
proves the zero infima under the dimension and support hypotheses in 4.3.

[Examples](ABS/CertificateExamples.lean) include the false zero-radius case
from [#69](https://github.com/metronforge/affine-bundle-solver/issues/69).
The real bound there is strictly positive. Fixing the arithmetic and
[qualifying the IEEE 754 checker](https://github.com/metronforge/affine-bundle-solver/issues/70)
remain separate. The extension in [#82](https://github.com/metronforge/affine-bundle-solver/issues/82)
is outside this proof.

These results describe exact mathematics. Neither the operational classifier
nor the floating-point checker is verified here. Building the C library has
no Lean dependency.

## Reproduce from a clean checkout

Use Git, Python 3.10 or later, curl and [elan](https://github.com/leanprover/elan)
or the exact Lean distribution in `lean-toolchain`. Start in the repository root.

```sh
cd proofs
lean --version
lake exe cache get \
  Mathlib.Analysis.InnerProductSpace.PiL2 Mathlib.Analysis.InnerProductSpace.Dual \
  Mathlib.Analysis.SpecialFunctions.Log.Base Mathlib.Analysis.InnerProductSpace.Spectrum \
  Mathlib.LinearAlgebra.Matrix.Rank Mathlib.LinearAlgebra.Matrix.Block \
  Mathlib.Probability.Distributions.Gaussian.Real Mathlib.Analysis.SpecialFunctions.PolarCoord \
  Mathlib.MeasureTheory.Integral.IntervalIntegral.FundThmCalculus
lake build
lake env python3 check/check.py --final
lake env python3 check/test_audit.py
git diff --exit-code -- lean-toolchain lake-manifest.json
```

The cache command fetches compiled dependencies for the imported Mathlib
modules. The default target builds `ABS.lean` and its imports. Keep the lockfile
under version control. Run `lake update` only for an intentional dependency
change. A Lean upgrade also requires updating the matching archive digest in CI.

## Add a proof

1. Add a module under `ABS/` in the `ABS` namespace. Import the smallest
   suitable dependencies. Import the module directly or transitively from
   `ABS.lean`. Extend the CI cache command if the new imports need more of Mathlib.
2. Run `lake build` and compare the actual Lean statement with the cited
   manuscript, including dimensions, quantifiers, conventions and hypotheses.
   Keep unfinished entries pending in the index. No placeholder proof is needed.
3. For a completed entry replace the dashes in the index with the fully qualified
   declaration name and a provisional type key, and change the state to
   `checked`. Run the audit. Review the reported signature and record its
   observed key only after verifying the correspondence. The key binds the row,
   declaration, kind and Lean type hash. It detects accidental drift. Human
   review of the mathematical statement remains essential.
4. Rerun the checks above. When updating the manuscript baseline, review the
   references and record the source commit and SHA-256 of `paper.tex`.

## What the audit checks

The audit checks the signatures of completed manuscript claims and their indexed
results in the foundations, geometry, rank, screening, certificate and closure sections. It compares
the local Lean sources against the modules imported by `ABS` in the built
environment. The audit script itself lives outside that
library. It walks each project constant and its dependencies with Lean's
`#print axioms` traversal, including private helpers. Only `propext`,
`Classical.choice` and `Quot.sound` are allowed. A project axiom or
`sorryAx` from a placeholder fails the job. The negative controls use
temporary files and check the actual rejection reasons.

CI runs `lake env python3 check/check.py --final` for changes to the proofs,
workflow or manuscript. This requires every
manuscript entry to be checked and the current manuscript digest to match.
Use the default mode locally to inspect a work in progress.
