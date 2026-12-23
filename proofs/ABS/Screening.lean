import ABS.Insertion

/-! Deterministic tangent probes and compatible extensions (Section 5). -/
noncomputable section
open Submodule
open scoped RealInnerProductSpace
namespace ABS.State

variable {V : Type*} [NormedAddCommGroup V] [InnerProductSpace ℝ V]
  [FiniteDimensional ℝ V] (S T : State V)

/-- The new anchor must still satisfy every old constraint. -/
def Compatible := S.R ≤ T.R ∧ T.x ∈ S.solutions

theorem grow_compatible (a : V) (β : ℝ) (hg : S.tangent a ≠ 0) :
    S.Compatible (S.grow a β hg) :=
  ⟨le_sup_left, (S.grow_anchor a β hg).1⟩

theorem compatible_subset (h : S.Compatible T) : T.solutions ⊆ S.solutions := by
  intro z hz
  apply (S.mem_from h.2 z).mpr
  exact orthogonal_le h.1 ((T.mem_iff z).mp hz)

theorem compatible_trans {U : State V} (h : S.Compatible T) (k : T.Compatible U) :
    S.Compatible U := ⟨h.1.trans k.1, S.compatible_subset T h k.2⟩

theorem anchor_change (h : S.Compatible T) : T.x - S.x ∈ S.Rᗮ :=
  (S.mem_iff _).mp h.2

theorem pairing_preserved (h : S.Compatible T) {a : V} (ha : a ∈ S.R) :
    ⟪a, T.x⟫ = ⟪a, S.x⟫ := by
  have e := (S.R.mem_orthogonal _).mp (S.anchor_change T h) a ha
  rwa [inner_sub_right, sub_eq_zero] at e

theorem probe_feasible (ξ : V) : S.x + S.tangent ξ ∈ S.solutions := by
  rw [mem_iff, add_sub_cancel_left]
  exact S.tangent_mem ξ

theorem probe_signature (a ξ : V) : ⟪a, S.tangent ξ⟫ = ⟪S.tangent a, ξ⟫ := by
  rw [tangent, tangent, inner_sub_left, inner_sub_right, S.symmetric]

def Redundant (a : V) (β : ℝ) := ∀ z ∈ S.solutions, ⟪a, z⟫ = β

theorem redundant_iff (a : V) (β : ℝ) :
    S.Redundant a β ↔ a ∈ S.R ∧ ⟪a, S.x⟫ = β := by
  constructor
  · intro h
    have hx := h _ S.anchor_mem
    refine ⟨(S.tangent_zero a).mp ?_, hx⟩
    have e := h _ (S.probe_feasible a)
    rw [inner_add_right, hx, add_eq_left, ← S.tangent_pair (S.tangent_mem a) a,
      inner_self_eq_zero] at e
    exact e
  · rintro ⟨ha, hx⟩ z hz
    exact (S.normal_pairing ha hz).trans hx

/-- Proposition 5.2 applies even when the extension accepts many equations at once. -/
theorem monotone_redundancy (h : S.Compatible T) {a : V} {β : ℝ}
    (hr : S.Redundant a β) : T.Redundant a β := by
  obtain ⟨ha, hx⟩ := (S.redundant_iff a β).mp hr
  exact (T.redundant_iff a β).mpr ⟨h.1 ha, (S.pairing_preserved T h ha).trans hx⟩

def direction (a : V) := ‖S.tangent a‖⁻¹ • S.tangent a

theorem direction_unit (a : V) (hg : S.tangent a ≠ 0) : ‖S.direction a‖ = 1 := by
  rw [direction, norm_smul, Real.norm_of_nonneg (by positivity),
    inv_mul_cancel₀ (norm_ne_zero_iff.mpr hg)]

/-- A pointwise identity for every deterministic input column. -/
theorem probe_update (a : V) (β : ℝ) (hg : S.tangent a ≠ 0) (ξ : V) :
    (S.grow a β hg).tangent ξ =
      S.tangent ξ - ⟪S.direction a, S.tangent ξ⟫ • S.direction a := by
  have h : ⟪S.tangent a, S.tangent ξ⟫ = ⟪S.tangent a, ξ⟫ := by
    change ⟪S.tangent a, ξ - S.P ξ⟫ = _
    rw [inner_sub_right, (S.R.mem_orthogonal' _).mp (S.tangent_mem a) _
      (S.R.starProjection_apply_mem ξ), sub_zero]
  rw [direction, real_inner_smul_left, h, smul_smul, tangent, grow_projector, ← sub_sub]
  congr 2
  ring

end ABS.State
