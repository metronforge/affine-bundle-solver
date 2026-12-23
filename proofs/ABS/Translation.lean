import ABS.Insertion
import Mathlib.Analysis.SpecialFunctions.Log.Base
import Mathlib.Tactic.Linarith
import Mathlib.Tactic.NormNum

/-! Translation at a fixed accepted prefix. The canonical gate uses the correction in #73. -/
noncomputable section
open Submodule
open scoped RealInnerProductSpace
namespace ABS.State

variable {V : Type*} [NormedAddCommGroup V] [InnerProductSpace ℝ V]
  [FiniteDimensional ℝ V] (S : State V) (a : V) (β : ℝ) (c : V)

/-- Substitute z = u + c, keeping the same normal space. -/
def translate : State V :=
  ⟨S.R, S.x - S.P c, S.R.sub_mem S.hx (S.R.starProjection_apply_mem c)⟩

theorem translate_iff (u : V) :
    u ∈ (S.translate c).solutions ↔ u + c ∈ S.solutions := by
  change S.P u = S.x - S.P c ↔ S.P (u + c) = S.x
  rw [map_add, eq_sub_iff_add_eq]

theorem transported : S.x - c ∈ (S.translate c).solutions := by
  rw [translate_iff, sub_add_cancel]
  exact S.anchor_mem

theorem translated_minimum {u : V} (hu : u + c ∈ S.solutions) :
    ‖S.x - S.P c‖ ≤ ‖u‖ ∧ (‖S.x - S.P c‖ = ‖u‖ ↔ u = S.x - S.P c) :=
  (S.translate c).minimum ((S.translate_iff c u).mpr hu)

theorem anchors_agree : S.x - c = (S.translate c).x ↔ c ∈ S.R := by
  change S.x - c = S.x - S.P c ↔ _
  rw [sub_right_inj, eq_comm, starProjection_eq_self_iff]

omit [FiniteDimensional ℝ V] in
theorem transported_residual :
    β - ⟪a, c⟫ - ⟪a, S.x - c⟫ = S.residual a β := by
  rw [inner_sub_right, residual]
  ring

theorem canonical_residual :
    (S.translate c).residual a (β - ⟪a, c⟫) = S.residual a β - ⟪a, S.tangent c⟫ := by
  simp only [residual, translate, tangent, inner_sub_right]
  ring

theorem dependent_residual (ha : a ∈ S.R) :
    (S.translate c).residual a (β - ⟪a, c⟫) = S.residual a β := by
  rw [canonical_residual, (S.R.mem_orthogonal _).mp (S.tangent_mem c) a ha, sub_zero]

theorem residual_defect :
    |(S.translate c).residual a (β - ⟪a, c⟫) - S.residual a β| ≤
      ‖S.tangent a‖ * ‖S.tangent c‖ := by
  rw [canonical_residual, sub_right_comm, sub_self, zero_sub, abs_neg,
    ← S.tangent_pair (S.tangent_mem c) a]
  exact abs_real_inner_le_norm _ _

/-- The strict contradiction test, with the supplied row and RHS already scaled. -/
def fires (t ρ b : ℝ) (y : V) := t * (1 + |b| + ‖y‖) < |ρ|

def canonicalGate (t : ℝ) :=
  fires t ((S.translate c).residual a (β - ⟪a, c⟫)) (β - ⟪a, c⟫) (S.translate c).x

def slope := |⟪a, c⟫| + ‖S.P c‖

theorem constant_gate (ha : a ∈ S.R) (hk : S.slope a c = 0) (s t : ℝ) :
    S.canonicalGate a β (s • c) t ↔ fires t (S.residual a β) β S.x := by
  unfold slope at hk
  obtain ⟨hp, hq⟩ := (add_eq_zero_iff_of_nonneg (abs_nonneg _) (norm_nonneg _)).mp hk
  rw [canonicalGate, dependent_residual _ _ _ _ ha, inner_smul_right, abs_eq_zero.mp hp,
    mul_zero, sub_zero]
  simp [translate, P, norm_eq_zero.mp hq]

private theorem scaled_bounds {E : Type*} [NormedAddCommGroup E] [NormedSpace ℝ E]
    (y d : E) {s : ℝ} (hs : 0 ≤ s) :
    s * ‖d‖ - ‖y‖ ≤ ‖y - s • d‖ ∧ ‖y - s • d‖ ≤ ‖y‖ + s * ‖d‖ := by
  have h := norm_sub_norm_le (s • d) y
  rw [norm_sub_rev] at h
  simpa only [norm_smul, Real.norm_eq_abs, abs_of_nonneg hs] using
    And.intro h (norm_sub_le y (s • d))

/-- The two bounds have different constant terms. Equality suffices only for drop. -/
theorem ray_bounds (ha : a ∈ S.R) {t s : ℝ} (ht : 0 < t) (hs : 0 ≤ s)
    (hk : 0 < S.slope a c) :
    (s < (|S.residual a β| / t - (1 + |β| + ‖S.x‖)) / S.slope a c →
      S.canonicalGate a β (s • c) t) ∧
    ((|S.residual a β| / t - 1 + |β| + ‖S.x‖) / S.slope a c ≤ s →
      ¬ S.canonicalGate a β (s • c) t) := by
  have hb := scaled_bounds β ⟪a, c⟫ hs
  simp only [Real.norm_eq_abs, smul_eq_mul] at hb
  have hx := scaled_bounds S.x (S.P c) hs
  have gate : S.canonicalGate a β (s • c) t ↔
      1 + |β - s * ⟪a, c⟫| + ‖S.x - s • S.P c‖ < |S.residual a β| / t := by
    rw [canonicalGate, dependent_residual _ _ _ _ ha, fires, inner_smul_right, lt_div_iff₀' ht]
    simp only [translate, map_smul]
  rw [gate, lt_div_iff₀ hk, div_le_iff₀ hk]
  unfold slope
  constructor
  · intro h
    linarith only [hb.2, hx.2, h]
  · intro h
    exact not_lt.mpr (by linarith only [hb.1, hx.1, h])

/-- Positive thresholds are required only to express the inequalities in log coordinates. -/
theorem dyadic_gate (ha : a ∈ S.R) {t : ℝ} (ht : 0 < t) (hk : 0 < S.slope a c) (e : ℝ) :
    let keep := (|S.residual a β| / t - (1 + |β| + ‖S.x‖)) / S.slope a c
    let drop := (|S.residual a β| / t - 1 + |β| + ‖S.x‖) / S.slope a c
    let active := S.canonicalGate a β (((2 : ℝ) ^ e) • c) t
    ((2 : ℝ) ^ e < keep → active) ∧ (drop ≤ (2 : ℝ) ^ e → ¬ active) ∧
    (0 < keep → (e < Real.logb 2 keep ↔ (2 : ℝ) ^ e < keep)) ∧
    (0 < drop → (Real.logb 2 drop ≤ e ↔ drop ≤ (2 : ℝ) ^ e)) := by
  have h := S.ray_bounds a β c ha ht (Real.rpow_pos_of_pos (by norm_num : (0 : ℝ) < 2) e).le hk
  exact ⟨h.1, h.2, Real.lt_logb_iff_rpow_lt (by norm_num), Real.logb_le_iff_le_rpow (by norm_num)⟩

namespace KernelExample

def normal : Vec (Fin 2) := EuclideanSpace.single 0 1
def shift : Vec (Fin 2) := ((2 : ℝ) ^ 40) • EuclideanSpace.single 1 1

theorem unit_normal : ‖normal‖ = 1 := by simp [normal, EuclideanSpace.norm_single]

theorem nonzero : normal ≠ 0 := norm_ne_zero_iff.mp (by rw [unit_normal]; norm_num)

def initial := first normal 0 nonzero

theorem initial_solutions : initial.solutions = {z | z 0 = 0} := by
  rw [initial, (first_formula normal 0 nonzero).2.2]
  ext z
  simp [normal, EuclideanSpace.inner_single_left]

/-- After z₁ = 0, test z₁ = 1. The shift leaves both equations unchanged.
The canonical gate fires, while evaluating at the transported point misses it. -/
theorem kernel_example :
    ⟪normal, shift⟫ = 0 ∧ initial.P shift = 0 ∧ initial.slope normal shift = 0 ∧
    initial.canonicalGate normal 1 shift (2 / 10^10) ∧
    ¬ fires (2 / 10^10) (1 - ⟪normal, shift⟫ - ⟪normal, initial.x - shift⟫)
      (1 - ⟪normal, shift⟫) (initial.x - shift) := by
  have he : ⟪normal, shift⟫ = 0 := by
    simp [shift, normal, inner_smul_right, EuclideanSpace.inner_single_left,
      EuclideanSpace.single_apply]
  have hp : initial.P shift = 0 := by
    rw [P, starProjection_apply_eq_zero_iff, initial, (first_formula normal 0 nonzero).1,
      mem_orthogonal_singleton_iff_inner_right]
    exact he
  have hx : initial.x = 0 := by
    rw [initial, (first_formula normal 0 nonzero).2.1]
    simp
  have hk : initial.slope normal shift = 0 := by simp [slope, he, hp]
  have ha : normal ∈ initial.R := by
    rw [initial, (first_formula normal 0 nonzero).1]
    exact mem_span_singleton_self _
  refine ⟨he, hp, hk, ?_, ?_⟩
  · rw [← one_smul ℝ shift, constant_gate _ _ _ _ ha hk]
    norm_num [fires, residual, hx]
  · rw [transported_residual, he, fires, residual, hx]
    norm_num [shift, norm_smul, EuclideanSpace.norm_single]

end KernelExample
end ABS.State
