import Mathlib.Analysis.InnerProductSpace.PiL2

/-! Exact real semantics, independent of solver tolerances and arithmetic policy. -/

noncomputable section
open Matrix WithLp
open scoped RealInnerProductSpace Matrix

namespace ABS

/-- Columns and row normals use the Euclidean norm, including in dimension zero. -/
abbrev Vec (ι : Type*) := EuclideanSpace ℝ ι

structure System (m n : Type*) where
  A : Matrix m n ℝ
  b : Vec m

inductive Status
  | unique
  | infinite
  | inconsistent
  deriving DecidableEq

namespace System

variable {m n : Type*} (S : System m n)

def row (i : m) : Vec n := toLp 2 (S.A i)

/-- The extra coordinate (none) is the right-hand side. -/
def augmented (i : m) : Vec (Option n) :=
  toLp 2 (fun j => j.elim (S.b i) (S.A i))

@[simp] theorem augmented_none (i : m) : S.augmented i none = S.b i := rfl
@[simp] theorem augmented_some (i : m) (j : n) : S.augmented i (some j) = S.A i j := rfl

variable [Fintype n] [DecidableEq n]

def eval : Vec n →ₗ[ℝ] Vec m := S.A.toEuclideanLin

def solutions : Set (Vec n) := {x | S.eval x = S.b}

def hasStatus : Status → Prop
  | .unique => ∃! x, x ∈ S.solutions
  | .infinite => S.solutions.Infinite
  | .inconsistent => S.solutions = ∅

theorem eval_apply (x : Vec n) (i : m) : S.eval x i = ⟪S.row i, x⟫ := by
  simp [eval, Matrix.toEuclideanLin_apply, Matrix.mulVec, row,
    EuclideanSpace.inner_eq_star_dotProduct, dotProduct_comm]

theorem mem_solutions_iff (x : Vec n) :
    x ∈ S.solutions ↔ ∀ i, ⟪S.row i, x⟫ = S.b i := by
  simp only [solutions, Set.mem_setOf_eq, ← S.eval_apply]
  exact ⟨fun h i => congrArg (fun v : Vec m => v i) h, fun h => by ext i; exact h i⟩

theorem zero_equations (m n : Type*) [Fintype n] [DecidableEq n] :
    (System.mk (0 : Matrix m n ℝ) 0).solutions = Set.univ := by
  ext x
  simp [solutions, eval]

theorem unique_iff :
    S.hasStatus .unique ↔ S.solutions.Nonempty ∧ Function.Injective S.eval := by
  constructor
  · rintro ⟨x, hx, h⟩
    refine ⟨⟨x, hx⟩, fun u v huv => ?_⟩
    have he : S.eval x = S.b := hx
    have hz : x + (u - v) ∈ S.solutions := by
      change S.eval _ = _
      rw [map_add, map_sub, huv, sub_self, add_zero, he]
    exact sub_eq_zero.mp (add_left_cancel ((h _ hz).trans (add_zero x).symm))
  · rintro ⟨⟨x, hx⟩, hinj⟩
    refine ⟨x, hx, fun y hy => hinj ?_⟩
    exact (show S.eval y = S.b from hy).trans (show S.eval x = S.b from hx).symm

/-- A solution and a nonzero null vector exhibit a whole line of distinct solutions. -/
theorem affine_line {x z : Vec n} (hx : x ∈ S.solutions) (hz : z ≠ 0)
    (hAz : S.eval z = 0) :
    Function.Injective (fun t : ℝ => x + t • z) ∧
      ∀ t : ℝ, x + t • z ∈ S.solutions := by
  refine ⟨fun _ _ h => smul_left_injective ℝ hz (add_left_cancel h), fun t => ?_⟩
  change S.eval _ = _
  rw [map_add, map_smul, hAz, smul_zero, add_zero]
  exact hx

theorem difference_null {x y : Vec n} (hx : x ∈ S.solutions)
    (hy : y ∈ S.solutions) (hne : x ≠ y) : x - y ≠ 0 ∧ S.eval (x - y) = 0 := by
  refine ⟨sub_ne_zero.mpr hne, ?_⟩
  rw [map_sub, show S.eval x = S.b from hx, show S.eval y = S.b from hy, sub_self]

theorem infinite_iff :
    S.hasStatus .infinite ↔ S.solutions.Nonempty ∧ ∃ z ≠ 0, S.eval z = 0 := by
  constructor
  · intro h
    obtain ⟨x, hx, y, hy, hne⟩ := (show S.solutions.Infinite from h).nontrivial
    exact ⟨⟨x, hx⟩, x - y, S.difference_null hx hy hne⟩
  · rintro ⟨⟨x, hx⟩, z, hz, hAz⟩
    obtain ⟨hi, hm⟩ := S.affine_line hx hz hAz
    exact Set.infinite_of_injective_forall_mem hi hm

/-- Every system has exactly one status, including rectangular and empty systems. -/
theorem status_trichotomy : ∃! s, S.hasStatus s := by
  classical
  by_cases h : S.solutions.Nonempty
  · have hc : ¬ S.hasStatus .inconsistent := h.ne_empty
    by_cases hi : Function.Injective S.eval
    · refine ⟨.unique, S.unique_iff.mpr ⟨h, hi⟩, ?_⟩
      intro s hs
      cases s with
      | unique => rfl
      | inconsistent => exact (hc hs).elim
      | infinite =>
        obtain ⟨_, z, hz, he⟩ := S.infinite_iff.mp hs
        exact (hz (hi (he.trans (map_zero S.eval).symm))).elim
    · obtain ⟨x, hx⟩ := h
      have hu : ¬ S.hasStatus .unique := fun hs => hi (S.unique_iff.mp hs).2
      have hn : ∃ y ∈ S.solutions, y ≠ x := by
        by_contra! hall
        exact hu ⟨x, hx, hall⟩
      obtain ⟨y, hy, hne⟩ := hn
      refine ⟨.infinite, S.infinite_iff.mpr ⟨⟨x, hx⟩, y - x, S.difference_null hy hx hne⟩, ?_⟩
      intro s hs
      cases s with
      | unique => exact (hu hs).elim
      | infinite => rfl
      | inconsistent => exact (hc hs).elim
  · refine ⟨.inconsistent, Set.not_nonempty_iff_eq_empty.mp h, ?_⟩
    intro s hs
    cases s with
    | unique => exact (h (S.unique_iff.mp hs).1).elim
    | infinite => exact (h (S.infinite_iff.mp hs).1).elim
    | inconsistent => rfl

variable [Fintype m] [DecidableEq m]

theorem transpose_pairing (x : Vec n) (y : Vec m) :
    ⟪S.eval x, y⟫ = ⟪x, S.Aᵀ.toEuclideanLin y⟫ := by
  simp [eval, EuclideanSpace.inner_eq_star_dotProduct,
    Matrix.toLin'_apply, Matrix.mulVec_transpose, Matrix.dotProduct_mulVec]

theorem left_null_iff (y : Vec m) :
    S.Aᵀ.toEuclideanLin y = 0 ↔ y ∈ (LinearMap.range S.eval)ᗮ := by
  rw [Submodule.mem_orthogonal]
  constructor
  · rintro h _ ⟨x, rfl⟩
    rw [S.transpose_pairing, h, inner_zero_right]
  · intro h
    apply (inner_self_eq_zero (𝕜 := ℝ)).mp
    rw [← S.transpose_pairing]
    exact h _ ⟨_, rfl⟩

theorem inconsistent_iff :
    S.hasStatus .inconsistent ↔ ∃ y : Vec m, S.Aᵀ.toEuclideanLin y = 0 ∧ ⟪y, S.b⟫ ≠ 0 := by
  classical
  constructor
  · intro h
    by_contra! hn
    have hb : S.b ∈ (LinearMap.range S.eval)ᗮᗮ :=
      (Submodule.mem_orthogonal _ _).mpr fun y hy => hn y ((S.left_null_iff y).mpr hy)
    rw [Submodule.orthogonal_orthogonal] at hb
    obtain ⟨x, hx⟩ := hb
    exact (Set.not_nonempty_iff_eq_empty.mpr h) ⟨x, hx⟩
  · rintro ⟨y, hy, hb⟩
    apply Set.not_nonempty_iff_eq_empty.mp
    rintro ⟨x, hx⟩
    apply hb
    exact (Submodule.mem_orthogonal' _ _).mp ((S.left_null_iff y).mp hy) _ ⟨x, hx⟩

end System
end ABS
