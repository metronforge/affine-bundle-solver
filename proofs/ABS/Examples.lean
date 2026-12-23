import ABS.System

/-! Small exact systems exercising the public predicates. -/
noncomputable section
open Matrix WithLp

namespace ABS.Examples

/-- The equation x = 3. -/
theorem scalar_unique :
    (System.mk (1 : Matrix (Fin 1) (Fin 1) ℝ) !₂[3]).hasStatus .unique := by
  rw [System.unique_iff]
  have h (x : Vec (Fin 1)) :
      (System.mk (1 : Matrix (Fin 1) (Fin 1) ℝ) !₂[3]).eval x = x := by
    simp [System.eval, Matrix.toEuclideanLin_apply]
  exact ⟨⟨!₂[3], h _⟩, fun x y he => (h x).symm.trans (he.trans (h y))⟩

/-- In two dimensions, x₀ = 1 leaves the second coordinate free. -/
theorem wide_infinite :
    (System.mk (Matrix.of (fun (_ : Fin 1) => ![1, 0])) !₂[1]).hasStatus .infinite := by
  rw [System.infinite_iff]
  refine ⟨⟨!₂[1, 0], ?_⟩, !₂[0, 1], ?_, ?_⟩
  · rw [System.mem_solutions_iff]
    intro i
    simp [System.row, EuclideanSpace.inner_eq_star_dotProduct, dotProduct, Fin.sum_univ_two]
  · intro h
    have := congrArg (fun v : Vec (Fin 2) => v 1) h
    simp at this
  · ext i
    simp [System.eval, Matrix.toEuclideanLin_apply]

/-- The contradictory rows x = 0 and x = 1 have the dual witness (-1, 1). -/
theorem contradiction :
    (System.mk (Matrix.of (fun (_ : Fin 2) (_ : Fin 1) => 1)) !₂[0, 1]).hasStatus
      .inconsistent := by
  rw [System.inconsistent_iff]
  refine ⟨!₂[-1, 1], ?_, ?_⟩
  · ext i
    rw [Matrix.toEuclideanLin_apply]
    change (∑ _j : Fin 2, (1 : ℝ) * ![-1, 1] _j) = 0
    simp [Fin.sum_univ_two]
  · simp [EuclideanSpace.inner_eq_star_dotProduct, dotProduct, Fin.sum_univ_two]

/-- A frozen zero row leaves every scalar feasible. -/
theorem zero_row :
    (System.mk (0 : Matrix (Fin 1) (Fin 1) ℝ) 0).solutions = Set.univ :=
  System.zero_equations _ _

end ABS.Examples
