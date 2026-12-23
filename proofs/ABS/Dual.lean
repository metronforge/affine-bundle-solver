import ABS.Cost

/-! One-row inconsistency certificate with a checked dual pairing. -/
noncomputable section
open scoped RealInnerProductSpace Matrix NNReal ENNReal
namespace ABS

structure Pivot (m : Type*) where
  y : Vec m
  k : m
  valid : y k ≠ 0

namespace Pivot
variable {m n : Type*} [Fintype m] [DecidableEq m] [Fintype n] (W : Pivot m) (D : System m n)

def h := D.Aᵀ.toEuclideanLin W.y

def corrected : System m n :=
  ⟨Matrix.of fun i j => D.A i j - if i = W.k then W.h D j / W.y W.k else 0, D.b⟩

omit [Fintype n] in
theorem cancel : (W.corrected D).Aᵀ.toEuclideanLin W.y = 0 := by
  ext j
  change (∑ i, (D.A i j - if i = W.k then W.h D j / W.y W.k else 0) * W.y i) = 0
  simp only [sub_mul, Finset.sum_sub_distrib, ite_mul, zero_mul, Finset.sum_ite_eq',
    Finset.mem_univ, if_true, div_mul_cancel₀ _ W.valid]
  exact sub_self (W.h D j)

theorem at_pivot : (W.corrected D).row W.k = D.row W.k - (W.y W.k)⁻¹ • W.h D := by
  ext j
  simp [System.row, corrected, div_eq_mul_inv, mul_comm]

omit [Fintype n] in
theorem elsewhere {i : m} (hi : i ≠ W.k) :
    (W.corrected D).augmented i = D.augmented i := by
  ext j
  cases j <;> simp [System.augmented, corrected, hi]

theorem delta : ‖(W.corrected D).augmented W.k - D.augmented W.k‖ =
    ‖W.h D‖ / |W.y W.k| := by
  apply (sq_eq_sq₀ (norm_nonneg _) (by positivity)).mp
  rw [D.delta_sq, at_pivot, sub_right_comm, sub_self, zero_sub, norm_neg, norm_smul,
    Real.norm_eq_abs, abs_inv, div_eq_mul_inv, mul_comm ‖W.h D‖]
  simp [corrected]

def denom := |W.y W.k| * ‖D.augmented W.k‖
def radius := ‖W.h D‖ / W.denom D

theorem exact_cost (hp : 0 < ‖D.augmented W.k‖) :
    D.cost (W.corrected D) = ENNReal.ofReal (W.radius D) := by
  have e : changeCost (D.augmented W.k) ((W.corrected D).augmented W.k) =
      ENNReal.ofReal (W.radius D) := by
    rw [changeCost, if_neg (norm_pos_iff.mp hp), delta, div_div, radius, denom]
  refine le_antisymm (iSup_le fun i => ?_) (e ▸ le_iSup
    (fun i => changeCost (D.augmented i) ((W.corrected D).augmented i)) W.k)
  by_cases hi : i = W.k
  · exact hi.symm ▸ e.le
  · rw [elsewhere _ _ hi]
    by_cases hz : D.augmented i = 0 <;> simp [changeCost, hz]

omit [Fintype n] in
theorem left_null (hz : W.h D = 0) : W.corrected D = D := by
  have ha : (W.corrected D).A = D.A := by
    ext i j
    simp [corrected, hz]
  exact congrArg (fun A => System.mk A D.b) ha

/-- Numerator and denominator enclosures are compared without division. -/
structure Bounds (t : ℝ≥0) where
  lo : ℝ
  hi : ℝ
  encloses : ⟪W.y, D.b⟫ ∈ Set.Icc lo hi
  excludes : hi < 0 ∨ 0 < lo
  upper : ℝ
  lower : ℝ
  num : ‖W.h D‖ ≤ upper
  den : lower ≤ W.denom D
  check : upper ≤ t.val * lower

variable {W D} {t : ℝ≥0}

theorem Bounds.nonzero (b : W.Bounds D t) : ⟪W.y, D.b⟫ ≠ 0 := by
  rcases b.excludes with h | h
  · exact (b.encloses.2.trans_lt h).ne
  · exact (h.trans_le b.encloses.1).ne'

theorem Bounds.inconsistent [DecidableEq n] (b : W.Bounds D t) :
    (W.corrected D).hasStatus .inconsistent :=
  (System.inconsistent_iff _).mpr ⟨W.y, W.cancel D, b.nonzero⟩

theorem Bounds.cost (b : W.Bounds D t) : D.cost (W.corrected D) ≤ (t : ℝ≥0∞) := by
  rw [← ENNReal.ofReal_coe_nnreal]
  apply (D.cost_le (W.corrected D) t.property).mpr
  intro i
  by_cases hi : i = W.k
  · subst i
    rw [delta, div_le_iff₀ (abs_pos.mpr W.valid)]
    have e := b.num.trans (b.check.trans (mul_le_mul_of_nonneg_left b.den t.property))
    rwa [denom, mul_comm |W.y W.k|, ← mul_assoc] at e
  · rw [elsewhere _ _ hi, sub_self, norm_zero]
    exact mul_nonneg t.property (norm_nonneg _)

theorem Bounds.frozen (b : W.Bounds D t) (hz : D.augmented W.k = 0) : W.h D = 0 := by
  have e := b.num.trans (b.check.trans (mul_le_mul_of_nonneg_left b.den t.property))
  simpa [denom, hz] using e

end Pivot
end ABS
