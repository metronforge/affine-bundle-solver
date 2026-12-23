import ABS.Dual

/-! Signed scaling of the exact normalized dual proposal (Proposition 4.1). -/
noncomputable section
open WithLp
open scoped Matrix RealInnerProductSpace
namespace ABS

structure Scaling (m : Type*) where
  factor : m → ℝ
  nz : ∀ i, factor i ≠ 0

namespace Scaling
variable {m n : Type*} (L : Scaling m) (D : System m n)

def scale : System m n :=
  ⟨Matrix.of fun i j => L.factor i * D.A i j, toLp 2 fun i => L.factor i * D.b i⟩

def sign (i : m) := L.factor i / |L.factor i|
def adjust (p : Vec m) : Vec m := toLp 2 fun i => L.sign i * p i

theorem augmented (i : m) :
    (L.scale D).augmented i = L.factor i • D.augmented i := by
  ext j
  cases j <;> rfl

variable [Fintype n]

theorem length (i : m) :
    ‖(L.scale D).augmented i‖ = |L.factor i| * ‖D.augmented i‖ := by
  rw [augmented, norm_smul, Real.norm_eq_abs]

def unitRow (i : m) := ‖D.augmented i‖⁻¹ • D.augmented i

theorem signed_row (i : m) :
    unitRow (L.scale D) i = L.sign i • unitRow D i := by
  rw [unitRow, length, augmented, unitRow, smul_smul, smul_smul, sign, div_eq_mul_inv,
    mul_inv_rev]
  congr 1
  ring

/-- Extend the support-restricted proposal by zero. -/
def back (p : Vec m) : Vec m := toLp 2 fun i => p i / ‖D.augmented i‖

theorem inactive (p : Vec m) {i : m} (hi : D.augmented i = 0) : back D p i = 0 := by
  change p i / ‖D.augmented i‖ = 0
  simp [hi]

theorem mapped (p : Vec m) (i : m) :
    back (L.scale D) (L.adjust p) i = back D p i / L.factor i := by
  change L.factor i / |L.factor i| * p i / ‖(L.scale D).augmented i‖ =
    p i / ‖D.augmented i‖ / L.factor i
  rw [length]
  by_cases h : ‖D.augmented i‖ = 0
  · simp [h]
  have hn := L.nz i
  have ha := abs_ne_zero.mpr hn
  field_simp
  ring_nf
  simp [sq_abs, mul_comm]

variable [Fintype m] [DecidableEq m]

omit [Fintype n] in
/-- The raw contractions transform by the common scalar c. -/
theorem contractions (y z : Vec m) (c : ℝ) (he : ∀ i, z i = c * y i / L.factor i) :
    (L.scale D).Aᵀ.toEuclideanLin z = c • D.Aᵀ.toEuclideanLin y ∧
    ⟪z, (L.scale D).b⟫ = c * ⟪y, D.b⟫ := by
  constructor
  · ext j
    change (∑ i, L.factor i * D.A i j * z i) = c * ∑ i, D.A i j * y i
    rw [Finset.mul_sum]
    refine Finset.sum_congr rfl fun i _ => ?_
    rw [he]
    have := L.nz i
    field_simp
  · simp only [EuclideanSpace.inner_eq_star_dotProduct, dotProduct, star_trivial, Finset.mul_sum]
    refine Finset.sum_congr rfl fun i _ => ?_
    change L.factor i * D.b i * z i = c * (D.b i * y i)
    rw [he]
    have := L.nz i
    field_simp

omit [Fintype m] [DecidableEq m] in
theorem pivot_scale (W U : Pivot m) (c : ℝ) (hk : U.k = W.k)
    (he : ∀ i, U.y i = c * W.y i / L.factor i) :
    U.denom (L.scale D) = |c| * W.denom D := by
  rw [Pivot.denom, hk, length, he, abs_div, abs_mul, Pivot.denom]
  have := abs_ne_zero.mpr (L.nz W.k)
  field_simp

theorem common_factor (W U : Pivot m) {c : ℝ} (hc : c ≠ 0) (hk : U.k = W.k)
    (he : ∀ i, U.y i = c * W.y i / L.factor i) :
    U.h (L.scale D) = c • W.h D ∧ ⟪U.y, (L.scale D).b⟫ = c * ⟪W.y, D.b⟫ ∧
    U.radius (L.scale D) = W.radius D := by
  obtain ⟨ha, hb⟩ := L.contractions D W.y U.y c he
  change U.h (L.scale D) = c • W.h D at ha
  refine ⟨ha, hb, ?_⟩
  rw [Pivot.radius, ha, norm_smul, Real.norm_eq_abs, pivot_scale L D W U c hk he,
    mul_div_mul_left _ _ (abs_ne_zero.mpr hc), Pivot.radius]

/-- Equal common normalization, with a usable pivot on the active support. -/
theorem equivariance (p : Vec m) (k : m) (hk : back D p k ≠ 0) :
    ∃ W U : Pivot m, W.k = k ∧ U.k = k ∧ W.y = back D p ∧
      U.y = back (L.scale D) (L.adjust p) ∧
      (∀ i, U.y i = W.y i / L.factor i) ∧
      U.h (L.scale D) = W.h D ∧ ⟪U.y, (L.scale D).b⟫ = ⟪W.y, D.b⟫ ∧
      U.denom (L.scale D) = W.denom D ∧ U.radius (L.scale D) = W.radius D := by
  let W : Pivot m := ⟨back D p, k, hk⟩
  let U : Pivot m := ⟨back (L.scale D) (L.adjust p), k, by
    rw [mapped]; exact div_ne_zero hk (L.nz k)⟩
  have he (i) : U.y i = 1 * W.y i / L.factor i := by rw [one_mul]; exact L.mapped D p i
  have h := L.common_factor D W U one_ne_zero rfl he
  have hd := L.pivot_scale D W U 1 rfl he
  simp only [one_smul, one_mul, abs_one] at h hd
  exact ⟨W, U, rfl, rfl, rfl, rfl, L.mapped D p, h.1, h.2.1, hd, h.2.2⟩

end Scaling
end ABS
