import ABS.Operator

/-! Source-relative perturbations and exact status infima, including frozen rows. -/
noncomputable section
open scoped ENNReal NNReal RealInnerProductSpace
namespace ABS

variable {E : Type*} [NormedAddCommGroup E]

open Classical in
def changeCost (u v : E) : ℝ≥0∞ :=
  if u = 0 then (if v = 0 then 0 else ∞) else ENNReal.ofReal (‖v - u‖ / ‖u‖)

theorem change_le (u v : E) {t : ℝ} (ht : 0 ≤ t) :
    changeCost u v ≤ ENNReal.ofReal t ↔ ‖v - u‖ ≤ t * ‖u‖ := by
  by_cases hu : u = 0
  · by_cases hv : v = 0 <;> simp [changeCost, hu, hv]
  · rw [changeCost, if_neg hu, ENNReal.ofReal_le_ofReal_iff ht, div_le_iff₀ (norm_pos_iff.mpr hu)]

theorem asymmetric {u : E} [NormedSpace ℝ E] (hu : u ≠ 0) :
    changeCost u ((2 : ℝ) • u) = 1 ∧
    changeCost ((2 : ℝ) • u) u = ENNReal.ofReal (1 / 2) := by
  have hn := norm_ne_zero_iff.mpr hu
  have h : (2 : ℝ) • u - u = u := by rw [two_smul, add_sub_cancel_right]
  have h2 := smul_ne_zero (by norm_num : (2 : ℝ) ≠ 0) hu
  rw [changeCost, if_neg hu, h, div_self hn, ENNReal.ofReal_one,
      changeCost, if_neg h2, norm_sub_rev, h, norm_smul, Real.norm_of_nonneg (by norm_num)]
  exact ⟨rfl, congrArg ENNReal.ofReal (by field_simp)⟩

namespace System
variable {m n : Type*} [Fintype n] (D T : System m n)

def cost : ℝ≥0∞ := ⨆ i, changeCost (D.augmented i) (T.augmented i)

theorem cost_le {t : ℝ} (ht : 0 ≤ t) :
    D.cost T ≤ ENNReal.ofReal t ↔
      ∀ i, ‖T.augmented i - D.augmented i‖ ≤ t * ‖D.augmented i‖ := by
  simp only [cost, iSup_le_iff, change_le _ _ ht]

theorem frozen (h : D.cost T < ∞) {i : m} (hi : D.augmented i = 0) :
    T.augmented i = 0 := by
  by_contra hn
  have hb := lt_of_le_of_lt (le_iSup (fun j => changeCost (D.augmented j) (T.augmented j)) i) h
  simp [changeCost, hi, hn] at hb

theorem cost_self : D.cost D = 0 := by
  apply le_antisymm _ bot_le
  simpa using (D.cost_le D (le_refl (0 : ℝ))).mpr (by simp)

theorem delta_sq (i : m) : ‖T.augmented i - D.augmented i‖ ^ 2 =
    (T.b i - D.b i) ^ 2 + ‖T.row i - D.row i‖ ^ 2 := by
  simp [EuclideanSpace.norm_sq_eq, Fintype.sum_option, Real.norm_eq_abs, row, augmented]

theorem delta_bound (i : m) {a b : ℝ} (ha : ‖T.row i - D.row i‖ ≤ a)
    (hb : |T.b i - D.b i| ≤ b) : ‖T.augmented i - D.augmented i‖ ≤ Real.sqrt (b^2 + a^2) := by
  apply (sq_le_sq₀ (norm_nonneg _) (Real.sqrt_nonneg _)).mp
  rw [delta_sq, Real.sq_sqrt (by positivity)]
  exact add_le_add (by simpa using pow_le_pow_left₀ (abs_nonneg _) hb 2)
    (pow_le_pow_left₀ (norm_nonneg _) ha 2)

variable [DecidableEq n]

def distance (s : Status) : ℝ≥0∞ := ⨅ U : {T : System m n // T.hasStatus s}, D.cost U.val

theorem distance_le {s : Status} (h : T.hasStatus s) : D.distance s ≤ D.cost T :=
  iInf_le (fun U : {T : System m n // T.hasStatus s} => D.cost U.val) ⟨T, h⟩

theorem attained {s : Status} (h : D.hasStatus s) : D.distance s = D.cost D ∧ D.cost D = 0 :=
  ⟨le_antisymm (D.distance_le D h) (D.cost_self ▸ bot_le), D.cost_self⟩

theorem empty_target {s : Status} (h : ∀ U : System m n, ¬ U.hasStatus s) :
    D.distance s = ∞ := by
  exact top_unique (le_iInf fun U => (h U.val U.property).elim)

theorem zero_iff (s : Status) :
    D.distance s = 0 ↔ ∀ t : ℝ, 0 < t →
      ∃ U : System m n, U.hasStatus s ∧ D.cost U < ENNReal.ofReal t := by
  constructor
  · intro h t ht
    have he : D.distance s < ENNReal.ofReal t := h ▸ ENNReal.ofReal_pos.mpr ht
    obtain ⟨U, hu⟩ := iInf_lt_iff.mp he
    exact ⟨_, U.property, hu⟩
  · intro h
    by_contra hn
    obtain ⟨t, _, ht, hd⟩ := ENNReal.lt_iff_exists_real_btwn.mp (pos_of_ne_zero hn)
    obtain ⟨U, hu, hb⟩ := h t (ENNReal.ofReal_pos.mp ht)
    exact (not_lt_of_ge (D.distance_le U hu)) (hb.trans hd)

theorem wide [Fintype m] (hw : Fintype.card m < Fintype.card n) : D.distance .unique = ∞ := by
  apply D.empty_target
  intro U hu
  have h := LinearMap.finrank_le_finrank_of_injective (U.unique_iff.mp hu).2
  exact hw.not_ge (by simpa [Vec] using h)

example (U : System (Fin 1) (Fin 2)) : U.distance .unique = ∞ := U.wide (by decide)

end System
end ABS
