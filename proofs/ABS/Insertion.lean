import ABS.Bundle

/-! Exact atomic insertion (Theorem 2.3). The failed state is absorbing. -/
noncomputable section
open Submodule Module
open scoped RealInnerProductSpace
namespace ABS.State

variable {V : Type*} [NormedAddCommGroup V] [InnerProductSpace ℝ V]
  [FiniteDimensional ℝ V] (S : State V)

def tangent (a : V) := a - S.P a
def residual (a : V) (β : ℝ) := β - ⟪a, S.x⟫

theorem tangent_mem (a : V) : S.tangent a ∈ S.Rᗮ :=
  sub_starProjection_mem_orthogonal a

theorem tangent_zero (a : V) : S.tangent a = 0 ↔ a ∈ S.R := by
  rw [tangent, sub_eq_zero, eq_comm, starProjection_eq_self_iff]

theorem tangent_pair {v : V} (hv : v ∈ S.Rᗮ) (a : V) : ⟪S.tangent a, v⟫ = ⟪a, v⟫ := by
  rw [tangent, inner_sub_left, (S.R.mem_orthogonal _).mp hv _ (S.R.starProjection_apply_mem a),
    sub_zero]

variable (a : V) (β : ℝ)

/-- Only an independent row enters the division branch. -/
def grow (_hg : S.tangent a ≠ 0) : State V where
  R := S.R ⊔ ℝ ∙ S.tangent a
  x := S.x + (S.residual a β / ‖S.tangent a‖ ^ 2) • S.tangent a
  hx := Submodule.add_mem _ (mem_sup_left S.hx)
    (mem_sup_right (Submodule.smul_mem _ _ (mem_span_singleton_self _)))

section Growth
variable (hg : S.tangent a ≠ 0)

theorem grow_rank : finrank ℝ (S.grow a β hg).R = finrank ℝ S.R + 1 := by
  have hd : Disjoint S.R (ℝ ∙ S.tangent a) :=
    S.R.orthogonal_disjoint.mono_right ((span_singleton_le_iff_mem _ _).mpr (S.tangent_mem _))
  have h := S.R.finrank_sup_add_finrank_inf_eq (ℝ ∙ S.tangent a)
  rw [hd.eq_bot, finrank_bot, add_zero, finrank_span_singleton hg] at h
  exact h

theorem grow_projector (z : V) :
    (S.grow a β hg).P z = S.P z + (⟪S.tangent a, z⟫ / ‖S.tangent a‖ ^ 2) • S.tangent a := by
  unfold P grow
  dsimp only
  apply eq_starProjection_of_mem_orthogonal
  · exact Submodule.add_mem _ (mem_sup_left (S.R.starProjection_apply_mem z))
      (mem_sup_right (Submodule.smul_mem _ _ (mem_span_singleton_self _)))
  rw [← inf_orthogonal, mem_inf, mem_orthogonal_singleton_iff_inner_right]
  constructor
  · rw [← sub_sub]
    exact S.Rᗮ.sub_mem (S.tangent_mem z) (S.Rᗮ.smul_mem _ (S.tangent_mem a))
  · rw [inner_sub_right, inner_add_right, inner_smul_right, real_inner_self_eq_norm_sq,
      (S.R.mem_orthogonal' _).mp (S.tangent_mem a) _ (S.R.starProjection_apply_mem z),
      zero_add, div_mul_cancel₀ _ (pow_ne_zero 2 (norm_ne_zero_iff.mpr hg)), sub_self]

theorem grow_anchor :
    (S.grow a β hg).x ∈ S.solutions ∧ ⟪a, (S.grow a β hg).x⟫ = β := by
  unfold grow
  dsimp only
  constructor
  · rw [S.mem_iff, add_sub_cancel_left]
    exact S.Rᗮ.smul_mem _ (S.tangent_mem a)
  · rw [inner_add_right, inner_smul_right, ← S.tangent_pair (S.tangent_mem a) a,
      real_inner_self_eq_norm_sq, div_mul_cancel₀ _ (pow_ne_zero 2 (norm_ne_zero_iff.mpr hg)),
      residual, add_sub_cancel]

theorem grow_iff (z : V) :
    z ∈ (S.grow a β hg).solutions ↔ z ∈ S.solutions ∧ ⟪a, z⟫ = β := by
  obtain ⟨hold, hnew⟩ := S.grow_anchor a β hg
  rw [mem_iff, S.mem_from hold]
  change z - (S.grow a β hg).x ∈ (S.R ⊔ ℝ ∙ S.tangent a)ᗮ ↔ _
  rw [← inf_orthogonal, mem_inf, mem_orthogonal_singleton_iff_inner_right]
  apply and_congr_right
  intro hv
  rw [S.tangent_pair hv, inner_sub_right, hnew, sub_eq_zero]

theorem grow_minimum {z : V} (hz : z ∈ S.solutions) (hb : ⟪a, z⟫ = β) :
    ‖(S.grow a β hg).x‖ ≤ ‖z‖ ∧ (‖(S.grow a β hg).x‖ = ‖z‖ ↔ z = (S.grow a β hg).x) :=
  (S.grow a β hg).minimum ((S.grow_iff a β hg z).mpr ⟨hz, hb⟩)

end Growth

open Classical in
def step : Option (State V) :=
  if hg : S.tangent a = 0 then
    if S.residual a β = 0 then some S else none
  else some (S.grow a β hg)

theorem redundant (hg : S.tangent a = 0) (hr : S.residual a β = 0) :
    S.step a β = some S := by simp [step, hg, hr]

theorem contradiction (hg : S.tangent a = 0) (hr : S.residual a β ≠ 0) :
    S.step a β = none := by simp [step, hg, hr]

theorem zero_row : S.step 0 β = if β = 0 then some S else none := by
  simp [step, tangent, residual]

def feasible : Option (State V) → Set V
  | none => ∅
  | some T => T.solutions

theorem atomic_insertion :
    feasible (S.step a β) = {z | z ∈ S.solutions ∧ ⟪a, z⟫ = β} := by
  ext z
  rw [step]
  split
  · rename_i hg
    have he (hz : z ∈ S.solutions) : S.residual a β = 0 ↔ ⟪a, z⟫ = β := by
      rw [residual, sub_eq_zero, S.normal_pairing ((S.tangent_zero a).mp hg) hz, eq_comm]
    by_cases hz : z ∈ S.solutions
    · split <;> simp_all [feasible]
    · split <;> simp [feasible, hz]
  · exact S.grow_iff a β _ z

/-- A nonzero first row gives the classical one-equation formula. -/
theorem first_independent (ha : a ≠ 0) : (empty V).tangent a ≠ 0 := by
  simpa [tangent, P, empty, starProjection_bot] using ha

def first (ha : a ≠ 0) := (empty V).grow a β (first_independent a ha)

theorem first_formula (ha : a ≠ 0) :
    (first a β ha).R = (ℝ ∙ a) ∧ (first a β ha).x = (β / ‖a‖ ^ 2) • a ∧
    (first a β ha).solutions = {z | ⟪a, z⟫ = β} := by
  refine ⟨?_, ?_, ?_⟩
  · simp [first, grow, empty, tangent, P, starProjection_bot]
  · simp [first, grow, empty, tangent, P, starProjection_bot, residual]
  · ext z
    simp [first, grow_iff, empty_solutions]

def run : Option (State V) → List (V × ℝ) → Option (State V)
  | init, [] => init
  | init, (u, b) :: tail => run (init.bind fun T => T.step u b) tail

theorem mem_run (init : Option (State V)) (rows : List (V × ℝ)) (z : V) :
    z ∈ feasible (run init rows) ↔ z ∈ feasible init ∧ ∀ p ∈ rows, ⟪p.1, z⟫ = p.2 := by
  induction rows generalizing init with
  | nil => simp [run]
  | cons p tail ih =>
    obtain ⟨u, b⟩ := p
    rw [run, ih]
    cases init with
    | none => simp [feasible]
    | some T => simp [atomic_insertion, and_assoc]; intros; rfl

theorem prefix_iff (rows : List (V × ℝ)) (z : V) :
    z ∈ feasible (run (some (empty V)) rows) ↔ ∀ p ∈ rows, ⟪p.1, z⟫ = p.2 := by
  rw [mem_run]
  simp [feasible, empty_solutions]

theorem failed_iff (rows : List (V × ℝ)) :
    run (some (empty V)) rows = none ↔ ¬ ∃ z, ∀ p ∈ rows, ⟪p.1, z⟫ = p.2 := by
  simp only [← prefix_iff]
  cases run (some (empty V)) rows with
  | none => simp [feasible]
  | some T => simp [feasible, show ∃ z, z ∈ T.solutions from ⟨_, T.anchor_mem⟩]

/-- Any enumeration covering all equations is allowed, including repeated indices. -/
theorem system_bridge {m n : Type*} [Fintype n] [DecidableEq n]
    (M : System m n) (l : List m) (hl : ∀ i, i ∈ l) :
    feasible (run (some (empty (Vec n))) (l.map fun i => (M.row i, M.b i))) = M.solutions := by
  ext z
  simp [prefix_iff, M.mem_solutions_iff, hl]

/-- Termination after any covering list, including the empty system. -/
theorem system_outcome {m n : Type*} [Fintype n] [DecidableEq n]
    (M : System m n) (l : List m) (hl : ∀ i, i ∈ l) :
    match run (some (empty (Vec n))) (l.map fun i => (M.row i, M.b i)) with
    | none => M.hasStatus .inconsistent
    | some T =>
      T.x ∈ M.solutions ∧
      (∀ z ∈ M.solutions, ‖T.x‖ ≤ ‖z‖ ∧ (‖T.x‖ = ‖z‖ ↔ z = T.x)) ∧
      (finrank ℝ T.R = finrank ℝ (Vec n) → M.hasStatus .unique) ∧
      (finrank ℝ T.R < finrank ℝ (Vec n) → M.hasStatus .infinite) := by
  have he := system_bridge M l hl
  cases hr : run (some (empty (Vec n))) (l.map fun i => (M.row i, M.b i)) with
  | none => rw [hr] at he; exact he.symm
  | some T =>
    rw [hr] at he
    change T.solutions = M.solutions at he
    have hx : T.x ∈ M.solutions := he ▸ T.anchor_mem
    refine ⟨hx, fun z hz => T.minimum (he.symm ▸ hz), ?_, ?_⟩
    · intro h
      refine ⟨T.x, hx, fun z hz => ?_⟩
      rw [← he] at hz
      change T.R.starProjection z = T.x at hz
      simpa [eq_top_of_finrank_eq h, starProjection_top] using hz
    · intro h
      obtain ⟨s, hs, _⟩ := M.status_trichotomy
      cases s with
      | infinite => exact hs
      | inconsistent => exact (Set.not_nonempty_iff_eq_empty.mpr hs ⟨_, hx⟩).elim
      | unique =>
        have hu : T.solutions = {T.x} := by
          ext z
          rw [he, Set.mem_singleton_iff]
          exact ⟨fun hz => ExistsUnique.unique hs hz hx, fun e => e.symm ▸ hx⟩
        have ht : T.R = ⊤ := congrArg State.R (T.same_solutions
          (hu.trans (full_solutions T.x).symm))
        rw [ht, finrank_top] at h
        exact (lt_irrefl _ h).elim

/-- One growth, an identical row, then the same normal with a conflicting value. -/
theorem three_rows (ha : a ≠ 0) :
    (empty V).step a β = some (first a β ha) ∧
    (first a β ha).step a β = some (first a β ha) ∧
    run (some (empty V)) [(a, β), (a, β), (a, β + 1)] = none := by
  have h₁ : (empty V).step a β = some (first a β ha) := by
    rw [step, dif_neg (first_independent a ha)]
    rfl
  have hg : (first a β ha).tangent a = 0 := by
    rw [tangent_zero, (first_formula a β ha).1]
    exact mem_span_singleton_self _
  have hx := (first a β ha).anchor_mem
  rw [(first_formula a β ha).2.2, Set.mem_setOf_eq] at hx
  have h₂ := (first a β ha).redundant a β hg (by rw [residual, hx, sub_self])
  have h₃ := (first a β ha).contradiction a (β + 1) hg (by simp [residual, hx])
  exact ⟨h₁, h₂, by simp [run, h₁, h₂, h₃]⟩

end ABS.State
