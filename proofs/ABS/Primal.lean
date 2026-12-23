import ABS.Cost
import Mathlib.LinearAlgebra.Matrix.Block

/-! Primal certificates. Both constructions recompute every right-hand side. -/
noncomputable section
open WithLp
open scoped RealInnerProductSpace NNReal ENNReal
namespace ABS

variable {m n : Type*} [Fintype n]

def fit (a : m → Vec n) (x : Vec n) : System m n :=
  ⟨Matrix.of fun i j => a i j, toLp 2 (fun i => ⟪a i, x⟫)⟩

theorem fit_row (a : m → Vec n) (x : Vec n) (i : m) : (fit a x).row i = a i := rfl

theorem fit_mem [DecidableEq n] (a : m → Vec n) (x : Vec n) : x ∈ (fit a x).solutions :=
  ((fit a x).mem_solutions_iff x).mpr fun _ => rfl

/-- Outward local bounds on coefficient and RHS changes, including unselected rows.
The last comparison is multiplication only, so a zero source row must be preserved. -/
structure RowBounds (D : System m n) (a : m → Vec n) (x : Vec n) (t : ℝ≥0) where
  u : m → ℝ
  v : m → ℝ
  coeff : ∀ i, ‖a i - D.row i‖ ≤ u i
  rhs : ∀ i, |⟪a i, x⟫ - D.b i| ≤ v i
  local_le : ∀ i, Real.sqrt (v i ^ 2 + u i ^ 2) ≤ t.val * ‖D.augmented i‖

theorem RowBounds.bound {D : System m n} {a : m → Vec n} {x : Vec n} {t : ℝ≥0}
    (h : RowBounds D a x t) : D.cost (fit a x) ≤ (t : ℝ≥0∞) := by
  rw [← ENNReal.ofReal_coe_nnreal]
  exact (D.cost_le _ t.property).mpr fun i =>
    (D.delta_bound (fit a x) i (h.coeff i) (h.rhs i)).trans (h.local_le i)

structure LU (m n : Type*) [Fintype n] [LinearOrder n] where
  select : n ↪ m
  scale : n → ℝ
  positive : ∀ i, 0 < scale i
  perm : Equiv.Perm n
  L : Matrix n n ℝ
  U : Matrix n n ℝ
  lower : L.BlockTriangular OrderDual.toDual
  unit : ∀ i, L i i = 1
  upper : U.BlockTriangular id
  diagonal : ∀ i, U i i ≠ 0
  x : Vec n

namespace LU
variable [LinearOrder n] (W : LU m n) (D : System m n)

/-- The row permutation acts on LU before the positive diagonal scaling. -/
def block := Matrix.diagonal W.scale * (W.L * W.U).submatrix W.perm id

theorem invertible : IsUnit W.block := by
  rw [Matrix.isUnit_iff_isUnit_det, block, Matrix.det_mul, Matrix.det_diagonal,
    Matrix.det_permute, Matrix.det_mul, Matrix.det_of_lowerTriangular _ W.lower,
    Matrix.det_of_upperTriangular W.upper, isUnit_iff_ne_zero]
  have hd : (∏ i, W.scale i) ≠ 0 := Finset.prod_ne_zero_iff.mpr fun i _ => (W.positive i).ne'
  have hu : (∏ i, W.U i i) ≠ 0 := Finset.prod_ne_zero_iff.mpr fun i _ => W.diagonal i
  simp [W.unit, hd, hu, Units.ne_zero]

def rows := Function.extend W.select (Rank.row W.block) D.row

theorem selected (i : n) : W.rows D (W.select i) = Rank.row W.block i :=
  W.select.injective.extend_apply _ _ i

theorem unselected {i : m} (h : i ∉ Set.range W.select) : W.rows D i = D.row i :=
  Function.extend_apply' _ _ i h

theorem unique : (fit (W.rows D) W.x).hasStatus .unique := by
  refine ⟨_, fit_mem _ _, fun y hy => ?_⟩
  have h : W.block.mulVec (ofLp y) = W.block.mulVec (ofLp W.x) := by
    funext i
    have e := ((fit (W.rows D) W.x).mem_solutions_iff y).mp hy (W.select i)
    change ⟪W.rows D (W.select i), y⟫ = ⟪W.rows D (W.select i), W.x⟫ at e
    rw [selected] at e
    simpa [Rank.row, System.row, EuclideanSpace.inner_eq_star_dotProduct,
      Matrix.mulVec, dotProduct_comm] using e
  exact congrArg (toLp 2) (Matrix.mulVec_injective_of_isUnit W.invertible h)

end LU

structure Line (n : Type*) where
  x : Vec n
  z : Vec n
  nz : z ≠ 0

namespace Line
variable (W : Line n) (D : System m n)

def rows (i : m) := D.row i - (⟪D.row i, W.z⟫ / ‖W.z‖ ^ 2) • W.z

theorem perpendicular (i : m) : ⟪W.rows D i, W.z⟫ = 0 := by
  rw [rows, inner_sub_left, real_inner_smul_left, real_inner_self_eq_norm_sq,
    div_mul_cancel₀ _ (pow_ne_zero 2 (norm_ne_zero_iff.mpr W.nz)), sub_self]

theorem kernel [DecidableEq n] : (fit (W.rows D) W.x).eval W.z = 0 := by
  ext i
  rw [System.eval_apply, fit_row, perpendicular]
  rfl

theorem solutions [DecidableEq n] :
    Function.Injective (fun t : ℝ => W.x + t • W.z) ∧
    ∀ t : ℝ, W.x + t • W.z ∈ (fit (W.rows D) W.x).solutions :=
  System.affine_line _ (fit_mem _ _) W.nz (W.kernel D)

theorem infinite [DecidableEq n] : (fit (W.rows D) W.x).hasStatus .infinite :=
  (System.infinite_iff _).mpr ⟨⟨_, fit_mem _ _⟩, W.z, W.nz, W.kernel D⟩

def shift (i : m) := |⟪D.row i, W.z⟫| / ‖W.z‖

theorem coeff (i : m) : ‖W.rows D i - D.row i‖ = W.shift D i := by
  have hn := norm_ne_zero_iff.mpr W.nz
  rw [rows, sub_right_comm, sub_self, zero_sub, norm_neg, norm_smul, Real.norm_eq_abs,
    abs_div, abs_of_nonneg (sq_nonneg ‖W.z‖), shift]
  field_simp

theorem rhs (i : m) : |⟪W.rows D i, W.x⟫ - D.b i| ≤
    |⟪D.row i, W.x⟫ - D.b i| + W.shift D i * ‖W.x‖ := by
  have h := abs_real_inner_le_norm (W.rows D i - D.row i) W.x
  rw [inner_sub_left, coeff] at h
  rw [show ⟪W.rows D i, W.x⟫ - D.b i = (⟪D.row i, W.x⟫ - D.b i) +
      (⟪W.rows D i, W.x⟫ - ⟪D.row i, W.x⟫) by ring]
  exact (abs_add_le _ _).trans (add_le_add le_rfl h)

def bounds (t : ℝ≥0) (h : ∀ i, Real.sqrt
    ((|⟪D.row i, W.x⟫ - D.b i| + W.shift D i * ‖W.x‖)^2 + W.shift D i ^ 2)
      ≤ t.val * ‖D.augmented i‖) : RowBounds D (W.rows D) W.x t :=
  ⟨W.shift D, fun i => |⟪D.row i, W.x⟫ - D.b i| + W.shift D i * ‖W.x‖,
    fun i => (W.coeff D i).le, W.rhs D, h⟩

end Line
end ABS
