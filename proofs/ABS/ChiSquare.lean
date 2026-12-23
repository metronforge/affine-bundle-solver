import ABS.Gaussian
import Mathlib.Analysis.SpecialFunctions.PolarCoord
import Mathlib.MeasureTheory.Integral.IntervalIntegral.FundThmCalculus

/-! A reference chi-square law and the exact disk probability for two degrees of freedom. -/
noncomputable section
open MeasureTheory ProbabilityTheory Set
open scoped Real ENNReal
namespace ABS.Gaussian

def sumSquares {s : ℕ} (x : Fin s → ℝ) := ∑ i, x i ^ 2

theorem measurable_sumSquares {s : ℕ} : Measurable (sumSquares (s := s)) := by
  unfold sumSquares
  fun_prop

/-- Reference law built solely from s independent scalar standard normals. -/
def chiSquare (s : ℕ) : Measure ℝ := (standard (Fin s)).map sumSquares

instance (s : ℕ) : IsProbabilityMeasure (chiSquare s) :=
  Measure.isProbabilityMeasure_map measurable_sumSquares.aemeasurable

private def disk (t : ℝ) := {z : ℝ × ℝ | z.1 ^ 2 + z.2 ^ 2 ≤ t ^ 2}

private theorem disk_measurable (t : ℝ) : MeasurableSet (disk t) :=
  measurableSet_le (by fun_prop) measurable_const

private theorem radial_integral {t : ℝ} (ht : 0 ≤ t) :
    (∫ r in Ioc 0 t, r * Real.exp (-r ^ 2 / 2)) = 1 - Real.exp (-t ^ 2 / 2) := by
  have hd (r : ℝ) : HasDerivAt (fun x : ℝ => -Real.exp (-x ^ 2 / 2))
      (r * Real.exp (-r ^ 2 / 2)) r := by
    convert (((((hasDerivAt_id' r).pow 2).neg).div_const 2).exp).neg using 1
    simp only [Pi.neg_apply, Pi.pow_apply]
    ring
  rw [← intervalIntegral.integral_of_le ht,
    intervalIntegral.integral_eq_sub_of_hasDerivAt (fun x _ => hd x)
      (Continuous.intervalIntegrable (by fun_prop) _ _)]
  norm_num
  ring

private theorem density_polar (p : ℝ × ℝ) :
    gaussianPDFReal 0 1 (polarCoord.symm p).1 * gaussianPDFReal 0 1 (polarCoord.symm p).2 =
      Real.exp (-p.1 ^ 2 / 2) * (2 * π)⁻¹ := by
  have he : (polarCoord.symm p).1 ^ 2 + (polarCoord.symm p).2 ^ 2 = p.1 ^ 2 := by
    change (p.1 * Real.cos p.2) ^ 2 + (p.1 * Real.sin p.2) ^ 2 = _
    rw [mul_pow, mul_pow, ← mul_add, Real.cos_sq_add_sin_sq, mul_one]
  simp only [gaussianPDFReal, sub_zero, NNReal.coe_one, mul_one]
  rw [mul_mul_mul_comm, ← Real.exp_add, ← sq, inv_pow, Real.sq_sqrt (by positivity)]
  rw [show -(polarCoord.symm p).1 ^ 2 / 2 + -(polarCoord.symm p).2 ^ 2 / 2 =
    -p.1 ^ 2 / 2 by linarith only [he], mul_comm]

private theorem disk_integral {t : ℝ} (ht : 0 ≤ t) :
    (∫ z : ℝ × ℝ, (gaussianPDFReal 0 1 z.1 * gaussianPDFReal 0 1 z.2) *
      (disk t).indicator (1 : ℝ × ℝ → ℝ) z) = 1 - Real.exp (-t ^ 2 / 2) := by
  let f := (Iic t).indicator (fun r : ℝ => r * Real.exp (-r ^ 2 / 2))
  rw [← integral_comp_polarCoord_symm]
  calc
    _ = ∫ p in polarCoord.target, f p.1 * (2 * π)⁻¹ := by
      apply setIntegral_congr_fun polarCoord.open_target.measurableSet
      intro p hp
      have hr : 0 < p.1 := hp.1
      have he : polarCoord.symm p ∈ disk t ↔ p.1 ≤ t := by
        change (p.1 * Real.cos p.2) ^ 2 + (p.1 * Real.sin p.2) ^ 2 ≤ t ^ 2 ↔ _
        rw [mul_pow, mul_pow, ← mul_add, Real.cos_sq_add_sin_sq, mul_one, sq_le_sq₀ hr.le ht]
      dsimp only
      rw [smul_eq_mul, density_polar]
      by_cases h : p.1 ≤ t
      · rw [indicator_of_mem (he.mpr h), show f p.1 = _ from
          indicator_of_mem (show p.1 ∈ Iic t from h) _]
        simp only [Pi.one_apply]
        ring
      · rw [indicator_of_notMem (mt he.mp h), show f p.1 = 0 from
          indicator_of_notMem (show p.1 ∉ Iic t from h) _, mul_zero, mul_zero, zero_mul]
    _ = (∫ r in Ioi 0, f r) * (∫ _θ in Ioo (-π) π, (2 * π)⁻¹) := by
      rw [Measure.volume_eq_prod]
      exact setIntegral_prod_mul f (fun _ => (2 * π)⁻¹) _ _
    _ = _ := by
      unfold f
      rw [setIntegral_indicator measurableSet_Iic, Ioi_inter_Iic, radial_integral ht,
        setIntegral_const, Real.volume_real_Ioo, smul_eq_mul, max_eq_left (by linarith [Real.pi_pos]),
        show π - -π = 2 * π by ring, mul_inv_cancel₀ (by positivity), mul_one]

private theorem disk_mass {t : ℝ} (ht : 0 ≤ t) :
    ((gaussianReal 0 1).prod (gaussianReal 0 1)).real (disk t) =
      1 - Real.exp (-t ^ 2 / 2) := by
  rw [gaussianReal_of_var_ne_zero 0 one_ne_zero,
    prod_withDensity (measurable_gaussianPDF _ _) (measurable_gaussianPDF _ _),
    ← Measure.volume_eq_prod, ← integral_indicator_one (disk_measurable t),
    integral_withDensity_eq_integral_toReal_smul
      (show Measurable (fun z : ℝ × ℝ => gaussianPDF 0 1 z.1 * gaussianPDF 0 1 z.2) from
        ((measurable_gaussianPDF _ _).comp measurable_fst).mul
          ((measurable_gaussianPDF _ _).comp measurable_snd))
      (ae_of_all _ fun _ => ENNReal.mul_lt_top gaussianPDF_lt_top gaussianPDF_lt_top)]
  simp only [ENNReal.toReal_mul, toReal_gaussianPDF, smul_eq_mul]
  exact disk_integral ht

theorem chiSquare_two {t : ℝ} (ht : 0 ≤ t) :
    (chiSquare 2).real (Iic (t ^ 2)) = 1 - Real.exp (-t ^ 2 / 2) := by
  rw [← disk_mass ht, Measure.real, Measure.real, chiSquare,
    Measure.map_apply measurable_sumSquares measurableSet_Iic]
  have hp := measurePreserving_piFinTwo (fun _ : Fin 2 => gaussianReal 0 1)
  rw [← hp.map_eq, Measure.map_apply hp.measurable (disk_measurable t)]
  congr 2
  ext x
  change (∑ i : Fin 2, x i ^ 2) ≤ t ^ 2 ↔ x 0 ^ 2 + x 1 ^ 2 ≤ t ^ 2
  rw [Fin.sum_univ_two]

end ABS.Gaussian
