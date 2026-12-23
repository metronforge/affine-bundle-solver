import ABS.System
import Mathlib.Probability.Distributions.Gaussian.Real

/-! The fixed-direction model of Lemma 5.1. Each sample is a finite array
of independent N(0,1) scalars. Directions are parameters outside the sample. -/
noncomputable section
open MeasureTheory ProbabilityTheory WithLp
open scoped NNReal RealInnerProductSpace
namespace ABS.Gaussian

abbrev standard (n : Type*) [Fintype n] : Measure (n → ℝ) :=
  Measure.pi fun _ => gaussianReal 0 1

abbrev Sample (n : Type*) (s : ℕ) := Fin s → n → ℝ
abbrev probes (n : Type*) [Fintype n] (s : ℕ) : Measure (Sample n s) :=
  Measure.pi fun _ => standard n

variable {n : Type*} [Fintype n] {s : ℕ}

def column (j : Fin s) (ω : Sample n s) : Vec n := toLp 2 (ω j)

theorem measurable_column (j : Fin s) : Measurable (column (n := n) j) :=
  (PiLp.continuous_toLp 2 (fun _ : n => ℝ)).measurable.comp (measurable_pi_apply j)

theorem independent_columns : iIndepFun (column (n := n)) (probes n s) :=
  iIndepFun_pi (X := fun _ : Fin s => (toLp 2 : (n → ℝ) → Vec n))
    (μ := fun _ => standard n) fun _ =>
      (PiLp.continuous_toLp 2 (fun _ : n => ℝ)).measurable.aemeasurable

omit [Fintype n] in
/-- Close the scalar law under independent sums, including degenerate coordinates. -/
private theorem sum_law {Ω : Type*} [MeasurableSpace Ω] {P : Measure Ω}
    [IsProbabilityMeasure P] (X : n → Ω → ℝ) (v : n → ℝ≥0)
    (hm : ∀ i, Measurable (X i)) (hi : iIndepFun X P)
    (hl : ∀ i, P.map (X i) = gaussianReal 0 (v i)) (t : Finset n) :
    P.map (∑ i ∈ t, X i) = gaussianReal 0 (∑ i ∈ t, v i) := by
  classical
  induction t using Finset.induction_on with
  | empty =>
    rw [Finset.sum_empty, Finset.sum_empty, gaussianReal_zero_var]
    change P.map (fun _ => (0 : ℝ)) = _
    simp [Measure.map_const]
  | @insert i t h ih =>
    rw [Finset.sum_insert h, Finset.sum_insert h]
    simpa only [zero_add] using gaussianReal_add_gaussianReal_of_indepFun
      (hi.indepFun_finset_sum_of_notMem hm h).symm (hl i) ih

def form (g : Vec n) (x : n → ℝ) := ⟪g, toLp 2 x⟫

theorem measurable_form (g : Vec n) : Measurable (form g) :=
  (continuous_const.inner (PiLp.continuous_toLp 2 (fun _ : n => ℝ))).measurable

theorem form_law (g : Vec n) :
    (standard n).map (form g) = gaussianReal 0 (‖g‖₊ ^ 2) := by
  let X (i : n) (x : n → ℝ) := g i * x i
  let v (i : n) : ℝ≥0 := ⟨g i ^ 2, sq_nonneg _⟩
  have hm (i : n) : Measurable (X i) := (measurable_pi_apply i).const_mul _
  have hi : iIndepFun X (standard n) :=
    iIndepFun_pi (X := fun i : n => (fun t : ℝ => g i * t))
      (μ := fun _ => gaussianReal 0 1) fun i => (measurable_id'.const_mul _).aemeasurable
  have hl (i : n) : (standard n).map (X i) = gaussianReal 0 (v i) := by
    change (standard n).map ((fun t => g i * t) ∘ Function.eval i) = _
    rw [← Measure.map_map (measurable_id'.const_mul (g i))
      (measurePreserving_eval (fun _ : n => gaussianReal 0 1) i).measurable,
      (measurePreserving_eval (fun _ : n => gaussianReal 0 1) i).map_eq,
      gaussianReal_map_const_mul, mul_zero, mul_one]
  have hv : ∑ i, v i = ‖g‖₊ ^ 2 := by
    apply NNReal.eq
    simp [v, EuclideanSpace.norm_sq_eq, Real.norm_eq_abs]
  have he : form g = ∑ i, X i := by
    funext x
    simp [form, EuclideanSpace.inner_eq_star_dotProduct, dotProduct, X, Finset.sum_apply, mul_comm]
  rw [he, sum_law X v hm hi hl, hv]

def projection (g : Vec n) (j : Fin s) (ω : Sample n s) := ⟪g, column j ω⟫

theorem measurable_projection (g : Vec n) (j : Fin s) : Measurable (projection g j) :=
  (measurable_form g).comp (measurable_pi_apply j)

theorem projection_law (g : Vec n) (j : Fin s) :
    (probes n s).map (projection g j) = gaussianReal 0 (‖g‖₊ ^ 2) := by
  change (probes n s).map (form g ∘ Function.eval j) = _
  rw [← Measure.map_map (measurable_form g) (measurable_pi_apply j),
    (measurePreserving_eval (fun _ : Fin s => standard n) j).map_eq, form_law]

theorem variance_projection (g : Vec n) (j : Fin s) :
    Var[projection g j; probes n s] = ‖g‖ ^ 2 := by
  have h := variance_map (X := id) measurable_id.aemeasurable
    (μ := probes n s) (measurable_projection g j).aemeasurable
  rw [projection_law, variance_id_gaussianReal] at h
  simpa using h.symm

/-- Identity covariance in bilinear form, for arbitrary test vectors. -/
theorem identity_covariance (g h : Vec n) (j : Fin s) :
    cov[projection g j, projection h j; probes n s] = ⟪g, h⟫ := by
  have hm (v : Vec n) : MemLp (projection v j) 2 (probes n s) := by
    apply (memLp_map_measure_iff (g := id) measurable_id.aestronglyMeasurable
      (measurable_projection v j).aemeasurable).mp
    rw [projection_law]
    exact memLp_id_gaussianReal' _ (by norm_num)
  have he : projection (g + h) j = projection g j + projection h j := by
    funext ω
    exact inner_add_left _ _ _
  have v := variance_projection (g + h) j
  rw [← covariance_self (measurable_projection _ _).aemeasurable, he,
    covariance_add_left (hm g) (hm h) ((hm g).add (hm h)),
    covariance_add_right (hm g) (hm g) (hm h), covariance_add_right (hm h) (hm g) (hm h),
    covariance_self (hm g).aemeasurable, covariance_self (hm h).aemeasurable,
    covariance_comm (projection h j) (projection g j), variance_projection, variance_projection,
    norm_add_sq_real] at v
  linarith

theorem independent_projections (g : Vec n) :
    iIndepFun (projection g) (probes n s) :=
  iIndepFun_pi (X := fun _ : Fin s => form g)
    (μ := fun _ => standard n) fun _ => (measurable_form _).aemeasurable

theorem zero_direction (j : Fin s) :
    (probes n s).map (projection (0 : Vec n) j) = Measure.dirac 0 := by
  simp [projection_law, gaussianReal_zero_var]

theorem nonzero_ae {g : Vec n} (hg : g ≠ 0) :
    ∀ᵐ ω ∂probes n s, ∀ j, projection g j ω ≠ 0 := by
  rw [ae_all_iff]
  intro j
  haveI : NoAtoms (gaussianReal 0 (‖g‖₊ ^ 2)) :=
    noAtoms_gaussianReal (pow_ne_zero _ (nnnorm_ne_zero_iff.mpr hg))
  have h := measure_singleton (μ := gaussianReal 0 (‖g‖₊ ^ 2)) (0 : ℝ)
  rw [← projection_law g j, Measure.map_apply (measurable_projection g j)
    (measurableSet_singleton _)] at h
  simpa [ae_iff, Set.preimage] using h

def normalized (g : Vec n) (j : Fin s) (ω : Sample n s) := projection g j ω / ‖g‖

theorem measurable_normalized (g : Vec n) (j : Fin s) : Measurable (normalized g j) :=
  (measurable_projection g j).div_const _

theorem independent_normalized (g : Vec n) :
    iIndepFun (normalized g) (probes n s) :=
  (independent_projections g).comp (fun _ x => x / ‖g‖) fun _ => measurable_id'.div_const _

theorem normalized_law {g : Vec n} (hg : g ≠ 0) (j : Fin s) :
    (probes n s).map (normalized g j) = gaussianReal 0 1 := by
  have he : normalized g j = (fun x => ‖g‖⁻¹ * x) ∘ projection g j := by
    funext ω
    simp [normalized, div_eq_mul_inv, mul_comm]
  rw [he, ← Measure.map_map (measurable_id'.const_mul _) (measurable_projection g j),
    projection_law, gaussianReal_map_const_mul, mul_zero]
  congr 1
  apply NNReal.eq
  simp [inv_pow, norm_ne_zero_iff.mpr hg]

theorem joint_law {g : Vec n} (hg : g ≠ 0) :
    (probes n s).map (fun ω j => normalized g j ω) = standard (Fin s) := by
  rw [(iIndepFun_iff_map_fun_eq_pi_map
    (fun j => (measurable_normalized g j).aemeasurable)).mp (independent_normalized g)]
  simp only [normalized_law hg, standard]

end ABS.Gaussian
