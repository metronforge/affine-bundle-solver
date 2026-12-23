import ABS.TwoPass
import ABS.Provenance

/-! Small exact examples for §3. -/
noncomputable section
open ContinuousLinearMap WithLp
open scoped Matrix
namespace ABS.Rank.Examples

def column : Matrix (Fin 2) (Fin 1) ℝ := Matrix.of fun i _ => ![1, 1 / 2] i

/-- The largest absolute entry is one. A single unit input already exceeds it. -/
theorem distinct_norms :
    (∀ i j, |column i j| ≤ 1) ∧ |column 0 0| = 1 ∧ 1 < ‖op column‖ := by
  refine ⟨?_, by norm_num [column], ?_⟩
  · intro i j
    fin_cases i <;> norm_num [column]
  · have h := (op column).le_opNorm !₂[1]
    have hi : ‖(!₂[1] : Vec (Fin 1))‖ = 1 := by
      norm_num [PiLp.norm_eq_of_L2]
    have ho : ‖op column !₂[1]‖ ^ 2 = 5 / 4 := by
      norm_num [EuclideanSpace.norm_sq_eq, column, op, Matrix.toEuclideanLin_apply,
        Matrix.mulVec, dotProduct, Fin.sum_univ_two]
    rw [hi, mul_one] at h
    exact lt_of_lt_of_le (by nlinarith [norm_nonneg (op column !₂[1])]) h

theorem column_defect : ‖gram (op column)‖ = 1 / 4 := by
  have e : columnᵀ * column - 1 = (1 / 4 : ℝ) • (1 : Matrix (Fin 1) (Fin 1) ℝ) := by
    ext i j
    have hij : i = j := Subsingleton.elim _ _
    subst j
    norm_num [Matrix.mul_apply, column, Fin.sum_univ_two]
  have hs : op ((1 / 4 : ℝ) • (1 : Matrix (Fin 1) (Fin 1) ℝ)) =
      (1 / 4 : ℝ) • op (1 : Matrix (Fin 1) (Fin 1) ℝ) := by
    unfold op
    rw [map_smul]
    rfl
  rw [gram_matrix, e, hs, op_one, norm_smul, ContinuousLinearMap.norm_id]
  norm_num

theorem rank_one :
    column.rank = 1 ∧ ‖twoPass (op column) - exactResidual (op column)‖ = 1 / 16 := by
  have hi := injective_of_lower _ (by norm_num : 0 < Real.sqrt (1 - 1 / 4))
    (gram_lower _ column_defect.le (by norm_num))
  constructor
  · rw [← op_rank, LinearMap.finrank_range_of_inj (f := (op column).toLinearMap) hi]
    simp [Vec]
  · rw [two_pass_identity _ hi, column_defect]
    norm_num

abbrev Scalar := Matrix (Fin 1) (Fin 1) ℝ

/-- Both examples have an exact QR factorization of the stored unit row. -/
def unitData (A K : Scalar) (e : ℝ)
    (hs : ∀ i, row K i ∈ LinearMap.range (op Aᵀ).toLinearMap)
    (he : ∀ i, ‖row (1 : Scalar) i - row K i‖ ≤ e) : Evidence A (Fin 1) where
  stored := 1
  traces := K
  Q := ContinuousLinearMap.id ℝ _
  R := ContinuousLinearEquiv.refl ℝ _
  F := 0
  ε := fun _ => e
  η := 0
  φ := 0
  χ := 1
  source := hs
  formation := he
  qr := by rw [Matrix.transpose_one, op_one, add_zero]; rfl
  gram_bound := by
    rw [gram, adjoint_id, id_comp, sub_self, norm_zero]
  small := zero_lt_one
  residual_bound := le_of_eq norm_zero
  inverse_bound := ContinuousLinearMap.norm_id_le

def full : Evidence (1 : Scalar) (Fin 1) :=
  unitData 1 1 0 (fun i => by
    rw [Matrix.transpose_one, op_one]
    exact ⟨_, rfl⟩) (by simp)

theorem exact_full_rank : full.margin = 1 ∧ (1 : Scalar).rank = 1 := by
  have h : full.margin = 1 := by norm_num [Evidence.margin, aggregate, full, unitData]
  have hr := full.source_rank (sub_pos.mp (show 0 < full.margin by rw [h]; norm_num))
  exact ⟨h, le_antisymm (Matrix.rank_le_card_width _) hr⟩

def boundary : Evidence (0 : Scalar) (Fin 1) :=
  unitData 0 0 1 (fun i => by
    have hz : row (0 : Scalar) i = 0 := by ext j; rfl
    rw [hz]
    exact Submodule.zero_mem _) (fun i => by
      have hi : i = 0 := Subsingleton.elim _ _
      subst i
      norm_num [row, System.row, PiLp.norm_eq_of_L2])

/-- A weak inequality would certify one independent source row in a zero matrix. -/
theorem zero_margin :
    boundary.margin = 0 ∧ ¬ Fintype.card (Fin 1) ≤ (0 : Scalar).rank := by
  norm_num [Evidence.margin, aggregate, boundary, unitData]

end ABS.Rank.Examples
