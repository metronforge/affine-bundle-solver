# Per-row tolerance diagnostic (#68)

## Mathematical contract and review

This is a separate batch research diagnostic. Use finite stored rows
(aᵢ,bᵢ) with finite positive absolute tolerances σᵢ, in the units of bᵢ.
A caller-side append-only journal supplies the desired prefix. A sliding
window defines a different problem. The streaming classifier can stop
on contradiction and cannot reconstruct discarded rows. No change to
the stream, fixed thresholds, existing status codes, eta profile or ABI
is needed.

Let δ* be the minimum over x of maxᵢ |aᵢx − bᵢ| / σᵢ. Equivalently
minimize t ≥ 0 under −tσ ≤ Ax − b ≤ tσ. This LP is feasible and
bounded below. Subtracting its two nonnegative multiplier vectors and
using strong duality gives

$$
\delta^*=\max_{A^Ty=0,\ \sum_i\sigma_i|y_i|\le1} b^Ty.
$$

Conversely every such y has positive and negative parts satisfying the
multiplier budget. For δ* > 0 rescaling to bᵀy = 1 gives minimum
weighted one-norm 1/δ*. For consistent data δ* = 0 and this rescaling
is impossible. A row multiplier c ≠ 0 must scale σ by |c| and its
dual coordinate by 1/c. This preserves the feasible set and objective
even for negative c.

**Proof objects.** For any supplied x, compute an upper bound U by
rounding residual magnitudes and divisions upward. For nonzero y with
verified Aᵀy = 0 compute a lower bound L by dividing a downward enclosure
of |bᵀy| by an upward enclosure of Σσᵢ|yᵢ|. Then L ≤ δ* ≤ U.
U ≤ 1 establishes compatibility within tolerance. L > 1 rules it out.
Otherwise return unresolved unless tighter evidence is available.
The existing inconsistency witness permits moving the data. It cannot
replace this source-specific pair.

If only a residual bound r ≥ ‖Aᵀy‖₁ is available, a verified bound
‖x*‖∞ ≤ M for at least one minimizer permits the lower numerator
max(0, |bᵀy| − rM), with outward arithmetic. This follows by expanding
bᵀy around Ax*. Without M or exact annihilation return the trivial lower
bound zero. A small residual alone is unsafe when x* can be large.
A future bounded implementation must reject nonfinite inputs and refuse
unavailable enclosures, invalid denominators or exhausted resources.
For now reject σ ≤ 0. A future hard-row model would first solve those
equalities, report an empty feasible set on contradiction, and otherwise
restrict x to their affine space before solving the remaining LP.

## Interpretation

Report **suspect rows**, the support of one nonzero witness with
bᵀy ≠ 0. If all uncorrupted equations share a solution, an entirely
uncorrupted support would give bᵀy = 0 by substitution. Thus at least
one corrupted row belongs to every conflict, and a sole corruption
belongs to all conflicts. With several corruptions there is no promise
to find them all. For unit tolerances and observations 0,0,0,10,11 of
a constant, x = 5.5 gives U = 5.5 and comparing the first and last
rows gives L = 5.5. The observation 10 is missed.

For x = 0 and h x = h with h = 10⁻¹² and unit tolerances, x = h/(1+h)
and y = (−h,1) give δ* = h/(1+h). Using tolerances (1,h) instead
gives 1/2 at x = 1/2. This change concerns the measurement model only.

## Independent stream control

Use distinct integer abscissas uᵢ and rows (1,uᵢ) for a two-parameter
line. A dual extreme point can be chosen with at most three signed
coordinates, since there are two annihilation equations and one active
budget. For positive optimum a cancelling pair wastes budget, and no
two distinct rows are dependent. Enumerate triples i < j < k with
coefficients (uⱼ−uₖ, uₖ−uᵢ, uᵢ−uⱼ). Maximize the absolute weighted
ratio. Recover a primal line from two tight equations with residual
bᵢ−aᵢx = sign(yᵢ) σᵢ δ*, orienting y to positive bᵀy. Verify every
row independently, including for zero optimum. The exact annihilation
and checked primal residuals suffice to validate the result even without
trusting the enumeration argument. This cubic reference is suitable for
small tests. Use an optional external LP for general dimensions.
