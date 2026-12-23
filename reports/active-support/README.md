# When is the infimum for a target status zero? (#82)

Let $n\ge1$ be fixed. Work over the reals, at fixed shape, with the
source-relative rowwise perturbation measure of the manuscript. Let
$S$ contain the nonzero augmented source rows, $s=|S|$,
$W=[A_S\ b_S]$, $r=\operatorname{rank}A_S$ and
$k=\operatorname{rank}W$. Write $d_T$ for the infimum of the cost of
moving to a system of exact status $T$, with empty infimum $+\infty$.

## Proposition

| Target | Necessary and sufficient for zero infimum | Zero is attained exactly when |
|---|---|---|
| Unique | $s\ge n$ and $k\le n$ | $r=k=n$ |
| Infinitely many solutions | $k<n$ | $r=k<n$ |
| Inconsistent | $r<s$ | $r<k$ |

**Reduction.** At finite cost every zero augmented row stays zero.
Deleting it preserves every solution, and reinserting zeros preserves
the cost. On the remaining rows the maximum of the Euclidean changes
divided by the fixed positive source norms induces ordinary convergence.
Indeed it lies between the maximum absolute row change divided by the
largest and smallest source norms. Thus we can work on the whole active
matrix space. This uses only convergence to this fixed source. No symmetry
or triangle inequality for the original two-argument measure is required.
If $s=0$ all rows are frozen and only the infinite class is reachable.

**Necessity.** A unique target needs at least $n$ active rows, and its
augmented matrix has rank $n$. Infinite targets have augmented rank at
most $n-1$. Matrices of rank at most a given integer form a closed set,
since all the larger minors vanish. These inequalities survive passage
to the limit. If $r=s$, some $s$-column minor of the coefficient matrix
is nonsingular and stays so nearby. Then every nearby right-hand side
is attainable. Inconsistency cannot approach this source.

**Sufficiency for compatible targets, including incompatible sources.**
Use $q=n$ for the unique line and $q=k$ for the infinite line. In both
cases $k\le q\le\min(s,n)$. Extend a basis of the column space of $W$
to $q$ independent vectors in $\mathbb R^s$. With these as columns of
$U$, write $W=U[C\ c]$. For $q>0$ put

$$
 C(t)=C+t[I_q\ 0],\qquad W(t)=U[C(t)\ c].
$$

The determinant of the first $q$ columns of $C(t)$ is monic of degree
$q$. Choose nonzero $t$ tending to zero outside its finite root set.
Then $C(t)$ maps onto $\mathbb R^q$. Consequently $UC(t)$ has rank
$q$ and contains $Uc$ in its image. The targets have the required
status and converge to $W$, even with the right-hand side fixed.
If $q=0$, the zero system itself suffices. An approaching solution
vector need not remain bounded.

**Sufficiency for inconsistency.** If $r<s$, take a nonzero left null
vector $y$ of $A_S$. Replace $b_S$ by $b_S+t y$. Its pairing with
$y$ is $y^T b_S+t\|y\|^2$, nonzero except at one value of $t$.
Taking a sequence to zero gives the claim. Every construction extends
by frozen zeros.

**Attainment and the earlier proposition.** A zero-cost perturbation
preserves each row. The last column of the table follows from consistency
iff $r=k$ and the nullity formula. For compatible sources $k=r$.
Under the positive-row assumption $s=m$, so $r<m$ permits approaching
inconsistency. If also $m\ge n$ and $r<n$, all three infima vanish.
This recovers Proposition 4.3. A finite verifier coordinate is the upper
bound for a particular construction. None of these equivalences implies
that its generator attains the infimum or returns a particular radius.

## Boundary examples

- With one equation $0x=1$ and one unknown, replacing the coefficient
  by $t$ gives the unique solution $1/t$. The source is inconsistent,
  its uniqueness infimum is zero and its infinite infimum is positive.
  With two unknowns the same change gives infinitely many solutions
  and uniqueness is impossible.
- With two identical rows $(0,1)$ and one unknown, $r=0,k=1$. Both
  rows can approach unique data. With two independent augmented rows
  and one unknown, $k=2$ excludes even a limit of unique data.
- A single active equation $x=1$ followed by a frozen zero row has
  $s=r=1$. It cannot approach inconsistency. Counting both stored
  rows would give the wrong answer.

## Scope and editorial recommendation

[Van der Sluis and Veltkamp (1979)](https://doi.org/10.1016/0024-3795(79)90138-1)
study restoration of rank and consistency by projection.
[Golub and Van Loan (1980)](https://doi.org/10.1137/0717073)
study perturbing augmented data in total least squares. The question
here is only membership in a closure for fixed active support. We make
no priority claim and derive no formula for a positive optimal radius.

Keep this as a separate note for the current revision. A later appendix
could replace the two sufficient statements by the table after review
and a corresponding extension of the formal index. The current Lean
checks cover the earlier statements. This extension has a mathematical
proof and finite controls, with no claim of Lean verification.
