import ABS.Cost

/-! Arbitrarily small perturbations at compatible sources (Proposition 4.3). -/
noncomputable section
open Filter Module Submodule
open scoped Topology ENNReal Matrix RealInnerProductSpace
namespace ABS.System
variable {m n : Type*} [Fintype m] [Fintype n] (D E : System m n)

def ray (t : ℝ) : System m n := ⟨D.A + t • E.A, D.b + t • E.b⟩

theorem ray_delta (t : ℝ) (i : m) :
    (D.ray E t).augmented i - D.augmented i = t • E.augmented i := by
  ext j
  cases j <;> simp [ray, augmented]

variable [DecidableEq n]

/-- One small positive parameter works for the entire finite row family. -/
theorem approach (s : Status) (hs : ∀ t : ℝ, 0 < t → (D.ray E t).hasStatus s)
    (hf : ∀ i, D.augmented i = 0 → E.augmented i = 0) : D.distance s = 0 := by
  apply (D.zero_iff s).mpr
  intro ε hε
  have hh := half_pos hε
  have h : ∀ᶠ t : ℝ in 𝓝[>] 0, ∀ i,
      t * ‖E.augmented i‖ ≤ ε / 2 * ‖D.augmented i‖ := by
    apply eventually_all.mpr
    intro i
    by_cases hi : D.augmented i = 0
    · simp [hi, hf i hi]
    have hp := mul_pos hh (norm_pos_iff.mpr hi)
    have hc : Continuous (fun t : ℝ => t * ‖E.augmented i‖) := by fun_prop
    exact (hc.continuousWithinAt (s := Set.Ioi 0) (x := 0)).eventually
      (ge_mem_nhds (by simpa using hp))
  obtain ⟨t, ht, hb⟩ := (eventually_mem_nhdsWithin.and h).exists
  have ht' : 0 < t := ht
  refine ⟨_, hs t ht', lt_of_le_of_lt ((D.cost_le _ hh.le).mpr ?_)
    ((ENNReal.ofReal_lt_ofReal_iff hε).mpr (half_lt_self hε))⟩
  intro i
  rw [ray_delta, norm_smul, Real.norm_of_nonneg ht'.le]
  exact hb i

theorem rank_eval : finrank ℝ (LinearMap.range D.eval) = D.A.rank :=
  Rank.op_rank D.A

theorem missing_direction (hr : D.A.rank < Fintype.card n) :
    ∃ v ≠ 0, D.eval v = 0 := by
  have hk := D.eval.finrank_range_add_finrank_ker
  rw [rank_eval, finrank_euclideanSpace] at hk
  haveI : Nontrivial (LinearMap.ker D.eval) := (finrank_pos_iff (R := ℝ)).mp (by omega)
  obtain ⟨v, hv⟩ := exists_ne (0 : LinearMap.ker D.eval)
  exact ⟨v, fun h => hv (Subtype.ext h), v.property⟩

section Left
variable [DecidableEq m]

theorem inconsistent_along (hc : D.solutions.Nonempty) {y : Vec m}
    (hy : y ≠ 0) (ha : D.Aᵀ.toEuclideanLin y = 0)
    (support : ∀ i, D.augmented i = 0 → y i = 0) : D.distance .inconsistent = 0 := by
  obtain ⟨x, hx⟩ := hc
  have he : ⟪y, D.b⟫ = 0 := by
    rw [← (show D.eval x = D.b from hx), real_inner_comm, D.transpose_pairing, ha, inner_zero_right]
  apply D.approach (System.mk 0 y)
  · intro t ht
    apply (System.inconsistent_iff _).mpr
    refine ⟨y, by simpa [ray] using ha, ?_⟩
    change ⟪y, D.b + t • y⟫ ≠ 0
    rw [inner_add_right, he, zero_add, inner_smul_right, real_inner_self_eq_norm_sq]
    exact mul_ne_zero ht.ne' (pow_ne_zero _ (norm_ne_zero_iff.mpr hy))
  · intro i hi
    ext j
    cases j <;> simp [augmented, support i hi]

theorem inconsistent_closure (hc : D.solutions.Nonempty)
    (hp : ∀ i, 0 < ‖D.augmented i‖) (hr : D.A.rank < Fintype.card m) :
    D.distance .inconsistent = 0 := by
  obtain ⟨y, hy, ha⟩ := (System.mk D.Aᵀ 0).missing_direction (by
    change D.Aᵀ.rank < _
    rwa [Matrix.rank_transpose])
  exact D.inconsistent_along hc hy ha fun i hi => (norm_pos_iff.mp (hp i) hi).elim

end Left

/-- Embed the missing input directions into the unused output directions. -/
private theorem embedding (hd : Fintype.card n ≤ Fintype.card m) :
    ∃ J : LinearMap.ker D.eval →ₗ[ℝ] (LinearMap.range D.eval)ᗮ, Function.Injective J := by
  let K := LinearMap.ker D.eval
  let N := (LinearMap.range D.eval)ᗮ
  have hdim : finrank ℝ K ≤ finrank ℝ N := by
    have hk := D.eval.finrank_range_add_finrank_ker
    have hn := (LinearMap.range D.eval).finrank_add_finrank_orthogonal
    rw [finrank_euclideanSpace] at hk hn
    unfold K N
    omega
  let b := finBasis ℝ K
  let c := finBasis ℝ N
  let e := Fin.castLEEmb hdim
  refine ⟨b.constr ℝ (c ∘ e), LinearMap.injective_of_linearIndependent b.span_eq ?_⟩
  have h : (b.constr ℝ (c ∘ e)) ∘ b = c ∘ e := funext (b.constr_basis ℝ (c ∘ e))
  rw [h]
  exact c.linearIndependent.comp e e.injective

/-- A perturbation killing the orthogonal complement of the kernel keeps the
same right-hand side and one projected solution for every positive t. -/
theorem unique_closure (hc : D.solutions.Nonempty)
    (hp : ∀ i, 0 < ‖D.augmented i‖) (hd : Fintype.card n ≤ Fintype.card m) :
    D.distance .unique = 0 := by
  obtain ⟨x, hx⟩ := hc
  obtain ⟨J, hj⟩ := D.embedding hd
  let K := LinearMap.ker D.eval
  let R := LinearMap.range D.eval
  let B := Rᗮ.subtype.comp (J.comp K.orthogonalProjection.toLinearMap)
  let E : System m n := ⟨Matrix.toEuclideanLin.symm B, 0⟩
  have he (t : ℝ) (v : Vec n) : (D.ray E t).eval v = D.eval v + t • B v := by
    simp [eval, ray, E]
  apply D.approach E
  · intro t ht
    apply (System.unique_iff _).mpr
    constructor
    · let p := K.orthogonalProjection x
      have h₁ : D.eval (p : Vec n) = 0 := p.property
      have h₂ : B (x - p) = 0 := by
        change Rᗮ.subtype (J (K.orthogonalProjection (x - (p : Vec n)))) = 0
        rw [map_sub, orthogonalProjection_mem_subspace_eq_self, show K.orthogonalProjection x = p
          from rfl, sub_self, map_zero, map_zero]
      refine ⟨x - p, ?_⟩
      change (D.ray E t).eval _ = D.b + t • (0 : Vec m)
      rw [he, map_sub, h₁, h₂, sub_zero, show D.eval x = D.b from hx]
    · apply LinearMap.ker_eq_bot.mp
      apply LinearMap.ker_eq_bot'.mpr
      intro v hv
      rw [he] at hv
      have hb : B v ∈ Rᗮ := (J (K.orthogonalProjection v)).property
      have ha : D.eval v ∈ Rᗮ := by
        rw [eq_neg_of_add_eq_zero_left hv]
        exact Rᗮ.neg_mem (Rᗮ.smul_mem _ hb)
      have hk : v ∈ K := disjoint_def.mp R.orthogonal_disjoint _ ⟨v, rfl⟩ ha
      rw [show D.eval v = 0 from hk, zero_add] at hv
      have hz := (smul_eq_zero.mp hv).resolve_left ht.ne'
      have hj0 : J (K.orthogonalProjection v) = 0 := Subtype.ext hz
      have hp0 := hj (hj0.trans (map_zero J).symm)
      have hv0 := congrArg Subtype.val hp0
      rw [coe_orthogonalProjection_apply, starProjection_eq_self_iff.mpr hk] at hv0
      exact hv0
  · exact fun i hi => (norm_pos_iff.mp (hp i) hi).elim

variable [DecidableEq m]

theorem closures (hc : D.solutions.Nonempty) (hd : Fintype.card n ≤ Fintype.card m)
    (hp : ∀ i, 0 < ‖D.augmented i‖) :
    (D.A.rank < Fintype.card m → D.distance .inconsistent = 0) ∧
    (D.A.rank < Fintype.card n → ∀ s, D.distance s = 0) ∧
    (D.hasStatus .infinite → ∀ s, D.distance s = 0) := by
  have hi := D.inconsistent_closure hc hp
  have hu := D.unique_closure hc hp hd
  have hall (hr : D.A.rank < Fintype.card n) (s : Status) : D.distance s = 0 := by
    obtain ⟨v, hv, ha⟩ := D.missing_direction hr
    have he := D.infinite_iff.mpr ⟨hc, v, hv, ha⟩
    cases s with
    | unique => exact hu
    | infinite => exact (D.attained he).1.trans D.cost_self
    | inconsistent => exact hi (hr.trans_le hd)
  refine ⟨hi, hall, fun h => hall ?_⟩
  obtain ⟨_, v, hv, ha⟩ := D.infinite_iff.mp h
  have hk := D.eval.finrank_range_add_finrank_ker
  rw [rank_eval, finrank_euclideanSpace] at hk
  haveI : Nontrivial (LinearMap.ker D.eval) :=
    ⟨⟨⟨v, ha⟩, 0, fun e => hv (congrArg Subtype.val e)⟩⟩
  have := finrank_pos (R := ℝ) (M := LinearMap.ker D.eval)
  omega

end ABS.System
