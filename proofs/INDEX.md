# Proof index

[Reviewed manuscript at 1df77461](https://github.com/metronforge/affine-bundle-solver/blob/1df77461faf407320dab200d025fa846b2151502/paper.tex) · [Epic #84](https://github.com/metronforge/affine-bundle-solver/issues/84)

Manuscript SHA-256 `bfe8cde988ab00d71e62e3ae2b8c7aa93703f04289ee6c5560064164870ebf3d`

The foundation uses finite row and column types, real scalars and Euclidean norms.
It admits empty dimensions. The second table tracks the paper separately.
The type key records the reviewed declaration and its elaborated signature for the pinned Lean version.

## Checked foundations

| Key | Status | Declaration | Type key | Scope and hypotheses | Work |
|---|---|---|---|---|---|
| zero | checked | `ABS.System.zero_equations` | 8ad82ea7a6a9 | Zero matrix and zero right-hand side give the full solution set. | [#85](https://github.com/metronforge/affine-bundle-solver/issues/85) |
| rows | checked | `ABS.System.mem_solutions_iff` | 97138983b5d9 | All row inner products equal the corresponding entries of the right-hand side exactly when the matrix equation holds. | [#87](https://github.com/metronforge/affine-bundle-solver/issues/87) |
| pairing | checked | `ABS.System.transpose_pairing` | dee9ffe56f70 | For all primal and dual vectors, the transpose moves the linear map across the real inner product. | [#87](https://github.com/metronforge/affine-bundle-solver/issues/87) |
| left-null | checked | `ABS.System.left_null_iff` | 67728ad83eb9 | A vector is killed by the transpose exactly when orthogonal to the range. | [#87](https://github.com/metronforge/affine-bundle-solver/issues/87) |
| unique | checked | `ABS.System.unique_iff` | f583b22961ac | Exactly one solution iff feasible and the coefficient map is injective. | [#87](https://github.com/metronforge/affine-bundle-solver/issues/87) |
| difference | checked | `ABS.System.difference_null` | b7ac8bb78ba8 | Two distinct solutions give a nonzero null vector by subtraction. | [#87](https://github.com/metronforge/affine-bundle-solver/issues/87) |
| line | checked | `ABS.System.affine_line` | 2702ca4c05ee | A solution and a nonzero null vector yield an injective real line of solutions. | [#87](https://github.com/metronforge/affine-bundle-solver/issues/87) |
| infinite | checked | `ABS.System.infinite_iff` | 8e18415a6c89 | Infinitely many solutions iff feasible with a nonzero null direction. | [#87](https://github.com/metronforge/affine-bundle-solver/issues/87) |
| inconsistent | checked | `ABS.System.inconsistent_iff` | c39a95a802bf | No solution iff a left-null vector pairs nontrivially with the right-hand side. | [#87](https://github.com/metronforge/affine-bundle-solver/issues/87) |
| statuses | checked | `ABS.System.status_trichotomy` | 16135dbad5e5 | Every system has exactly one of the three exact statuses. | [#87](https://github.com/metronforge/affine-bundle-solver/issues/87) |

## Manuscript statements

| Key | Status | Declaration | Type key | Scope and hypotheses | Work |
|---|---|---|---|---|---|
| 2.1 | pending | - | - | Affine bundle. A real subspace and a linear functional on it. | [#88](https://github.com/metronforge/affine-bundle-solver/issues/88) |
| 2.2 | pending | - | - | Canonical coordinates of a nonempty affine subspace, with orthogonal normal projection. | [#88](https://github.com/metronforge/affine-bundle-solver/issues/88) |
| 2.3 | pending | - | - | Exact insertion into a canonical bundle, with growth, redundancy and contradiction branches. | [#89](https://github.com/metronforge/affine-bundle-solver/issues/89) |
| 3.1 | pending | - | - | Corrected translation threshold. Fixed prefix, normalized row, positive tolerance and explicit zero slope. | [#97](https://github.com/metronforge/affine-bundle-solver/issues/97), [#73](https://github.com/metronforge/affine-bundle-solver/issues/73) |
| 3.3 | pending | - | - | Two-pass orthogonality defect. Unit row, full-column-rank basis matrix, Euclidean operator norm. | [#100](https://github.com/metronforge/affine-bundle-solver/issues/100) |
| 3.4 | pending | - | - | Source-rank lower bound. Verified trace, QR and inverse bounds with strict positive margin. | [#101](https://github.com/metronforge/affine-bundle-solver/issues/101) |
| 4.1 | pending | - | - | Signed row scaling by nonzero factors on the active support, with a usable pivot. | [#95](https://github.com/metronforge/affine-bundle-solver/issues/95) |
| 4.2 | pending | - | - | Nearby-status soundness for all three witness types given valid local outward enclosures. | [#94](https://github.com/metronforge/affine-bundle-solver/issues/94) |
| 4.3 | pending | - | - | Status infima at a compatible source with at least as many equations as unknowns and positive augmented row norms. | [#96](https://github.com/metronforge/affine-bundle-solver/issues/96) |
| 5.1 | pending | - | - | Fixed nonzero direction and independent standard Gaussian columns. Includes the two-probe estimate. | [#102](https://github.com/metronforge/affine-bundle-solver/issues/102), [#103](https://github.com/metronforge/affine-bundle-solver/issues/103) |
| 5.2 | pending | - | - | Redundancy under a compatible extension preserving the original constraints. | [#98](https://github.com/metronforge/affine-bundle-solver/issues/98) |
