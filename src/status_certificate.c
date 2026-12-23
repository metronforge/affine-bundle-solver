/*
 * status_certificate.c -- Independent checker for unique / infinite / inconsistent proof objects.
 *
 * Copyright 2026 Viktor Mikhalkin
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#pragma STDC FENV_ACCESS ON
#include "affine_bundle/status_certificate.h"
#include <fenv.h>
#include "strict_environment.h"
#include <limits.h>
#include <math.h>
#include <omp.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#ifdef ABS_TEST_VERIFIER_ALLOC
extern void *abs_test_verifier_malloc(size_t);
extern void *abs_test_verifier_calloc(size_t, size_t);
#define malloc abs_test_verifier_malloc
#define calloc abs_test_verifier_calloc
#endif

static int finite_vec(const double *x, size_t n) {
    if (!x) return 0;
    for (size_t i = 0; i < n; ++i) if (!isfinite(x[i])) return 0;
    return 1;
}

static void dot_interval(const double *a, const double *b, int n,
                         double *lo, double *hi) {
    volatile double s, p;
    if (fesetround(FE_DOWNWARD)) { *lo = *hi = NAN; return; }
    s = 0.0;
    for (int k = 0; k < n; ++k) { p = a[k] * b[k]; s = s + p; }
    *lo = s;
    if (fesetround(FE_UPWARD)) { *hi = NAN; return; }
    s = 0.0;
    for (int k = 0; k < n; ++k) { p = a[k] * b[k]; s = s + p; }
    *hi = s;
}

/* Directed LASSQ-style Euclidean norms.  Direct sum(v*v) loses
   availability when the data live near either end of the binary64 exponent
   range.  A power-of-two scale is exact, so all squaring is performed on
   O(1) numbers and only the final result is rescaled.  Under the strict build
   used by this checker, sqrt and the arithmetic below honor the active
   directed rounding mode. */
static int max_abs_exp_vec(const double *a, int n, double extra, int have_extra) {
    int emax = FP_ILOGB0;
    for (int i = 0; i < n; ++i) {
        double q = fabs(a[i]);
        if (!isfinite(q)) return INT_MAX;
        if (q > 0.0) { int e = ilogb(q); if (emax == FP_ILOGB0 || e > emax) emax = e; }
    }
    if (have_extra) {
        double q = fabs(extra);
        if (!isfinite(q)) return INT_MAX;
        if (q > 0.0) { int e = ilogb(q); if (emax == FP_ILOGB0 || e > emax) emax = e; }
    }
    return emax;
}

static double scaled_norm_dir(const double *a, int n, double extra, int have_extra, int mode) {
    int e = max_abs_exp_vec(a, n, extra, have_extra);
    if (e == INT_MAX) return INFINITY; /* never skip NaN as if it were zero */
    if (e == FP_ILOGB0) return 0.0;
    volatile double ss = 0.0, r, p, root, out;
    if (fesetround(mode)) return INFINITY;
    /* Scale magnitudes. A tiny negative component rounded upward toward
       zero before squaring would not supply an upper bound. */
    for (int i = 0; i < n; ++i) {
        r = scalbn(fabs(a[i]), -e); p = r * r; ss = ss + p;
    }
    if (have_extra) { r = scalbn(fabs(extra), -e); p = r * r; ss = ss + p; }
    root = sqrt(ss);
    out = scalbn(root, e);
    return out;
}

static double norm_up(const double *a, int n) {
    return scaled_norm_dir(a, n, 0.0, 0, FE_UPWARD);
}

static double norm_lower(const double *a, int n) {
    return scaled_norm_dir(a, n, 0.0, 0, FE_DOWNWARD);
}

static double norm_aug_lower(const double *a, double b, int n) {
    return scaled_norm_dir(a, n, b, 1, FE_DOWNWARD);
}

static double hypot_up(double a, double b) {
    double v[2] = {a, b};
    return norm_up(v, 2);
}


/* Exponent-framed interval products for the inconsistent proof.  A left-null
   witness and the source may occupy opposite ends of the binary64 exponent
   range, so forming y_i*a_ij directly can overflow even when the normalized
   dot product is perfectly benign.  frexp decomposes each input exactly;
   only O(1) mantissas are multiplied and all terms are accumulated in one
   common power-of-two frame. */
static int common_product_exp(const double *y, int m,
                              const double *A, const double *b, int n) {
    int E = INT_MIN;
    for (int i = 0; i < m; ++i) {
        if (y[i] == 0.0) continue;
        int ey = 0; (void)frexp(y[i], &ey);
        if (b[i] != 0.0) {
            int eb = 0; (void)frexp(b[i], &eb);
            if (ey + eb > E) E = ey + eb;
        }
        for (int j = 0; j < n; ++j) if (A[(size_t)i*n+j] != 0.0) {
            int ea = 0; (void)frexp(A[(size_t)i*n+j], &ea);
            if (ey + ea > E) E = ey + ea;
        }
    }
    return E;
}

static double product_in_frame_dir(double a, double b, int E, int mode) {
    if (a == 0.0 || b == 0.0) return 0.0;
    int ea = 0, eb = 0;
    double ma = frexp(a, &ea), mb = frexp(b, &eb);
    volatile double p, q;
    if (fesetround(mode)) return NAN;
    p = ma * mb;
    q = scalbn(p, ea + eb - E);
    return q;
}

static void dot_interval_frame(const double *a, const double *b, int n, int E,
                               double *lo, double *hi) {
    volatile double s, p;
    if (fesetround(FE_DOWNWARD)) { *lo = *hi = NAN; return; }
    s = 0.0;
    for (int k = 0; k < n; ++k) { p = product_in_frame_dir(a[k], b[k], E, FE_DOWNWARD); s = s + p; }
    *lo = s;
    if (fesetround(FE_UPWARD)) { *hi = NAN; return; }
    s = 0.0;
    for (int k = 0; k < n; ++k) { p = product_in_frame_dir(a[k], b[k], E, FE_UPWARD); s = s + p; }
    *hi = s;
}

/* Downward lower bound for |a|*b*2^{-E}, with b>=0. */
static double positive_product_lower_frame(double a, double b, int E) {
    if (!(a > 0.0) || !(b > 0.0)) return 0.0;
    int ea = 0, eb = 0;
    double ma = frexp(a, &ea), mb = frexp(b, &eb);
    volatile double p, q;
    if (fesetround(FE_DOWNWARD)) return NAN;
    p = ma * mb;
    q = scalbn(p, ea + eb - E);
    return q;
}

/* fmax can discard a NaN. Reject either invalid endpoint before comparing. */
static double interval_abs_up(double lo, double hi) {
    if (!isfinite(lo) || !isfinite(hi) || lo > hi) return INFINITY;
    return fmax(fabs(lo), fabs(hi));
}

static double ratio_up(double num, double den) {
    if (!isfinite(num) || !isfinite(den) || num < 0.0 || den < 0.0) return INFINITY;
    if (den == 0.0) return num == 0.0 ? 0.0 : INFINITY;
    if (fesetround(FE_UPWARD)) return INFINITY;
    volatile double q = num / den;
    return isfinite(q) ? q : INFINITY;
}

static double residual_abs_up(const double *a, double b,
                              const double *x, int n) {
    double lo, hi;
    volatile double rlo, rhi;
    dot_interval(a, x, n, &lo, &hi);
    if (!isfinite(lo) || !isfinite(hi)) return INFINITY;
    if (fesetround(FE_DOWNWARD)) return INFINITY;
    rlo = lo - b;
    if (fesetround(FE_UPWARD)) return INFINITY;
    rhi = hi - b;
    return interval_abs_up(rlo, rhi);
}

/* Both primal constructions set the entire RHS from the candidate. */
static double primal_row_up(const double *a, double b, const double *x, int n,
                            double da, double xn) {
    if (!isfinite(da) || !isfinite(xn)) return INFINITY;
    double res = residual_abs_up(a, b, x, n);
    if (!isfinite(res)) return INFINITY;
    if (fesetround(FE_UPWARD)) return INFINITY;
    volatile double db = res + da * xn;
    if (!isfinite(db)) return INFINITY;
    double pert = hypot_up(da, db);
    return ratio_up(pert, norm_aug_lower(a, b, n));
}

static int valid_perm(const int *p, int n) {
    int *seen = (int *)calloc((size_t)n, sizeof(int));
    if (!seen) return -1;
    for (int i = 0; i < n; ++i) {
        if (p[i] < 0 || p[i] >= n || seen[p[i]]) { free(seen); return 0; }
        seen[p[i]] = 1;
    }
    free(seen);
    return 1;
}

#if defined(__GNUC__) || defined(__clang__)
#define ABS_NOINLINE __attribute__((noinline))
#else
#define ABS_NOINLINE
#endif

/* One directed-rounding pass of the unique-object row reconstruction.  The
   caller sets the rounding mode; this function performs no mode change.

   For source row i selected as factor row lr = perm[ks] it forms, for every
   column j,
       acc[j] = sum_{k=0}^{min(lr,j)} L[lr,k] * U[k,j]      (L[lr,lr] = 1)
       e[j]   = scale * acc[j] - a[j]
   with every product and sum rounded in the caller's mode.  For each j the
   terms are added in increasing k, starting from 0.0, which is exactly the
   operation sequence of the former materialized dot product minus its
   structural zero terms (k > lr or k > j).  Adding an exact zero leaves a
   nonzero partial sum unchanged in every rounding mode, so the two
   formulations differ at most in the sign of an exactly-zero interval
   endpoint, which fabs() removes before any radius is formed.

   The loop is ordered over k and then over j, so each pass streams rows of
   the packed factor instead of striding down its columns, and the rounding
   mode is set twice per selected row rather than four times per entry.
   noinline keeps every floating-point operation of the pass inside a call
   made after the caller's fesetround, so none can be scheduled across a mode
   change.  The strict flags forbid contraction (see CMakeLists.txt), which
   the bit-identity above also requires. */
ABS_NOINLINE static void unique_row_pass(const double *restrict lu, int n,
                                         int lr, double scale,
                                         const double *restrict arow,
                                         double *restrict acc,
                                         double *restrict e) {
    for (int j = 0; j < n; ++j) acc[j] = 0.0;
    for (int k = 0; k <= lr; ++k) {
        double lk = (k < lr) ? lu[(size_t)lr*n+k] : 1.0;
        const double *urow = lu + (size_t)k*n;
        for (int j = k; j < n; ++j) { double p = lk * urow[j]; acc[j] = acc[j] + p; }
    }
    for (int j = 0; j < n; ++j) { double s = scale * acc[j]; e[j] = s - arow[j]; }
}

void bs_unique_witness_free(BSUniqueWitness *w) {
    if (!w) return;
    free(w->idx); free(w->scale); free(w->perm); free(w->packed_lu); free(w->x);
    memset(w, 0, sizeof(*w));
}
void bs_infinite_witness_free(BSInfiniteWitness *w) {
    if (!w) return; free(w->x); free(w->z); memset(w, 0, sizeof(*w));
}
void bs_inconsistent_witness_free(BSInconsistentWitness *w) {
    if (!w) return; free(w->y); memset(w, 0, sizeof(*w));
}

int bs_verify_unique(const double *A, const double *b, int m, int n,
                     const BSUniqueWitness *w, double *eta_up) {
    if (eta_up) *eta_up = INFINITY;
    if (!A || !b || !w || !eta_up || m < n || n <= 0 || w->m != m || w->n != n)
        return 1;
    if (!bs_gradual_underflow()) return 6;
    if (!finite_vec(A, (size_t)m*n) || !finite_vec(b, (size_t)m) ||
        !finite_vec(w->x, (size_t)n) || !finite_vec(w->scale, (size_t)n) ||
        !finite_vec(w->packed_lu, (size_t)n*n)) return 2;
    int permutation = w->perm ? valid_perm(w->perm, n) : 0;
    if (permutation < 0) return BS_VERIFY_ALLOCATION_FAILURE;
    if (!permutation) return 3;

    int *pos = (int *)malloc((size_t)m * sizeof(int));
    if (!pos) return BS_VERIFY_ALLOCATION_FAILURE;
    for (int i = 0; i < m; ++i) pos[i] = -1;
    for (int i = 0; i < n; ++i) {
        if (!w->idx || w->idx[i] < 0 || w->idx[i] >= m || pos[w->idx[i]] >= 0 ||
            !(w->scale[i] > 0.0) || w->packed_lu[(size_t)i*n+i] == 0.0) {
            free(pos); return 5;
        }
        pos[w->idx[i]] = i;
    }

    fenv_t caller_env;
    if (fegetenv(&caller_env)) { free(pos); return 6; }
    double xn_up = norm_up(w->x, n), best = 0.0;
    int xn_finite = isfinite(xn_up);
    double *row_eta = (double *)malloc((size_t)m * sizeof(double));
    if (!row_eta) { free(pos); fesetenv(&caller_env); return BS_VERIFY_ALLOCATION_FAILURE; }

    /* The source rows are independent after witness validation.  Every worker
       owns its fenv and reconstruction buffers; a source-order serial maximum
       below deliberately avoids an OpenMP floating-point reduction. */
    int workers = 1, worker_setup_failed = 0, allocation_failed = 0;
    const char *thread_text = getenv("ABS_CERT_UNIQUE_THREADS");
    if (thread_text && *thread_text) {
        char *end = NULL;
        long requested = strtol(thread_text, &end, 10);
        if (end && *end == '\0' && requested > 0 && requested <= INT_MAX)
            workers = requested > m ? m : (int)requested;
    }
#ifdef ABS_TEST_UNIQUE_ROW_HOOK
    /* The historical row differential records hook calls in append order.
       Keep this test-only observer serial; installed code remains parallel. */
    workers = 1;
#endif

#pragma omp parallel num_threads(workers) shared(row_eta) reduction(|:worker_setup_failed,allocation_failed)
    {
#ifdef ABS_TEST_UNIQUE_THREAD_HOOK
        extern void abs_test_unique_thread_hook(int entering);
        abs_test_unique_thread_hook(1);
#endif
        fenv_t worker_env;
        int worker_ok = bs_gradual_underflow() && !fegetenv(&worker_env);
        double *ehi = worker_ok ? (double *)malloc((size_t)n*sizeof(double)) : NULL;
        double *elo = worker_ok ? (double *)malloc((size_t)n*sizeof(double)) : NULL;
        double *evec = worker_ok ? (double *)malloc((size_t)n*sizeof(double)) : NULL;
        if (!worker_ok) worker_setup_failed = 1;
        else if (!ehi || !elo || !evec) {
            allocation_failed = 1;
            worker_ok = 0;
        }
#pragma omp for schedule(static)
        for (int i = 0; i < m; ++i) {
            double q = INFINITY;
            if (worker_ok && xn_finite) {
                double da_up = 0.0;
                int ks = pos[i];
                if (ks >= 0) {
                    int row_finite = 1;
                    int lr = w->perm[ks];
                    const double *arow = A + (size_t)i*n;
                    if (fesetround(FE_DOWNWARD)) row_finite = 0;
                    unique_row_pass(w->packed_lu, n, lr, w->scale[ks], arow, evec, elo);
                    if (fesetround(FE_UPWARD)) row_finite = 0;
                    unique_row_pass(w->packed_lu, n, lr, w->scale[ks], arow, evec, ehi);
                    for (int j = 0; j < n; ++j) {
                        evec[j] = interval_abs_up(elo[j], ehi[j]);
                        if (!isfinite(elo[j]) || !isfinite(ehi[j]) || !isfinite(evec[j]))
                            row_finite = 0;
                    }
#ifdef ABS_TEST_UNIQUE_ROW_HOOK
                    /* Test-only observation point (never compiled into
                       installed libraries).  This target is serial above. */
                    extern void abs_test_unique_row_hook(int row, int n, const double *lo,
                                                         const double *hi, const double *err);
                    abs_test_unique_row_hook(i, n, elo, ehi, evec);
#endif
                    da_up = row_finite ? norm_up(evec, n) : INFINITY;
                }
                q = primal_row_up(A+(size_t)i*n, b[i], w->x, n, da_up, xn_up);
            }
            row_eta[i] = q;
        }
        free(ehi); free(elo); free(evec);
        if (worker_ok && fesetenv(&worker_env)) worker_setup_failed = 1;
#ifdef ABS_TEST_UNIQUE_THREAD_HOOK
        abs_test_unique_thread_hook(0);
#endif
    }
    if (worker_setup_failed || allocation_failed) {
        free(pos); free(row_eta); fesetenv(&caller_env);
        return allocation_failed ? BS_VERIFY_ALLOCATION_FAILURE : 6;
    }
    for (int i = 0; i < m; ++i) if (row_eta[i] > best) best = row_eta[i];
    free(pos); free(row_eta);
    if (fesetenv(&caller_env)) return 6;
    *eta_up = best;
    return isfinite(best) ? 0 : 7;
}

int bs_verify_infinite(const double *A, const double *b, int m, int n,
                       const BSInfiniteWitness *w, double *eta_up) {
    if (eta_up) *eta_up = INFINITY;
    if (!A || !b || !w || !eta_up || m < 0 || n <= 0 || w->n != n) return 1;
    if (!bs_gradual_underflow()) return 6;
    if (!finite_vec(A, (size_t)m*n) || !finite_vec(b, (size_t)m) ||
        !finite_vec(w->x, (size_t)n) || !finite_vec(w->z, (size_t)n)) return 2;
    fenv_t caller_env;
    if (fegetenv(&caller_env)) return 4;
    int rc = 4;
    double zn_lo = norm_lower(w->z, n);
    if (!isfinite(zn_lo) || !(zn_lo > 0.0)) { rc = 3; goto done; }
    double xn_up = norm_up(w->x, n), best = 0.0;
    if (!isfinite(xn_up)) goto done;
    for (int i = 0; i < m; ++i) {
        const double *a = A+(size_t)i*n;
        double lo, hi;
        dot_interval(a, w->z, n, &lo, &hi);
        double erow = ratio_up(interval_abs_up(lo, hi), zn_lo);
        double q = primal_row_up(a, b[i], w->x, n, erow, xn_up);
        if (!isfinite(q)) goto done;
        if (q > best) best = q;
    }
    rc = 0;
done:
    if (fesetenv(&caller_env)) return 4;
    if (!rc) *eta_up = best;
    return rc;
}

int bs_verify_inconsistent(const double *A, const double *b, int m, int n,
                           const BSInconsistentWitness *w,
                           double *ytb_lo, double *ytb_hi, double *eta_up) {
    if (eta_up) *eta_up = INFINITY;
    if (!A || !b || !w || !ytb_lo || !ytb_hi || !eta_up ||
        m <= 0 || n < 0 || w->m != m || w->pivot_row < 0 || w->pivot_row >= m) return 1;
    if (!bs_gradual_underflow()) return 6;
    if (!finite_vec(A, (size_t)m*n) || !finite_vec(b, (size_t)m) || !finite_vec(w->y, (size_t)m)) return 2;
    int k = w->pivot_row;
    if (w->y[k] == 0.0) return 3;
    fenv_t caller_env;
    if (fegetenv(&caller_env)) return 6;

    int E = common_product_exp(w->y, m, A, b, n);
    if (E == INT_MIN) { fesetenv(&caller_env); return 4; }

    /* Bounds are for 2^{-E} y^T b.  The positive power-of-two frame changes
       neither the sign proof nor the relative perturbation radius. */
    double lb, ub; dot_interval_frame(w->y, b, m, E, &lb, &ub);
    *ytb_lo = lb; *ytb_hi = ub;
    if (!isfinite(lb) || !isfinite(ub) || lb > ub || !(lb > 0.0 || ub < 0.0)) {
        fesetenv(&caller_env); return 4;
    }

    double *col = (double *)malloc((size_t)m*sizeof(double));
    double *qvec = (double *)malloc((size_t)(n > 0 ? n : 1)*sizeof(double));
    if (!col || !qvec) { free(col); free(qvec); fesetenv(&caller_env); return BS_VERIFY_ALLOCATION_FAILURE; }
    for (int j = 0; j < n; ++j) {
        for (int i = 0; i < m; ++i) col[i] = A[(size_t)i*n+j];
        double lo, hi; dot_interval_frame(col, w->y, m, E, &lo, &hi);
        qvec[j] = interval_abs_up(lo, hi);
    }
    double Hs = norm_up(qvec, n); /* upper bound for 2^{-E} ||A^T y|| */
    double src = norm_aug_lower(A+(size_t)k*n, b[k], n);
    double dens = isfinite(src) ? positive_product_lower_frame(fabs(w->y[k]), src, E)
                                : INFINITY;
    double q = ratio_up(Hs, dens);
    free(col); free(qvec);
    if (fesetenv(&caller_env) || !isfinite(q)) return 6;
    *eta_up = q;
    return 0;
}
