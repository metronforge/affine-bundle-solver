/* Private helper checks, without exporting test symbols from the verifier. */
#include "../src/status_certificate.c"
#include <float.h>
#include <stdio.h>

int main(void) {
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    const double invalid[] = {NAN, INFINITY, -INFINITY};
    int old = fegetround();
    for (int j = 0; j < 3; ++j) {
        double q = invalid[j];
        if (hypot_up(0, q) != INFINITY || hypot_up(q, 1) != INFINITY ||
            norm_aug_lower(NULL, q, 0) != INFINITY ||
            interval_abs_up(q, 0) != INFINITY || interval_abs_up(0, q) != INFINITY ||
            ratio_up(0, q) != INFINITY || ratio_up(q, 1) != INFINITY) return 1;
    }
    for (int k = 0; k < 4; ++k) {
        double A[] = {1, 0, 0, 1}, b[] = {0, 1}, x[] = {0, 0};
        double lu[] = {2, 0, 0, 1}, scale[] = {DBL_MAX, 1};
        int order[] = {0, 1};
        BSUniqueWitness u = {2, 2, order, scale, order, lu, x};
        double y[] = {0x1p-1074, DBL_MAX}, lo, hi, eta;
        BSInconsistentWitness d = {2, y, 0};
        if (fesetround(modes[k])) return 1;
        if (!bs_verify_unique(A,b,2,2,&u,&eta) || eta != INFINITY ||
            fegetround() != modes[k]) return 1;
        if (!bs_verify_inconsistent(A,b,2,2,&d,&lo,&hi,&eta) || eta != INFINITY ||
            fegetround() != modes[k]) return 1;
    }
    puts("invalid bounds and overflow rejection: PASS");
    return fesetround(old);
}
