#ifndef ABS_ROUTER_RANGE_H
#define ABS_ROUTER_RANGE_H

/* Rare range fallback for the router's operational scan. These quantities
   are diagnostics, never directed-rounding bounds for the verifier. */
typedef struct { double sum; int exponent; } ScaledSquares;

static void add_square(ScaledSquares *acc, double value, int exponent) {
    if (value == 0.0) return;
    int shift;
    double mantissa = frexp(value, &shift);
    exponent += shift;
    if (acc->sum == 0.0 || exponent > acc->exponent) {
        acc->sum = scalbn(acc->sum, 2 * (acc->exponent - exponent));
        acc->exponent = exponent;
    }
    acc->sum += scalbn(mantissa * mantissa, 2 * (exponent - acc->exponent));
}

static double max_magnitude(const double *v, int n) {
    double mx = 0.0;
    for (int j=0; j<n; j++) mx = fmax(mx, fabs(v[j]));
    return mx;
}

/* Keep a and x in separate power-of-two frames. Compare the residual
   and its denominator in a common product frame even on platforms where
   long double has the same exponent range as double. */
static int scaled_compat_scan(const double *A, const double *b, const double *x,
                              int m, int n, double tc, double *rr, double *berr) {
    ScaledSquares residual = {0}, rhs = {0};
    double xmax = max_magnitude(x, n);
    int ex = xmax ? ilogb(xmax) : 0;
    double xs = 0.0;
    for (int j=0; j<n; j++) {
        double v = scalbn(x[j], -ex);
        xs += v*v;
    }
    double xn = sqrt(xs);
    int bad = 0, product_overflow = 0;
    *berr = 0.0;
    for (int i=0; i<m; i++) {
        const double *row = A + (size_t)i*n;
        double mx = max_magnitude(row, n);
        add_square(&rhs, b[i], 0);
        if (mx == 0.0) {
            if (fabs(b[i]) > tc) bad = 1;
            if (b[i] != 0.0) *berr = fmax(*berr, 1.0);
            add_square(&residual, b[i], 0);
            continue;
        }
        int ea = ilogb(mx), ep = ea + ex;
        int e = ep;
        if (b[i] != 0.0 && (!xmax || ilogb(fabs(b[i])) > ep))
            e = ilogb(fabs(b[i]));
        double ax = 0.0, as = 0.0;
        /* Keep the existing refusal for cancellation of individual
           out-of-range products. A contradiction can still be detected
           from the scaled comparison below. */
        double limit = ep >= DBL_MAX_EXP-2 ? scalbn(DBL_MAX, -ep) : DBL_MAX;
        for (int j=0; j<n; j++) {
            double a = scalbn(row[j], -ea);
            double term = a * scalbn(x[j], -ex);
            if (fabs(term) > limit) product_overflow = 1;
            ax += term;
            as += a*a;
        }
        double an = sqrt(as), bi = scalbn(b[i], -e);
        double r = fabs(scalbn(ax, ep-e) - bi);
        double den = fabs(bi) + scalbn(an*xn, ep-e);
        /* The absolute compatibility term has the row's exponent, not
           the product's. Zero rows use the separate absolute rule above. */
        if (r > tc*den + scalbn(tc*an, ea-e)) bad = 1;
        double be = den ? r/den : (r ? INFINITY : 0.0);
        if (bs_nonfinite(be)) *berr = INFINITY;
        else if (be > *berr) *berr = be;
        add_square(&residual, r, e);
    }
    if (!bad && product_overflow) *berr = INFINITY;
    if (!rhs.sum) add_square(&rhs, 1e-300, 0);
    *rr = scalbn(sqrt(residual.sum/rhs.sum), residual.exponent-rhs.exponent);
    return bad;
}

#endif
