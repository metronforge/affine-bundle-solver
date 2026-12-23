import ABS.Operator
import Mathlib.Analysis.InnerProductSpace.Spectrum

/-! The exact two-pass operator on the computed column space (Lemma 3.3). -/
noncomputable section
open ContinuousLinearMap Submodule
open scoped Matrix RealInnerProductSpace
namespace ABS.Rank

variable {n r : Type*} [Fintype n] [Fintype r]

/-- Transport each eigenvector through W. A vector killed by W can only
contribute eigenvalue zero. The empty orthonormal basis is allowed. -/
private theorem compare_norm (S : Vec n →L[ℝ] Vec n) (T : Vec r →L[ℝ] Vec r)
    (W : Vec n →L[ℝ] Vec r) (hs : S.toLinearMap.IsSymmetric)
    (hw : ∀ x, T (W x) = W (S x)) (hk : ∀ x, W x = 0 → S x = 0) :
    ‖S‖ ≤ ‖T‖ := by
  let b := hs.eigenvectorBasis rfl
  have bound (i : Fin (Module.finrank ℝ (Vec n))) :
      ‖(hs.eigenvalues rfl i : ℝ)‖ ≤ ‖T‖ := by
    have he : S (b i) = (hs.eigenvalues rfl i : ℝ) • b i := hs.apply_eigenvectorBasis rfl i
    by_cases h : W (b i) = 0
    · rw [hk _ h] at he
      have e := (smul_eq_zero.mp he.symm).resolve_right (b.orthonormal.ne_zero i)
      rw [e, norm_zero]
      exact norm_nonneg _
    · have hb := T.le_opNorm (W (b i))
      rw [hw, he, map_smul, norm_smul] at hb
      exact le_of_mul_le_mul_right hb (norm_pos_iff.mpr h)
  refine opNorm_le_bound _ (norm_nonneg _) fun x => ?_
  apply (sq_le_sq₀ (norm_nonneg _) (by positivity)).mp
  rw [← b.repr.norm_map (S x), ← b.repr.norm_map x, EuclideanSpace.norm_sq_eq,
    mul_pow, EuclideanSpace.norm_sq_eq, Finset.mul_sum]
  refine Finset.sum_le_sum fun i _ => ?_
  have he : b.repr (S x) i = (hs.eigenvalues rfl i : ℝ) * b.repr x i :=
    hs.eigenvectorBasis_apply_self_apply rfl x i
  rw [he, norm_mul, mul_pow]
  exact mul_le_mul_of_nonneg_right (pow_le_pow_left₀ (norm_nonneg _) (bound i) 2) (sq_nonneg _)

variable (Q : Vec r →L[ℝ] Vec n)

abbrev proj := (LinearMap.range Q).starProjection
def onePass := ContinuousLinearMap.id ℝ (Vec n) - Q ∘L adjoint Q
def twoPass := onePass Q ∘L onePass Q
def exactResidual := ContinuousLinearMap.id ℝ (Vec n) - proj Q
private def defect := Q ∘L adjoint Q - proj Q

theorem computed_distance (a : Vec n) :
    ‖exactResidual Q a‖ = ⨅ z : LinearMap.range Q, ‖a - (z : Vec n)‖ :=
  starProjection_minimal a

theorem proj_mul (x : Vec r) : proj Q (Q x) = Q x :=
  starProjection_eq_self_iff.mpr ⟨x, rfl⟩

theorem adjoint_proj (x : Vec n) : adjoint Q (proj Q x) = adjoint Q x := by
  have h : x - proj Q x ∈ (LinearMap.range Q)ᗮ :=
    sub_starProjection_mem_orthogonal x
  rw [Q.orthogonal_range, LinearMap.mem_ker] at h
  change adjoint Q (x - proj Q x) = 0 at h
  rw [map_sub, sub_eq_zero] at h
  exact h.symm

theorem on_complement {x : Vec n} (hx : x ∈ (LinearMap.range Q)ᗮ) :
    twoPass Q x = x ∧ exactResidual Q x = x := by
  have hp : proj Q x = 0 := by rwa [proj, starProjection_apply_eq_zero_iff]
  rw [Q.orthogonal_range, LinearMap.mem_ker] at hx
  change adjoint Q x = 0 at hx
  simp [twoPass, onePass, exactResidual, hx, hp]

private theorem defect_symmetric : (defect Q).toLinearMap.IsSymmetric := by
  intro x y
  change ⟪Q (adjoint Q x) - proj Q x, y⟫ = ⟪x, Q (adjoint Q y) - proj Q y⟫
  rw [inner_sub_left, inner_sub_right, ← adjoint_inner_right Q, ← adjoint_inner_left Q]
  rw [(LinearMap.range Q).inner_starProjection_left_eq_right]

private theorem defect_norm (hq : Function.Injective Q) : ‖defect Q‖ = ‖gram Q‖ := by
  apply le_antisymm
  · apply compare_norm _ _ (adjoint Q) (defect_symmetric Q)
    · intro x
      simp only [defect, gram, sub_apply, comp_apply, id_apply, map_sub, adjoint_proj]
    · intro x hx
      have hp : proj Q x = 0 := by
        rw [proj, starProjection_apply_eq_zero_iff, Q.orthogonal_range, LinearMap.mem_ker]
        exact hx
      simp [defect, hx, hp]
  · have hs : (gram Q).toLinearMap.IsSymmetric := by
      apply isSelfAdjoint_iff_isSymmetric.mp
      rw [isSelfAdjoint_iff', gram, map_sub, adjoint_comp, adjoint_adjoint, adjoint_id]
    apply compare_norm _ _ Q hs
    · intro x
      simp only [defect, gram, sub_apply, comp_apply, id_apply, map_sub, proj_mul]
    · intro x hx
      rw [hq (hx.trans (map_zero Q).symm), map_zero]

private theorem error_square :
    twoPass Q - exactResidual Q = adjoint (defect Q) ∘L defect Q := by
  rw [(defect_symmetric Q).clm_adjoint_eq]
  apply ContinuousLinearMap.ext
  intro x
  have hp : proj Q (proj Q x) = proj Q x :=
    starProjection_eq_self_iff.mpr ((LinearMap.range Q).starProjection_apply_mem x)
  simp only [defect, twoPass, onePass, exactResidual, sub_apply, comp_apply, id_apply, map_sub,
    adjoint_proj, proj_mul, hp]
  abel

theorem two_pass_identity (hq : Function.Injective Q) :
    ‖twoPass Q - exactResidual Q‖ = ‖gram Q‖ ^ 2 := by
  rw [error_square, norm_adjoint_comp_self, defect_norm Q hq, sq]

theorem residual_norm (hq : Function.Injective Q) {a : Vec n} (ha : ‖a‖ = 1) :
    |‖twoPass Q a‖ - ‖exactResidual Q a‖| ≤ ‖gram Q‖ ^ 2 := by
  have he := (twoPass Q - exactResidual Q).le_opNorm a
  rw [sub_apply, two_pass_identity Q hq, ha, mul_one] at he
  exact (abs_norm_sub_norm_le _ _).trans he

/-- Orthonormal columns make the exact operators identical on all inputs. -/
theorem orthonormal_exact (h : adjoint Q ∘L Q = ContinuousLinearMap.id ℝ (Vec r)) :
    twoPass Q = exactResidual Q := by
  have hg : gram Q = 0 := sub_eq_zero.mpr h
  have hq : Function.Injective Q := by
    intro x y he
    have hx (v : Vec r) : adjoint Q (Q v) = v := DFunLike.congr_fun h v
    rw [← hx x, ← hx y, he]
  apply sub_eq_zero.mp
  rw [← norm_eq_zero, two_pass_identity Q hq, hg, norm_zero, zero_pow (by decide : 2 ≠ 0)]

theorem orthonormal_columns [DecidableEq n] [DecidableEq r] (A : Matrix n r ℝ)
    (h : Aᵀ * A = 1) : twoPass (op A) = exactResidual (op A) := by
  apply orthonormal_exact
  rw [← op_transpose, ← op_mul, h, op_one]

/-- The inequality holds even if the Frobenius bound is too large to be useful. -/
theorem envelope [DecidableEq n] [DecidableEq r] (A : Matrix n r ℝ)
    (hq : Function.Injective (op A)) {a : Vec n} (ha : ‖a‖ = 1) :
    let μ := ‖twoPass (op A) a‖
    let d := ‖exactResidual (op A) a‖
    let η := frob (Aᵀ * A - 1)
    |μ - d| ≤ ‖gram (op A)‖ ^ 2 ∧ ‖gram (op A)‖ ^ 2 ≤ η ^ 2 ∧
      max 0 (μ - η ^ 2) ≤ d ∧ d ≤ μ + η ^ 2 := by
  have h := residual_norm _ hq ha
  have hb : ‖gram (op A)‖ ^ 2 ≤ frob (Aᵀ * A - 1) ^ 2 := by
    rw [gram_matrix]
    exact pow_le_pow_left₀ (norm_nonneg _) (op_le_frob _) 2
  obtain ⟨hl, hu⟩ := abs_le.mp (h.trans hb)
  exact ⟨h, hb, max_le (norm_nonneg _) (by linarith only [hu]), by linarith only [hl]⟩

end ABS.Rank
