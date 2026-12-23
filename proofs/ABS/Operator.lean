import ABS.System
import Mathlib.Analysis.InnerProductSpace.Adjoint
import Mathlib.LinearAlgebra.Matrix.Rank
import Mathlib.Tactic.Linarith
import Mathlib.Tactic.NormNum

/-! Euclidean operators for the two rank arguments in §3. -/
noncomputable section
open ContinuousLinearMap
open scoped RealInnerProductSpace Matrix
namespace ABS.Rank

variable {m n r : Type*} [Fintype m] [Fintype n] [Fintype r]

/-- Take the induced 2-norm on this map. No matrix norm instance is used. -/
def op [DecidableEq n] (A : Matrix m n ℝ) : Vec n →L[ℝ] Vec m :=
  A.toEuclideanLin.toContinuousLinearMap

def row (A : Matrix m n ℝ) (i : m) := (System.mk A 0).row i

def frob (A : Matrix m n ℝ) := Real.sqrt (∑ i, ∑ j, (A i j) ^ 2)

theorem op_apply [DecidableEq n] (A : Matrix m n ℝ) (v : Vec n) (i : m) :
    op A v i = ⟪row A i, v⟫ := (System.mk A 0).eval_apply v i

theorem op_transpose [DecidableEq m] [DecidableEq n] (A : Matrix m n ℝ) :
    op Aᵀ = adjoint (op A) := by
  unfold op
  rw [← Matrix.conjTranspose_eq_transpose_of_trivial, Matrix.toEuclideanLin_conjTranspose_eq_adjoint,
    LinearMap.adjoint_toContinuousLinearMap]

theorem transpose_norm [DecidableEq m] [DecidableEq n] (A : Matrix m n ℝ) : ‖op Aᵀ‖ = ‖op A‖ := by
  rw [op_transpose, LinearIsometryEquiv.norm_map]

theorem op_sub [DecidableEq n] (A B : Matrix m n ℝ) : op (A - B) = op A - op B := by
  unfold op
  rw [map_sub]
  rfl

theorem op_mul [DecidableEq n] [DecidableEq r] (A : Matrix m n ℝ) (B : Matrix n r ℝ) :
    op (A * B) = op A ∘L op B := by
  ext x i
  simp [op, Matrix.toEuclideanLin_apply, Matrix.mulVec_mulVec]

theorem op_one [DecidableEq n] : op (1 : Matrix n n ℝ) = ContinuousLinearMap.id ℝ (Vec n) := by
  ext x i
  simp [op, Matrix.toEuclideanLin_apply]

theorem op_rank [DecidableEq n] (A : Matrix m n ℝ) :
    Module.finrank ℝ (LinearMap.range (op A).toLinearMap) = A.rank := by
  change Module.finrank ℝ (LinearMap.range A.toEuclideanLin) = _
  rw [Matrix.toEuclideanLin_eq_toLin]
  exact (A.rank_eq_finrank_range_toLin _ _).symm

theorem frob_rows (A : Matrix m n ℝ) :
    frob A = Real.sqrt (∑ i, ‖row A i‖ ^ 2) := by
  simp [frob, EuclideanSpace.norm_sq_eq, Real.norm_eq_abs, row, System.row]

theorem op_le_frob [DecidableEq n] (A : Matrix m n ℝ) : ‖op A‖ ≤ frob A := by
  rw [frob_rows]
  refine opNorm_le_bound _ (Real.sqrt_nonneg _) fun v => ?_
  apply (sq_le_sq₀ (norm_nonneg _) (by positivity)).mp
  rw [EuclideanSpace.norm_sq_eq, mul_pow, Real.sq_sqrt (Finset.sum_nonneg fun _ _ => sq_nonneg _),
    Finset.sum_mul]
  refine Finset.sum_le_sum fun i _ => ?_
  rw [op_apply, Real.norm_eq_abs, ← mul_pow]
  exact pow_le_pow_left₀ (abs_nonneg _) (abs_real_inner_le_norm _ _) 2

def aggregate (ε : m → ℝ) := Real.sqrt (∑ i, ε i ^ 2)

theorem row_bounds [DecidableEq m] [DecidableEq n] (A : Matrix m n ℝ) (ε : m → ℝ)
    (h : ∀ i, ‖row A i‖ ≤ ε i) :
    frob A ≤ aggregate ε ∧ ‖op A‖ ≤ aggregate ε ∧ ‖op Aᵀ‖ ≤ aggregate ε := by
  rw [transpose_norm]
  have he : frob A ≤ aggregate ε := by
    rw [frob_rows]
    exact Real.sqrt_le_sqrt (Finset.sum_le_sum fun i _ =>
      pow_le_pow_left₀ (norm_nonneg _) (h i) 2)
  exact ⟨he, (op_le_frob A).trans he, (op_le_frob A).trans he⟩

def gram (Q : Vec r →L[ℝ] Vec n) := adjoint Q ∘L Q - ContinuousLinearMap.id ℝ (Vec r)

theorem gram_matrix [DecidableEq n] [DecidableEq r] (Q : Matrix n r ℝ) : gram (op Q) = op (Qᵀ * Q - 1) := by
  rw [op_sub, op_mul, op_one, op_transpose, gram]

theorem gram_lower (Q : Vec r →L[ℝ] Vec n) {η : ℝ}
    (hg : ‖gram Q‖ ≤ η) (hη : η < 1) (v : Vec r) :
    Real.sqrt (1 - η) * ‖v‖ ≤ ‖Q v‖ := by
  have h' := (neg_le_abs ⟪gram Q v, v⟫).trans (abs_real_inner_le_norm _ _)
  have hb := h'.trans (mul_le_mul_of_nonneg_right
    (((gram Q).le_opNorm v).trans (mul_le_mul_of_nonneg_right hg (norm_nonneg v))) (norm_nonneg v))
  simp only [gram, sub_apply, comp_apply, id_apply, inner_sub_left, adjoint_inner_left,
    real_inner_self_eq_norm_sq] at hb
  apply (sq_le_sq₀ (by positivity) (norm_nonneg _)).mp
  rw [mul_pow, Real.sq_sqrt (sub_nonneg.mpr hη.le)]
  linarith only [hb]

theorem compose_bound (U : Vec m →L[ℝ] Vec n) (V : Vec r →L[ℝ] Vec m)
    {u v : ℝ} (hu : ‖U‖ ≤ u) (hv : ‖V‖ ≤ v) : ‖U ∘L V‖ ≤ u * v :=
  (opNorm_comp_le U V).trans (mul_le_mul hu hv (norm_nonneg _) ((norm_nonneg _).trans hu))

theorem perturb_lower (U V : Vec r →L[ℝ] Vec n) {b δ : ℝ}
    (h : ∀ x, b * ‖x‖ ≤ ‖U x‖) (he : ‖V - U‖ ≤ δ) (x : Vec r) :
    (b - δ) * ‖x‖ ≤ ‖V x‖ := by
  have h₁ := ((V - U).le_opNorm x).trans (mul_le_mul_of_nonneg_right he (norm_nonneg x))
  rw [sub_apply, norm_sub_rev] at h₁
  linarith only [h x, (norm_sub_norm_le (U x) (V x)).trans h₁]

theorem injective_of_lower (U : Vec r →L[ℝ] Vec n) {b : ℝ}
    (hb : 0 < b) (h : ∀ x, b * ‖x‖ ≤ ‖U x‖) : Function.Injective U := by
  intro x y he
  by_contra hne
  have hp := (mul_pos hb (norm_pos_iff.mpr (sub_ne_zero.mpr hne))).trans_le (h (x - y))
  rw [map_sub, he, sub_self, norm_zero] at hp
  exact lt_irrefl _ hp

end ABS.Rank
