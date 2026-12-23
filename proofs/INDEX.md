# Proof index

[Reviewed manuscript at 1df77461](https://github.com/metronforge/affine-bundle-solver/blob/1df77461faf407320dab200d025fa846b2151502/paper.tex) · [Epic #84](https://github.com/metronforge/affine-bundle-solver/issues/84)

Manuscript SHA-256 `bfe8cde988ab00d71e62e3ae2b8c7aa93703f04289ee6c5560064164870ebf3d`

The foundation uses finite row and column types, real scalars and Euclidean norms.
It admits empty dimensions. Geometry uses any finite-dimensional real inner product space V,
with x ∈ R and P the orthogonal projector onto R. Matrix results specialize V to Vec n.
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
| 2.1 | checked | `ABS.Bundle` | c238c0dad9fd | A real subspace R and a linear functional on R. Bundle.solutions imposes every pairing. | [#88](https://github.com/metronforge/affine-bundle-solver/issues/88) |
| 2.2 | checked | `ABS.Bundle.coordinates` | 25c659202120 | In finite dimension, the functional equations, Pz = x and z − x ∈ Rᗮ are equivalent. See affine and minimum below. | [#88](https://github.com/metronforge/affine-bundle-solver/issues/88) |
| 2.3 | checked | `ABS.State.atomic_insertion` | 9aafb1800e25 | Any state and any real equation, including a zero row. One step gives the exact intersection, with none representing the empty set. | [#89](https://github.com/metronforge/affine-bundle-solver/issues/89) |
| 3.1 | pending | - | - | Manuscript reconciliation pending. The corrected fixed-prefix theorem is checked below under dyadic and constant. See the kernel counterexample. | [#97](https://github.com/metronforge/affine-bundle-solver/issues/97), [#73](https://github.com/metronforge/affine-bundle-solver/issues/73) |
| 3.3 | pending | - | - | Two-pass orthogonality defect. Unit row, full-column-rank basis matrix, Euclidean operator norm. | [#100](https://github.com/metronforge/affine-bundle-solver/issues/100) |
| 3.4 | pending | - | - | Source-rank lower bound. Verified trace, QR and inverse bounds with strict positive margin. | [#101](https://github.com/metronforge/affine-bundle-solver/issues/101) |
| 4.1 | pending | - | - | Signed row scaling by nonzero factors on the active support, with a usable pivot. | [#95](https://github.com/metronforge/affine-bundle-solver/issues/95) |
| 4.2 | pending | - | - | Nearby-status soundness for all three witness types given valid local outward enclosures. | [#94](https://github.com/metronforge/affine-bundle-solver/issues/94) |
| 4.3 | pending | - | - | Status infima at a compatible source with at least as many equations as unknowns and positive augmented row norms. | [#96](https://github.com/metronforge/affine-bundle-solver/issues/96) |
| 5.1 | pending | - | - | Fixed nonzero direction and independent standard Gaussian columns. Includes the two-probe estimate. | [#102](https://github.com/metronforge/affine-bundle-solver/issues/102), [#103](https://github.com/metronforge/affine-bundle-solver/issues/103) |
| 5.2 | checked | `ABS.State.monotone_redundancy` | 2d9840f70cd9 | Every row true on the old solution set stays true if R ⊆ R⁺ and the new anchor satisfies all old equations. | [#98](https://github.com/metronforge/affine-bundle-solver/issues/98) |

## Checked geometry and the correction to Proposition 3.1

[Bundle](ABS/Bundle.lean) proves projector symmetry and idempotence and covers both extreme
subspaces. [Insertion](ABS/Insertion.lean) branches before division. For g = 0 the
residual ρ = β − ⟨a,x⟩ alone determines redundancy or contradiction. The declaration
`three_rows` checks growth, repetition and conflict for any nonzero first normal.
`system_bridge` identifies the final feasible set with `ABS.System.solutions` from #87.

[Translation](ABS/Translation.lean) uses a and β for the supplied scaled pair.
The bounds also hold without unit length. For c = 2ᵉc₀ use K = |⟨a,c₀⟩| + ‖Pc₀‖.
The reviewed text uses ‖c₀‖ for the transported point. The kernel example separates
the tests. Keep 3.1 pending until [#73](https://github.com/metronforge/affine-bundle-solver/issues/73)
updates the paper. Whole-run diagnostics belong to #74.
[Screening](ABS/Screening.lean) treats deterministic columns only.

| Key | Status | Declaration | Type key | Scope and hypotheses | Work |
|---|---|---|---|---|---|
| riesz | checked | `ABS.Bundle.representative_unique` | a8a0d8313f9c | For each functional there is exactly one representative in R. | [#88](https://github.com/metronforge/affine-bundle-solver/issues/88) |
| affine | checked | `ABS.State.affine_unique` | febe889c3197 | Every nonempty affine subspace has exactly one state. affine_coordinates projects any representative onto the orthogonal complement of the direction. | [#88](https://github.com/metronforge/affine-bundle-solver/issues/88) |
| minimum | checked | `ABS.State.minimum` | 46e4b47f7b4d | Every feasible z satisfies ‖x‖ ≤ ‖z‖ with equality exactly at x. | [#88](https://github.com/metronforge/affine-bundle-solver/issues/88) |
| single | checked | `ABS.State.first_formula` | a20c92d3e98f | A nonzero normal a and any β give span(a), anchor (β / ‖a‖²)a and the prescribed hyperplane. | [#88](https://github.com/metronforge/affine-bundle-solver/issues/88) |
| rank | checked | `ABS.State.grow_rank` | 51b664067323 | For g = (I − P)a ≠ 0 the dimension of R increases by one. | [#89](https://github.com/metronforge/affine-bundle-solver/issues/89) |
| projector | checked | `ABS.State.grow_projector` | 4b4d90f0509e | For g ≠ 0 the projector onto R + span(g) sends z to Pz + (⟨g,z⟩ / ‖g‖²)g. | [#89](https://github.com/metronforge/affine-bundle-solver/issues/89) |
| growth | checked | `ABS.State.grow_iff` | 528282fae35e | For g ≠ 0 the anchor x + (ρ / ‖g‖²)g represents exactly the intersection. grow_minimum gives unique minimality. | [#89](https://github.com/metronforge/affine-bundle-solver/issues/89) |
| sequence | checked | `ABS.State.prefix_iff` | c21e50afcd2d | Starting empty, a point survives exactly when it satisfies all rows of any finite list. failed_iff characterizes contradiction. | [#89](https://github.com/metronforge/affine-bundle-solver/issues/89) |
| bridge | checked | `ABS.State.system_outcome` | d81e91b2eae8 | Any list covering all matrix rows gives inconsistency or a minimum-norm solution with uniqueness at full rank and infinitely many solutions below full rank. | [#89](https://github.com/metronforge/affine-bundle-solver/issues/89) |
| transport | checked | `ABS.State.transported_residual` | 6c772b3e3287 | At the transported feasible point x − c the unrounded residual is invariant for every row. | [#97](https://github.com/metronforge/affine-bundle-solver/issues/97) |
| translated | checked | `ABS.State.translated_minimum` | 054cfd7070d4 | Under z = u + c the unique minimum is x − Pc. anchors_agree gives equality with x − c exactly for c ∈ R. | [#97](https://github.com/metronforge/affine-bundle-solver/issues/97) |
| residual | checked | `ABS.State.canonical_residual` | 9c168a0ee360 | For every shift, the canonical residual is ρ − ⟨a,(I − P)c⟩. It equals ρ for a ∈ R. | [#97](https://github.com/metronforge/affine-bundle-solver/issues/97) |
| defect | checked | `ABS.State.residual_defect` | cac841ae2e35 | Absolute residual change is at most ‖(I − P)a‖ ‖(I − P)c‖ without dependence assumptions. | [#97](https://github.com/metronforge/affine-bundle-solver/issues/97) |
| dyadic | checked | `ABS.State.dyadic_gate` | 519789298551 | Fixed prefix, a ∈ R, tolerance t > 0 and K > 0. Strict keep and weak drop bounds hold for all real e. Each log equivalence requires its own positive threshold. | [#97](https://github.com/metronforge/affine-bundle-solver/issues/97) |
| constant | checked | `ABS.State.constant_gate` | 4253d526028d | For a ∈ R and K = 0, the canonical test is unchanged for every real multiple of the shift, without division. | [#97](https://github.com/metronforge/affine-bundle-solver/issues/97) |
| kernel | checked | `ABS.State.KernelExample.kernel_example` | 961e3231a327 | In dimension two after z₁ = 0, testing z₁ = 1 with shift 2⁴⁰e₂ and t = 2·10⁻¹⁰ fires only at the canonical point. | [#97](https://github.com/metronforge/affine-bundle-solver/issues/97) |
| extension | checked | `ABS.State.compatible_subset` | 89ab5503d385 | Inclusion of normal spaces together with feasibility of the new anchor implies containment of solution sets. pairing_preserved uses the orthogonal anchor change. | [#98](https://github.com/metronforge/affine-bundle-solver/issues/98) |
| probe | checked | `ABS.State.probe_feasible` | 22e531daf5e1 | For every deterministic ξ, x + (I − P)ξ is feasible. | [#98](https://github.com/metronforge/affine-bundle-solver/issues/98) |
| signature | checked | `ABS.State.probe_signature` | 8cb88ad9c4f2 | Any row a and deterministic ξ satisfy ⟨a,(I − P)ξ⟩ = ⟨(I − P)a,ξ⟩. This is the identity used in Lemma 5.1. | [#98](https://github.com/metronforge/affine-bundle-solver/issues/98) |
| update | checked | `ABS.State.probe_update` | 8dc38e657b01 | For g ≠ 0 and q = g / ‖g‖ the updated tangent column is z − ⟨q,z⟩q, where z = (I − P)ξ. No probability assumptions. | [#98](https://github.com/metronforge/affine-bundle-solver/issues/98) |
