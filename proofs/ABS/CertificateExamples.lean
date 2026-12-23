import ABS.Soundness
import ABS.Scaling
import ABS.Closure

/-! Boundary cases for the real certificate semantics. -/
noncomputable section
open WithLp
open scoped RealInnerProductSpace ENNReal
namespace ABS.CertificateExamples

def tall : LU (Fin 2) (Fin 1) where
  select := ⟨fun _ => 0, fun _ _ _ => Subsingleton.elim _ _⟩
  scale := fun _ => 1
  positive := fun _ => zero_lt_one
  perm := Equiv.refl _
  L := 1
  U := 1
  lower := by intro i j h; rw [Subsingleton.elim i j] at h; exact (lt_irrefl _ h).elim
  upper := by intro i j h; rw [Subsingleton.elim i j] at h; exact (lt_irrefl _ h).elim
  unit := by simp
  diagonal := by simp
  x := 0

def tallSource : System (Fin 2) (Fin 1) :=
  ⟨Matrix.of fun i _ => ![1, 0] i, 0⟩

theorem tall_rows (i : Fin 2) : tall.rows tallSource i = tallSource.row i := by
  fin_cases i
  · change tall.rows tallSource (tall.select 0) = _
    rw [LU.selected]
    ext j
    rw [Subsingleton.elim j 0]
    simp [Rank.row, System.row, tall, LU.block, tallSource]
  · exact LU.unselected _ _ (by simp [tall])

def tallProof : Accepted tallSource 0 .unique :=
  .unique tall ⟨fun _ => 0, fun _ => 0, fun i => by simp [tall_rows],
    fun i => by rw [show tall.x = 0 from rfl]; simp [tallSource], fun i => by simp⟩

theorem tall_unique : tallSource.distance .unique = 0 :=
  le_antisymm tallProof.distance_le bot_le

theorem duplicate_rejected : ¬ Function.Injective (fun _ : Fin 2 => (0 : Fin 2)) :=
  fun h => (by decide : (0 : Fin 2) ≠ 1) (h rfl)

def conflict : System (Fin 2) (Fin 2) :=
  ⟨Matrix.of fun _ => ![1, 0], !₂[0, 1]⟩

def line (M : ℝ) : Line (Fin 2) :=
  ⟨!₂[M, M], !₂[0, 1], fun h => by
    have he := congrArg (fun x : Vec (Fin 2) => x 1) h
    simp at he⟩

theorem first_cost {M : ℝ} (h : 0 < M) :
    let T := fit ((line M).rows conflict) (line M).x
    changeCost (conflict.augmented 0) (T.augmented 0) = ENNReal.ofReal M ∧
    ¬ conflict.cost T ≤ 0 := by
  intro T
  have ha : (line M).rows conflict 0 = conflict.row 0 := by
    simp [Line.rows, line, conflict, System.row, EuclideanSpace.inner_eq_star_dotProduct,
      dotProduct, Fin.sum_univ_two]
  have hb : T.b 0 = M := by
    change ⟪(line M).rows conflict 0, (line M).x⟫ = M
    rw [ha]
    simp [line, conflict, System.row, EuclideanSpace.inner_eq_star_dotProduct,
      dotProduct, Fin.sum_univ_two]
  have hd : ‖T.augmented 0 - conflict.augmented 0‖ = M := by
    apply (sq_eq_sq₀ (norm_nonneg _) h.le).mp
    rw [System.delta_sq, hb, show T.row 0 = conflict.row 0 from ha]
    simp [conflict]
  have hu : ‖conflict.augmented 0‖ = 1 := by
    apply (sq_eq_sq₀ (norm_nonneg _) zero_le_one).mp
    simp [EuclideanSpace.norm_sq_eq, Fintype.sum_option, Fin.sum_univ_two, conflict, System.augmented]
  have he : changeCost (conflict.augmented 0) (T.augmented 0) = ENNReal.ofReal M := by
    rw [changeCost, if_neg (norm_ne_zero_iff.mp (by rw [hu]; norm_num)), hd, hu, div_one]
  exact ⟨he, not_le.mpr ((ENNReal.ofReal_pos.mpr h).trans_le (he ▸
    le_iSup (fun i => changeCost (conflict.augmented i) (T.augmented i)) 0))⟩

theorem touches_zero {lo hi : ℝ} (h : (0 : ℝ) ∈ Set.Icc lo hi) :
    ¬ (hi < 0 ∨ 0 < lo) := not_or.mpr ⟨h.2.not_gt, h.1.not_gt⟩

theorem zero_pivot {m : Type*} (W : Pivot m) (h : W.y W.k = 0) : False := W.valid h

def signed : Scaling (Fin 2) := ⟨![(-2 : ℝ), 3], by intro i; fin_cases i <;> norm_num⟩

theorem signed_support (p : Vec (Fin 2)) :
    Scaling.back (signed.scale tallSource) (signed.adjust p) 0 =
      Scaling.back tallSource p 0 / (-2) ∧
    Scaling.back (signed.scale tallSource) (signed.adjust p) 1 = 0 := by
  have hz : tallSource.augmented 1 = 0 := by
    ext j
    cases j <;> rfl
  rw [Scaling.mapped, Scaling.mapped, Scaling.inactive _ _ hz, zero_div]
  exact ⟨rfl, rfl⟩

def dual : Pivot (Fin 2) := ⟨!₂[-1, 1], 0, by simp⟩

theorem null_dual : dual.h conflict = 0 := by
  ext j
  simp [Pivot.h, dual, conflict, Matrix.toEuclideanLin_apply, Matrix.mulVec,
    dotProduct, Fin.sum_univ_two]

def dualProof : Accepted conflict 0 .inconsistent :=
  .inconsistent dual {
    lo := 1
    hi := 1
    encloses := by
      simp [dual, conflict, EuclideanSpace.inner_eq_star_dotProduct, dotProduct, Fin.sum_univ_two]
    excludes := Or.inr zero_lt_one
    upper := 0
    lower := dual.denom conflict
    num := by simp [null_dual]
    den := le_rfl
    check := by simp }

def zeroSource : System (Fin 2) (Fin 2) := ⟨0, 0⟩

def infiniteProof : Accepted zeroSource 0 .infinite :=
  .infinite (line 0) ((line 0).bounds zeroSource 0 (by
    intro i
    have hz : zeroSource.row i = 0 := by ext; rfl
    simp [Line.shift, hz, show zeroSource.b = 0 from rfl]))

theorem checked_cases :
    (∃ T, T.hasStatus .unique ∧ tallSource.cost T ≤ 0) ∧
    (∃ T, T.hasStatus .infinite ∧ zeroSource.cost T ≤ 0) ∧
    (∃ T, T.hasStatus .inconsistent ∧ conflict.cost T ≤ 0) ∧ dual.corrected conflict = conflict :=
  ⟨soundness tallProof, soundness infiniteProof, soundness dualProof, dual.left_null _ null_dual⟩

end ABS.CertificateExamples
