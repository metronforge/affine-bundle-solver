import ABS.Operator

/-! A posteriori lower bound on exact source rank (Theorem 3.4). -/
noncomputable section
open ContinuousLinearMap Submodule
open scoped Matrix RealInnerProductSpace
namespace ABS.Rank

variable {m n r : Type*} [Fintype m] [Fintype n] [Fintype r]
  [DecidableEq m] [DecidableEq n] [DecidableEq r]

/-- The selected positions are indexed by r. R is an invertible Euclidean
operator. All four error bounds are inputs from independent verification.
No independence or rank assumption is made on the traces. -/
structure Evidence (A : Matrix m n ℝ) (r : Type*) [Fintype r] [DecidableEq r] where
  stored : Matrix r n ℝ
  traces : Matrix r n ℝ
  Q : Vec r →L[ℝ] Vec n
  R : Vec r ≃L[ℝ] Vec r
  F : Vec r →L[ℝ] Vec n
  ε : r → ℝ
  η : ℝ
  φ : ℝ
  χ : ℝ
  source : ∀ i, row traces i ∈ LinearMap.range (op Aᵀ).toLinearMap
  formation : ∀ i, ‖row stored i - row traces i‖ ≤ ε i
  qr : op storedᵀ = Q ∘L R.toContinuousLinearMap + F
  gram_bound : ‖gram Q‖ ≤ η
  small : η < 1
  residual_bound : ‖F‖ ≤ φ
  inverse_bound : ‖R.symm.toContinuousLinearMap‖ ≤ χ

namespace Evidence
variable {A : Matrix m n ℝ} (D : Evidence A r)

def normalized := op D.tracesᵀ ∘L D.R.symm.toContinuousLinearMap

def margin := Real.sqrt (1 - D.η) - D.χ * (D.φ + aggregate D.ε)

theorem trace_error : ‖op D.tracesᵀ - op D.storedᵀ‖ ≤ aggregate D.ε := by
  have h (i : r) : ‖row (D.traces - D.stored) i‖ ≤ D.ε i := by
    change ‖row D.traces i - row D.stored i‖ ≤ _
    rw [norm_sub_rev]
    exact D.formation i
  rw [← op_sub, ← Matrix.transpose_sub]
  exact (row_bounds _ _ h).2.2

theorem comparison : ‖D.normalized - D.Q‖ ≤ D.χ * (D.φ + aggregate D.ε) := by
  have he : D.normalized - D.Q =
      (D.F + (op D.tracesᵀ - op D.storedᵀ)) ∘L D.R.symm.toContinuousLinearMap := by
    apply ContinuousLinearMap.ext
    intro x
    rw [D.qr]
    simp only [normalized, sub_apply, comp_apply, add_apply, ContinuousLinearEquiv.coe_coe,
      ContinuousLinearEquiv.apply_symm_apply]
    abel
  rw [he, mul_comm]
  exact compose_bound _ _ ((norm_add_le _ _).trans
    (add_le_add D.residual_bound D.trace_error)) D.inverse_bound

theorem trace_lower (v : Vec r) : D.margin * ‖v‖ ≤ ‖D.normalized v‖ :=
  perturb_lower D.Q D.normalized (gram_lower D.Q D.gram_bound D.small) D.comparison v

theorem trace_injective (h : 0 < D.margin) : Function.Injective D.normalized :=
  injective_of_lower D.normalized h D.trace_lower

theorem traces_independent (h : 0 < D.margin) : Function.Injective (op D.tracesᵀ) := by
  intro x y he
  apply D.R.injective
  apply D.trace_injective h
  simp only [normalized, comp_apply, ContinuousLinearEquiv.coe_coe,
    ContinuousLinearEquiv.symm_apply_apply, he]

/-- Test against every vector orthogonal to the source rows. -/
theorem range_subset :
    LinearMap.range D.normalized.toLinearMap ≤ LinearMap.range (op Aᵀ).toLinearMap := by
  rintro _ ⟨x, rfl⟩
  rw [← orthogonal_orthogonal (LinearMap.range (op Aᵀ).toLinearMap), mem_orthogonal]
  intro v hv
  have hz : op D.traces v = 0 := by
    ext i
    rw [op_apply]
    exact hv _ (D.source i)
  change ⟪v, op D.tracesᵀ (D.R.symm x)⟫ = 0
  rw [op_transpose, adjoint_inner_right, hz, inner_zero_left]

/-- The strict margin certifies exact rank. No relative cutoff is inferred. -/
theorem source_rank (h : D.χ * (D.φ + aggregate D.ε) < Real.sqrt (1 - D.η)) :
    Fintype.card r ≤ A.rank := by
  have hi : Function.Injective D.normalized.toLinearMap :=
    D.trace_injective (sub_pos.mpr h)
  have hr := Submodule.finrank_mono D.range_subset
  rw [LinearMap.finrank_range_of_inj hi, op_rank, Matrix.rank_transpose] at hr
  simpa [Vec] using hr

end Evidence

omit [Fintype m] [DecidableEq m] [DecidableEq n] [DecidableEq r] in
/-- Empty selections need no factorization or margin check. -/
theorem empty_selection [IsEmpty r] (A : Matrix m n ℝ) : Fintype.card r ≤ A.rank := by
  simp

end ABS.Rank
