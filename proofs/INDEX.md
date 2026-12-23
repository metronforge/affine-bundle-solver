# Proof index

[Reviewed manuscript at 21e2b68f](https://github.com/metronforge/affine-bundle-solver/blob/21e2b68fc9cabf3f4a350105f571456ab7268026/paper.tex) · [Epic #84](https://github.com/metronforge/affine-bundle-solver/issues/84)

Manuscript SHA-256 `e1cc149fa5d88bdc8d7b6f5bbb41b2f73426da95125dee35db5e74d54c58522d`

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
| 3.1 | checked | `ABS.State.ray_bounds` | 4e3c7acaf494 | Fixed prefix, exactly dependent next row, positive tolerance and positive canonical slope. See dyadic, constant, translated, transport and defect for the remaining cases. | [#97](https://github.com/metronforge/affine-bundle-solver/issues/97) |
| 3.3 | checked | `ABS.Rank.envelope` | 94dd5727ba88 | Unit input and injective Q. The residual norm error for the computed span is bounded by the squared Gram operator norm and then by the squared Frobenius defect. Both interval endpoints follow. | [#100](https://github.com/metronforge/affine-bundle-solver/issues/100) |
| 3.4 | checked | `ABS.Rank.Evidence.source_rank` | 82189bf41f0a | Source traces, nonsingular R, verified formation, Gram, residual and inverse bounds as below. Strictly positive margin implies exact rank(A) ≥ r. | [#101](https://github.com/metronforge/affine-bundle-solver/issues/101) |
| 4.1 | checked | `ABS.Scaling.equivariance` | 72c4254c4172 | Nonzero signed row factors, sign-adjusted proposal, same common normalization and a usable pivot on the active support. | [#95](https://github.com/metronforge/affine-bundle-solver/issues/95) |
| 4.2 | checked | `ABS.soundness` | f7ae8009304b | Each structurally valid typed witness with valid local enclosures gives a same-shape system of the declared status within its finite radius. | [#94](https://github.com/metronforge/affine-bundle-solver/issues/94) |
| 4.3 | checked | `ABS.System.closures` | a097b7b2308e | Compatible source with m ≥ n and positive augmented row norms. Rank below m gives zero inconsistent infimum. Rank below n gives all three zero infima. | [#96](https://github.com/metronforge/affine-bundle-solver/issues/96) |
| 5.1 | checked | `ABS.Gaussian.screen_law` | 4500f01f360c | For fixed state and row with g = (I − P)a ≠ 0, the normalized squared signature under s independent standard Gaussian columns has law χ²(s). See the two-probe bound below. | [#102](https://github.com/metronforge/affine-bundle-solver/issues/102), [#103](https://github.com/metronforge/affine-bundle-solver/issues/103) |
| 5.2 | checked | `ABS.State.monotone_redundancy` | 2d9840f70cd9 | Every row true on the old solution set stays true if R ⊆ R⁺ and the new anchor satisfies all old equations. | [#98](https://github.com/metronforge/affine-bundle-solver/issues/98) |

## Checked geometry and the correction to Proposition 3.1

[Bundle](ABS/Bundle.lean) proves projector symmetry and idempotence and covers both extreme
subspaces. [Insertion](ABS/Insertion.lean) branches before division. For g = 0 the
residual ρ = β − ⟨a,x⟩ alone determines redundancy or contradiction. The declaration
`three_rows` checks growth, repetition and conflict for any nonzero first normal.
`system_bridge` identifies the final feasible set with `ABS.System.solutions` from #87.

[Translation](ABS/Translation.lean) uses a and β for the supplied scaled pair.
The bounds also hold without unit length. For c = 2ᵉc₀ use K = |⟨a,c₀⟩| + ‖Pc₀‖.
The original transported-point slope used ‖c₀‖. See the kernel counterexample
in [#73](https://github.com/metronforge/affine-bundle-solver/issues/73) and the
[streaming control](../experiments/affine_translation_policy_gate.py). Whole-run
attribution remains separate in [#74](https://github.com/metronforge/affine-bundle-solver/issues/74).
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

## Operator bounds and rank evidence

[Operator](ABS/Operator.lean) uses `op A` between Euclidean spaces for every induced
norm. [TwoPass](ABS/TwoPass.lean) uses P projecting onto the computed column space
of Q. The envelope holds even without the paper's small Frobenius defect assumption.
It excludes rounding in the two evaluations and supplies no source-rank conclusion.

[Provenance](ABS/Provenance.lean) takes the selected rows K̂ and source traces K★
in row(A), indexed by any finite selection type of size r. Each row error is
bounded by εᵢ. The verified inputs also include K̂ᵀ = QR + F with invertible R,
‖QᵀQ − I‖₂ ≤ η < 1, ‖F‖₂ ≤ φ and ‖R⁻¹‖₂ ≤ χ.
Write ε_J = √(∑ εᵢ²) and margin = √(1 − η) − χ(φ + ε_J).
The proof derives independence from a strictly positive margin.
A relative numerical-rank cutoff needs additional separation evidence
([#76](https://github.com/metronforge/affine-bundle-solver/issues/76)).
[RankExamples](ABS/RankExamples.lean) checks the boundary and positive cases.

| Key | Status | Declaration | Type key | Scope and hypotheses | Work |
|---|---|---|---|---|---|
| adjoint | checked | `ABS.Rank.op_transpose` | 8936230fed27 | For any real rectangular matrix, transposition represents the Euclidean adjoint. | [#99](https://github.com/metronforge/affine-bundle-solver/issues/99) |
| transpose | checked | `ABS.Rank.transpose_norm` | fe40b5b76c13 | Transpose preserves the induced operator norm. | [#99](https://github.com/metronforge/affine-bundle-solver/issues/99) |
| frobenius | checked | `ABS.Rank.op_le_frob` | eb554434d556 | The induced norm is bounded by the square root of the sum of squared entries. | [#99](https://github.com/metronforge/affine-bundle-solver/issues/99) |
| row-errors | checked | `ABS.Rank.row_bounds` | fb5a9e7d95b9 | Row norms bounded by εᵢ give Frobenius and both operator bounds at √(∑ εᵢ²). | [#99](https://github.com/metronforge/affine-bundle-solver/issues/99) |
| gram | checked | `ABS.Rank.gram_lower` | 7d2f0ed5269b | If ‖QᵀQ − I‖₂ ≤ η < 1 then √(1 − η)‖v‖ ≤ ‖Qv‖ for every v. | [#99](https://github.com/metronforge/affine-bundle-solver/issues/99) |
| composition | checked | `ABS.Rank.compose_bound` | f4c2c0d579e5 | Verified operator bounds multiply under composition. | [#99](https://github.com/metronforge/affine-bundle-solver/issues/99) |
| perturbation | checked | `ABS.Rank.perturb_lower` | e29a6a2d30a0 | A lower factor b for U and ‖V − U‖₂ ≤ δ give factor b − δ for V. A positive factor implies injectivity by injective_of_lower. | [#99](https://github.com/metronforge/affine-bundle-solver/issues/99) |
| norm-example | checked | `ABS.Rank.Examples.distinct_norms` | df9c97c79c5e | The column (1, 1/2) has largest absolute entry 1 and operator norm greater than 1. | [#99](https://github.com/metronforge/affine-bundle-solver/issues/99) |
| two-pass | checked | `ABS.Rank.two_pass_identity` | cc83a53ebbbc | For injective Q, ‖(I − QQᵀ)² − (I − P)‖₂ = ‖QᵀQ − I‖₂². No smallness assumption is needed. | [#100](https://github.com/metronforge/affine-bundle-solver/issues/100) |
| complement | checked | `ABS.Rank.on_complement` | 1187cf216ca6 | On the orthogonal complement of the computed range, both residual operators act as the identity. | [#100](https://github.com/metronforge/affine-bundle-solver/issues/100) |
| distance | checked | `ABS.Rank.computed_distance` | bda2a2487304 | The exact residual norm equals the infimum of distances to vectors in the computed range. | [#100](https://github.com/metronforge/affine-bundle-solver/issues/100) |
| orthonormal | checked | `ABS.Rank.orthonormal_columns` | cf7bb1cae4e5 | QᵀQ = I gives identical residual operators on all inputs. | [#100](https://github.com/metronforge/affine-bundle-solver/issues/100) |
| column | checked | `ABS.Rank.Examples.rank_one` | c7ffc2dc6b87 | The nonorthonormal column (1, 1/2) has rank one and two-pass operator error 1/16. | [#100](https://github.com/metronforge/affine-bundle-solver/issues/100) |
| trace-error | checked | `ABS.Rank.Evidence.trace_error` | 325b3363d85e | The formation bounds imply ‖K★ᵀ − K̂ᵀ‖₂ ≤ ε_J. | [#101](https://github.com/metronforge/affine-bundle-solver/issues/101) |
| trace-bound | checked | `ABS.Rank.Evidence.trace_lower` | 13ab28d60548 | For each v, ‖K★ᵀR⁻¹v‖ ≥ margin · ‖v‖. This bound itself requires no positive margin. | [#101](https://github.com/metronforge/affine-bundle-solver/issues/101) |
| independence | checked | `ABS.Rank.Evidence.traces_independent` | c7d6341c03a3 | Positive margin implies injectivity of K★ᵀ, hence independence of the selected source traces. | [#101](https://github.com/metronforge/affine-bundle-solver/issues/101) |
| empty-selection | checked | `ABS.Rank.empty_selection` | fdc3664dec3a | Selection size zero gives the vacuous bound for every A without any QR data. | [#101](https://github.com/metronforge/affine-bundle-solver/issues/101) |
| full-example | checked | `ABS.Rank.Examples.exact_full_rank` | 6164176332b9 | Unit scalar source and exact stored row yield margin 1 and certify rank one. | [#101](https://github.com/metronforge/affine-bundle-solver/issues/101) |
| boundary | checked | `ABS.Rank.Examples.zero_margin` | 535d599373de | Unit stored row, zero source and trace, row error bound 1 and exact QR give margin zero and rank zero. | [#101](https://github.com/metronforge/affine-bundle-solver/issues/101) |

## Gaussian screening

[Gaussian](ABS/Gaussian.lean) uses a product probability measure on
`Fin s → n → ℝ` for any finite coordinate type n. Every scalar coordinate
has law N(0,1). The state and row are fixed before sampling. A zero tangent
direction gives a degenerate projection and is excluded from the distributional
claim after normalization.

[ChiSquare](ABS/ChiSquare.lean) defines the reference law on a separate product
of s scalar normals. [ProbeLaw](ABS/ProbeLaw.lean) uses the actual tangent pairings
and proves equality of measures for every positive s, also covering the empty sum.
The two-column result applies to a single idealized screen. A state or direction
chosen using these same probes needs a separate argument. No end-to-end failure
probability follows for adaptive routing or pseudorandom production probes
([#79](https://github.com/metronforge/affine-bundle-solver/issues/79)).

| Key | Status | Declaration | Type key | Scope and hypotheses | Work |
|---|---|---|---|---|---|
| columns | checked | `ABS.Gaussian.independent_columns` | e3204129e14b | The s Euclidean columns are independent under the product probability measure. measurable_column gives coordinate measurability. | [#102](https://github.com/metronforge/affine-bundle-solver/issues/102) |
| covariance | checked | `ABS.Gaussian.identity_covariance` | afc6d5adc087 | For every column and fixed g, h, the covariance of their scalar projections equals ⟨g,h⟩. | [#102](https://github.com/metronforge/affine-bundle-solver/issues/102) |
| normal | checked | `ABS.Gaussian.projection_law` | 446c12ce7a27 | For any fixed g, each scalar projection has law N(0, ‖g‖²), derived by summing independent scaled coordinates. | [#102](https://github.com/metronforge/affine-bundle-solver/issues/102) |
| independent | checked | `ABS.Gaussian.independent_projections` | 28b5a46f1c92 | The projections are independent across columns for each fixed g. | [#102](https://github.com/metronforge/affine-bundle-solver/issues/102) |
| degenerate | checked | `ABS.Gaussian.zero_direction` | 2d121a9550b2 | At g = 0 the projection law is the point mass at zero. | [#102](https://github.com/metronforge/affine-bundle-solver/issues/102) |
| nonzero | checked | `ABS.Gaussian.nonzero_ae` | b09ab5ae85d3 | For fixed g ≠ 0 every projected coordinate is simultaneously nonzero almost surely. | [#102](https://github.com/metronforge/affine-bundle-solver/issues/102) |
| normalized | checked | `ABS.Gaussian.normalized_law` | bc75a0d491b6 | For g ≠ 0 division by ‖g‖ gives a standard normal variable in each column. | [#102](https://github.com/metronforge/affine-bundle-solver/issues/102) |
| joint | checked | `ABS.Gaussian.joint_law` | ee1ff11c8068 | For g ≠ 0 the normalized vector has the full product law of s scalar standard normals. | [#102](https://github.com/metronforge/affine-bundle-solver/issues/102) |
| entry | checked | `ABS.Gaussian.signature_entry` | 6e494a6e6d29 | For each draw, a tangent pairing equals the corresponding projection on (I − P)a by the deterministic identity in #98. | [#103](https://github.com/metronforge/affine-bundle-solver/issues/103) |
| statistic | checked | `ABS.Gaussian.statistic_eq` | 739300624ccf | The signature norm squared divided by ‖g‖² is the sum of squares of the normalized projections. | [#103](https://github.com/metronforge/affine-bundle-solver/issues/103) |
| disk | checked | `ABS.Gaussian.chiSquare_two` | 06656cdeca32 | For t ≥ 0 the reference χ²(2) mass up to t² equals 1 − exp(−t²/2), by polar integration of the joint density. | [#103](https://github.com/metronforge/affine-bundle-solver/issues/103) |
| exact-screen | checked | `ABS.Gaussian.two_probe_exact` | 313dae3f86dc | For two columns, τ ≥ 0 and g ≠ 0, the signature norm is at most τ with probability 1 − exp(−(τ/‖g‖)²/2). | [#103](https://github.com/metronforge/affine-bundle-solver/issues/103) |
| two-probe | checked | `ABS.Gaussian.two_probe_bound` | 9d28cf5c31fa | For τ ≥ 0 and ‖g‖ ≥ γ > 0 the probability is at most 1 − exp(−τ²/(2γ²)), bounded above by τ²/(2γ²). | [#103](https://github.com/metronforge/affine-bundle-solver/issues/103) |
| zero-threshold | checked | `ABS.Gaussian.zero_threshold` | fb14d309c54c | For g ≠ 0 the two-probe probability at τ = 0 is exactly zero. | [#103](https://github.com/metronforge/affine-bundle-solver/issues/103) |

## Certificates and closure

[Cost](ABS/Cost.lean) uses the supremum of row changes in the nonnegative
extended reals and takes the infimum over systems of the original shape.
[Primal](ABS/Primal.lean) uses a finite ordered column type for triangular
factors. An embedding chooses distinct rows, a permutation is bijective and
the factor diagonals are checked. Both primal constructions set every RHS
entry from the candidate. The infinite construction supplies a sufficient
bound in `Line.bounds` from the source residual and projection correction.

[Dual](ABS/Dual.lean) permits a nonzero original contraction. The corrected
system preserves the RHS. [Scaling](ABS/Scaling.lean) extends the normalized
proposal by zero off its support. Equality of raw contractions uses the same
common normalization on both sides.

[Soundness](ABS/Soundness.lean) has no route or source-status hypothesis.
The proof assumes valid real enclosures. Finiteness of the C outputs alone
does not establish these premises. See the false-zero example and the IEEE 754
obligations in [#69](https://github.com/metronforge/affine-bundle-solver/issues/69)
and [#70](https://github.com/metronforge/affine-bundle-solver/issues/70).
[CertificateExamples](ABS/CertificateExamples.lean) also checks duplicate
indices, a zero pivot and intervals touching zero.

[Closure](ABS/Closure.lean) uses an injective map between finite subspaces.
An isometry is unnecessary because the parameter can be arbitrarily small.
The common solution is projected off the kernel. For inconsistency the ray
changes only the RHS. The classification of all closure points
([#82](https://github.com/metronforge/affine-bundle-solver/issues/82)) is outside the proof.

| Key | Status | Declaration | Type key | Scope and hypotheses | Work |
|---|---|---|---|---|---|
| cost | checked | `ABS.System.cost_le` | 8c32456ee71b | A nonnegative real bound is equivalent to all augmented changes being at most the bound times the source norm. | [#90](https://github.com/metronforge/affine-bundle-solver/issues/90) |
| frozen | checked | `ABS.System.frozen` | 501ba85b2f6c | Any finite cost freezes every zero source row. A changed zero row costs infinity. | [#90](https://github.com/metronforge/affine-bundle-solver/issues/90) |
| asymmetry | checked | `ABS.asymmetric` | 651f4b431065 | Doubling a nonzero vector costs 1 and reversing costs 1/2. | [#90](https://github.com/metronforge/affine-bundle-solver/issues/90) |
| attainment | checked | `ABS.System.attained` | 36ce3e2a7cdf | The source attains zero cost for its own status. | [#90](https://github.com/metronforge/affine-bundle-solver/issues/90) |
| empty-class | checked | `ABS.System.empty_target` | a7a486e475ed | An empty target class gives infinite infimum. | [#90](https://github.com/metronforge/affine-bundle-solver/issues/90) |
| wide | checked | `ABS.System.wide` | 993851d5f41c | If m < n uniqueness is impossible. The file also checks shape 1 by 2. | [#90](https://github.com/metronforge/affine-bundle-solver/issues/90) |
| infimum | checked | `ABS.System.zero_iff` | 364ba8eafe55 | Vanishing infimum iff every positive real tolerance admits a target below it. | [#90](https://github.com/metronforge/affine-bundle-solver/issues/90) |
| lu | checked | `ABS.LU.invertible` | ce391c5badbf | Positive diagonal times a permutation of LU is invertible by triangular determinants and permutation sign. | [#91](https://github.com/metronforge/affine-bundle-solver/issues/91) |
| selected | checked | `ABS.LU.selected` | 6d166006d1f2 | Selected coefficient rows equal the proposed block. | [#91](https://github.com/metronforge/affine-bundle-solver/issues/91) |
| unselected | checked | `ABS.LU.unselected` | 9534756c8f46 | All remaining coefficients stay fixed. The RHS is recomputed globally. | [#91](https://github.com/metronforge/affine-bundle-solver/issues/91) |
| lu-unique | checked | `ABS.LU.unique` | 3ce4823232ff | Restricting to the block forces every solution to equal the candidate. | [#91](https://github.com/metronforge/affine-bundle-solver/issues/91) |
| local | checked | `ABS.RowBounds.bound` | 3cf0df2c8733 | Enclosures of coefficient and RHS changes and their Euclidean combination imply the global bound. | [#91](https://github.com/metronforge/affine-bundle-solver/issues/91) |
| null | checked | `ABS.Line.kernel` | b25b05985920 | Removing each projection onto nonzero z annihilates z. | [#92](https://github.com/metronforge/affine-bundle-solver/issues/92) |
| solutions | checked | `ABS.Line.solutions` | 4823640947e1 | The map t ↦ x + tz is injective and every image solves the constructed system. | [#92](https://github.com/metronforge/affine-bundle-solver/issues/92) |
| coeff | checked | `ABS.Line.coeff` | 263efd2b487d | The change norm equals the absolute pairing divided by ‖z‖. | [#92](https://github.com/metronforge/affine-bundle-solver/issues/92) |
| rhs | checked | `ABS.Line.rhs` | 11c7c0738427 | The RHS change is bounded by absolute residual plus coefficient change times ‖x‖. | [#92](https://github.com/metronforge/affine-bundle-solver/issues/92) |
| false-zero | checked | `ABS.CertificateExamples.first_cost` | 6e7649763337 | Duplicate normals (1,0), RHS (0,1), z = (0,1) and x = (M,M) with M > 0 give first-row cost M and exclude a zero bound for this construction. | [#92](https://github.com/metronforge/affine-bundle-solver/issues/92) |
| dual-pair | checked | `ABS.Pivot.Bounds.nonzero` | b8c98188a10a | An enclosing interval strictly on either side of zero proves a nonzero pairing. | [#93](https://github.com/metronforge/affine-bundle-solver/issues/93) |
| cancel | checked | `ABS.Pivot.cancel` | dce40e7cce34 | The correction at pivot k with yₖ ≠ 0 kills the transpose contraction. | [#93](https://github.com/metronforge/affine-bundle-solver/issues/93) |
| pivot-cost | checked | `ABS.Pivot.exact_cost` | 996fd6d98d33 | For a positive source pivot norm, cost equals the contraction norm divided by the product of the absolute pivot and source norm. | [#93](https://github.com/metronforge/affine-bundle-solver/issues/93) |
| dual-bound | checked | `ABS.Pivot.Bounds.cost` | 4dd718a349ab | Verified numerator and denominator estimates imply the global cost bound by multiplication. | [#93](https://github.com/metronforge/affine-bundle-solver/issues/93) |
| zero-pivot-row | checked | `ABS.Pivot.Bounds.frozen` | f75e0fa30336 | A frozen pivot row requires an already zero contraction. | [#93](https://github.com/metronforge/affine-bundle-solver/issues/93) |
| status-bound | checked | `ABS.Accepted.distance_le` | 8e4c25bb8f59 | Each typed witness bounds its exact status infimum regardless of generator. | [#94](https://github.com/metronforge/affine-bundle-solver/issues/94) |
| profile | checked | `ABS.profile` | 1391384fb2bf | Each finite coordinate supplies its own nearby system. An unavailable coordinate requires no proof. | [#94](https://github.com/metronforge/affine-bundle-solver/issues/94) |
| instances | checked | `ABS.CertificateExamples.checked_cases` | df3f9c614390 | Instantiate all three types on a tall unique system, a zero system with a free direction and contradictory rows with an exact left-null vector. | [#94](https://github.com/metronforge/affine-bundle-solver/issues/94) |
| signed-row | checked | `ABS.Scaling.signed_row` | d11cfe0947e3 | Normalized augmented rows change by the row signs. | [#95](https://github.com/metronforge/affine-bundle-solver/issues/95) |
| representative | checked | `ABS.Scaling.common_factor` | 6c5b88504adf | A common nonzero multiplier scales the raw contractions and cancels from the radius. | [#95](https://github.com/metronforge/affine-bundle-solver/issues/95) |
| signed-example | checked | `ABS.CertificateExamples.signed_support` | 0b3d7873f102 | Factors −2 and 3 act on an active and an inactive row. | [#95](https://github.com/metronforge/affine-bundle-solver/issues/95) |
| approach | checked | `ABS.System.approach` | 3893241013b7 | A ray preserving frozen rows and attaining the class at positive parameters gives arbitrarily small costs. | [#96](https://github.com/metronforge/affine-bundle-solver/issues/96) |
| left-support | checked | `ABS.System.inconsistent_along` | 0c8aadb14f64 | A nonzero left-null vector vanishing on zero rows suffices at a compatible source, without m ≥ n. | [#96](https://github.com/metronforge/affine-bundle-solver/issues/96) |
| dense | checked | `ABS.System.unique_closure` | af64ba8fbc63 | For m ≥ n, positive augmented norms and a solution, inject the kernel into the orthogonal complement of the range and perturb coefficients while preserving the RHS. | [#96](https://github.com/metronforge/affine-bundle-solver/issues/96) |
