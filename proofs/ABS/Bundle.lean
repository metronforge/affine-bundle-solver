import ABS.System
import Mathlib.Analysis.InnerProductSpace.Dual
import Mathlib.LinearAlgebra.AffineSpace.AffineSubspace.Basic

/-! Functional bundles and their canonical coordinates (Definition 2.1, Proposition 2.2). -/
noncomputable section
open Submodule
open scoped RealInnerProductSpace

namespace ABS

variable {V : Type*} [NormedAddCommGroup V] [InnerProductSpace ℝ V]

/-- The functional is defined only on the normal space. -/
structure Bundle (V : Type*) [NormedAddCommGroup V] [InnerProductSpace ℝ V] where
  R : Submodule ℝ V
  ell : R →ₗ[ℝ] ℝ

/-- Storing the normal space determines the orthogonal projector uniquely. -/
@[ext] structure State (V : Type*) [NormedAddCommGroup V] [InnerProductSpace ℝ V] where
  R : Submodule ℝ V
  x : V
  hx : x ∈ R

variable [FiniteDimensional ℝ V]

namespace State
variable (S : State V)

abbrev P := S.R.starProjection

def solutions : Set V := {z | S.P z = S.x}

theorem idempotent (z : V) : S.P (S.P z) = S.P z :=
  starProjection_eq_self_iff.mpr (S.R.starProjection_apply_mem z)

theorem symmetric (u v : V) : ⟪S.P u, v⟫ = ⟪u, S.P v⟫ :=
  S.R.inner_starProjection_left_eq_right u v

theorem anchor_mem : S.x ∈ S.solutions := starProjection_eq_self_iff.mpr S.hx

theorem mem_from {y : V} (hy : y ∈ S.solutions) (z : V) :
    z ∈ S.solutions ↔ z - y ∈ S.Rᗮ := by
  change S.P y = S.x at hy
  rw [← starProjection_apply_eq_zero_iff, map_sub, sub_eq_zero, hy]
  rfl

theorem mem_iff (z : V) : z ∈ S.solutions ↔ z - S.x ∈ S.Rᗮ :=
  S.mem_from S.anchor_mem z

theorem normal_pairing {a z : V} (ha : a ∈ S.R) (hz : z ∈ S.solutions) :
    ⟪a, z⟫ = ⟪a, S.x⟫ := by
  have h := (S.R.mem_orthogonal _).mp ((S.mem_iff z).mp hz) a ha
  rwa [inner_sub_right, sub_eq_zero] at h

theorem minimum {z : V} (hz : z ∈ S.solutions) :
    ‖S.x‖ ≤ ‖z‖ ∧ (‖S.x‖ = ‖z‖ ↔ z = S.x) := by
  change S.P z = S.x at hz
  have h := S.R.norm_starProjection_apply_le z
  have he := S.R.mem_iff_norm_starProjection z
  rw [hz] at h he
  exact ⟨h, he.symm.trans (starProjection_eq_self_iff.symm.trans (by rw [hz, eq_comm]))⟩

/-- Canonical coordinates through an arbitrary representative. -/
def through (R : Submodule ℝ V) (p : V) : State V :=
  ⟨R, R.starProjection p, R.starProjection_apply_mem p⟩

theorem through_mem (R : Submodule ℝ V) (p : V) : p ∈ (through R p).solutions := rfl

theorem same_solutions {T : State V} (h : S.solutions = T.solutions) : S = T := by
  have hx : S.x ∈ T.solutions := h ▸ S.anchor_mem
  have hR : S.R = T.R := by
    apply orthogonalComplement_eq_orthogonalComplement.mp
    ext v
    have e := S.mem_iff (v + S.x)
    rw [h] at e
    simpa only [add_sub_cancel_right] using e.symm.trans (T.mem_from hx (v + S.x))
  apply State.ext hR
  change T.R.starProjection S.x = T.x at hx
  rw [starProjection_eq_self_iff.mpr (hR ▸ S.hx : S.x ∈ T.R)] at hx
  exact hx

theorem affine_coordinates (A : AffineSubspace ℝ V) {p : V} (hp : p ∈ A) :
    (through A.directionᗮ p).solutions = (A : Set V) := by
  ext z
  rw [(through A.directionᗮ p).mem_from (through_mem _ _) z]
  change z - p ∈ A.directionᗮᗮ ↔ z ∈ A
  rw [orthogonal_orthogonal]
  exact AffineSubspace.vsub_right_mem_direction_iff_mem hp z

theorem affine_unique (A : AffineSubspace ℝ V) (h : (A : Set V).Nonempty) :
    ∃! T : State V, T.solutions = (A : Set V) := by
  obtain ⟨p, hp⟩ := h
  exact ⟨_, affine_coordinates A hp, fun T ht =>
    T.same_solutions (ht.trans (affine_coordinates A hp).symm)⟩

theorem independent_of_representative (A : AffineSubspace ℝ V) {p q : V}
    (hp : p ∈ A) (hq : q ∈ A) : through A.directionᗮ p = through A.directionᗮ q :=
  same_solutions _ ((affine_coordinates A hp).trans (affine_coordinates A hq).symm)

def empty (V : Type*) [NormedAddCommGroup V] [InnerProductSpace ℝ V] : State V :=
  ⟨⊥, 0, Submodule.zero_mem _⟩

theorem empty_solutions : (empty V).solutions = Set.univ := by
  ext z
  simp [solutions, P, empty, starProjection_bot]

theorem full_solutions (p : V) : (through ⊤ p).solutions = {p} := by
  ext z
  simp [solutions, P, through, starProjection_top]

end State

namespace Bundle

variable (B : Bundle V)

def solutions : Set V := {z | ∀ r : B.R, ⟪(r : V), z⟫ = B.ell r}

/-- The Riesz representative is a vector in the subspace, not just in the ambient space. -/
def representative : B.R :=
  (InnerProductSpace.toDual ℝ B.R).symm B.ell.toContinuousLinearMap

theorem represents (r : B.R) : ⟪(r : V), (B.representative : V)⟫ = B.ell r := by
  rw [real_inner_comm]
  exact InnerProductSpace.toDual_symm_apply (x := r) (y := B.ell.toContinuousLinearMap)

theorem representative_unique :
    ∃! x : B.R, ∀ r : B.R, ⟪(r : V), (x : V)⟫ = B.ell r := by
  refine ⟨B.representative, B.represents, fun x hx => ?_⟩
  apply (InnerProductSpace.toDual ℝ B.R).injective
  ext r
  change ⟪(x : V), (r : V)⟫ = ⟪(B.representative : V), (r : V)⟫
  rw [real_inner_comm, hx, real_inner_comm, B.represents]

def canonical : State V := ⟨B.R, B.representative, B.representative.property⟩

/-- The two descriptions of the solution set, pointwise. -/
theorem coordinates (z : V) :
    ((∀ r : B.R, ⟪(r : V), z⟫ = B.ell r) ↔ B.canonical.P z = B.canonical.x) ∧
    (B.canonical.P z = B.canonical.x ↔ z - B.canonical.x ∈ B.Rᗮ) := by
  refine ⟨?_, B.canonical.mem_iff z⟩
  change _ ↔ z ∈ B.canonical.solutions
  rw [B.canonical.mem_iff]
  constructor
  · intro hz r hr
    rw [inner_sub_right, hz ⟨r, hr⟩, sub_eq_zero]
    exact (B.represents ⟨r, hr⟩).symm
  · intro h r
    have he := h r r.property
    rw [inner_sub_right, sub_eq_zero] at he
    exact he.trans (B.represents r)

theorem solution_eq : B.solutions = B.canonical.solutions :=
  Set.ext fun z => (B.coordinates z).1

end Bundle

/-- Recover the functional represented by canonical coordinates. -/
def State.bundle (S : State V) : Bundle V where
  R := S.R
  ell :=
    { toFun := fun r => ⟪(r : V), S.x⟫
      map_add' := fun u v => inner_add_left (u : V) (v : V) S.x
      map_smul' := fun t u => real_inner_smul_left (u : V) S.x t }

theorem State.canonical_bundle (S : State V) : S.bundle.canonical = S := by
  apply State.ext
  · rfl
  have h := S.bundle.representative_unique.unique
    (y₁ := S.bundle.representative) (y₂ := ⟨S.x, S.hx⟩) S.bundle.represents (fun _ => rfl)
  exact congrArg Subtype.val h

end ABS
