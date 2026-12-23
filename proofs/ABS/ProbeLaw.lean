import ABS.Screening
import ABS.ChiSquare

/-! Screening against a fixed state and fixed row. This is a single idealized draw. -/
noncomputable section
open MeasureTheory ProbabilityTheory WithLp Set
open scoped RealInnerProductSpace
namespace ABS.Gaussian

variable {n : Type*} [Fintype n] {s : ℕ} (S : State (Vec n)) (a : Vec n)

/-- The actual row of tangent pairings, before using the deterministic identity. -/
def signature (ω : Sample n s) : Vec (Fin s) :=
  toLp 2 fun j => ⟪a, S.tangent (column j ω)⟫

theorem signature_entry (ω : Sample n s) (j : Fin s) :
    signature S a ω j = projection (S.tangent a) j ω :=
  S.probe_signature a (column j ω)

theorem signature_nonzero (hg : S.tangent a ≠ 0) :
    ∀ᵐ ω ∂probes n s, ∀ j, signature S a ω j ≠ 0 := by
  simp only [signature_entry]
  exact nonzero_ae hg

def statistic (ω : Sample n s) := ‖signature S a ω‖ ^ 2 / ‖S.tangent a‖ ^ 2

theorem statistic_eq (ω : Sample n s) :
    statistic S a ω = sumSquares (fun j => normalized (S.tangent a) j ω) := by
  rw [statistic, EuclideanSpace.norm_sq_eq, Finset.sum_div]
  simp only [signature_entry, sumSquares, normalized, Real.norm_eq_abs, sq_abs, div_pow]

theorem measurable_statistic : Measurable (statistic (s := s) S a) := by
  simp_rw [show statistic (s := s) S a =
    sumSquares ∘ (fun ω j => normalized (S.tangent a) j ω) from funext (statistic_eq S a)]
  exact measurable_sumSquares.comp (measurable_pi_lambda _ fun _ => measurable_normalized _ _)

/-- Lemma 5.1. The same equality of measures also covers the empty sum. -/
theorem screen_law (hg : S.tangent a ≠ 0) :
    (probes n s).map (statistic S a) = chiSquare s := by
  rw [chiSquare, ← joint_law hg, Measure.map_map measurable_sumSquares
    (measurable_pi_lambda _ fun _ => measurable_normalized _ _)]
  exact congrArg (fun f => (probes n s).map f) (funext (statistic_eq S a))

variable {τ γ : ℝ}

/-- Exact disk probability for a nonzero tangent direction. -/
theorem two_probe_exact (hg : S.tangent a ≠ 0) (ht : 0 ≤ τ) :
    (probes n 2).real {ω | ‖signature S a ω‖ ≤ τ} =
      1 - Real.exp (-(τ / ‖S.tangent a‖) ^ 2 / 2) := by
  have hp := norm_pos_iff.mpr hg
  rw [← chiSquare_two (div_nonneg ht hp.le), ← screen_law S a hg, Measure.real, Measure.real,
    Measure.map_apply (measurable_statistic S a) measurableSet_Iic]
  congr 2
  ext ω
  change ‖signature S a ω‖ ≤ τ ↔ ‖signature S a ω‖ ^ 2 / ‖S.tangent a‖ ^ 2 ≤ _
  rw [← div_pow, sq_le_sq₀ (div_nonneg (norm_nonneg _) hp.le) (div_nonneg ht hp.le),
    div_le_div_iff_of_pos_right hp]

theorem two_probe_bound (ht : 0 ≤ τ) (hγ : 0 < γ) (hl : γ ≤ ‖S.tangent a‖) :
    (probes n 2).real {ω | ‖signature S a ω‖ ≤ τ} ≤
      1 - Real.exp (-τ ^ 2 / (2 * γ ^ 2)) ∧
    1 - Real.exp (-τ ^ 2 / (2 * γ ^ 2)) ≤ τ ^ 2 / (2 * γ ^ 2) := by
  have hg := norm_pos_iff.mp (hγ.trans_le hl)
  rw [two_probe_exact S a hg ht]
  constructor
  · apply sub_le_sub_left
    apply Real.exp_le_exp.mpr
    have hb := pow_le_pow_left₀ (div_nonneg ht (norm_nonneg _))
      (div_le_div_of_nonneg_left ht hγ hl) 2
    rw [show -τ ^ 2 / (2 * γ ^ 2) = -(τ / γ) ^ 2 / 2 by ring]
    linarith only [hb]
  · rw [neg_div]
    linarith only [Real.add_one_le_exp (-(τ ^ 2 / (2 * γ ^ 2)))]

theorem zero_threshold (hg : S.tangent a ≠ 0) :
    (probes n 2).real {ω | ‖signature S a ω‖ ≤ 0} = 0 := by
  rw [two_probe_exact S a hg le_rfl]
  norm_num

end ABS.Gaussian
