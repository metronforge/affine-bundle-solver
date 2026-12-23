import ABS.Primal
import ABS.Dual

/-! A finite checked witness for each coordinate of the nearby-status profile. -/
noncomputable section
open scoped NNReal ENNReal
namespace ABS

universe u v
variable {m : Type u} {n : Type v} [Fintype m] [DecidableEq m] [Fintype n] [LinearOrder n]

/-- Structural checks live in the witness types. Arithmetic premises are local
bounds evaluated on the supplied data. No operational status enters the type. -/
inductive Accepted (D : System m n) (t : ℝ≥0) : Status → Type (max u v)
  | unique (W : LU m n) (b : RowBounds D (W.rows D) W.x t) : Accepted D t .unique
  | infinite (W : Line n) (b : RowBounds D (W.rows D) W.x t) : Accepted D t .infinite
  | inconsistent (W : Pivot m) (b : W.Bounds D t) : Accepted D t .inconsistent

variable {D : System m n} {t : ℝ≥0} {s : Status}

/-- Theorem 4.2. The checker must justify its input enclosures separately. -/
theorem soundness (w : Accepted D t s) :
    ∃ U : System m n, U.hasStatus s ∧ D.cost U ≤ (t : ℝ≥0∞) := by
  cases w with
  | unique W b => exact ⟨_, W.unique D, b.bound⟩
  | infinite W b => exact ⟨_, W.infinite D, b.bound⟩
  | inconsistent W b => exact ⟨_, b.inconsistent, b.cost⟩

theorem Accepted.distance_le (w : Accepted D t s) : D.distance s ≤ (t : ℝ≥0∞) := by
  obtain ⟨U, hs, hc⟩ := soundness w
  exact (D.distance_le U hs).trans hc

/-- Each available coordinate can have its own target. Top needs no witness. -/
theorem profile (p : Status → ℝ≥0∞)
    (h : ∀ i, p i ≠ ∞ → ∃ r : ℝ≥0, p i = r ∧ Nonempty (Accepted D r i)) :
    ∀ i, p i ≠ ∞ → (∃ U : System m n, U.hasStatus i ∧ D.cost U ≤ p i) ∧
      D.distance i ≤ p i := by
  intro i hi
  obtain ⟨r, e, ⟨w⟩⟩ := h i hi
  rw [e]
  exact ⟨soundness w, w.distance_le⟩

end ABS
