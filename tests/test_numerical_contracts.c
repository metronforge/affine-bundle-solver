#include <affine_bundle/candidate_check.h>
#include <affine_bundle/certified_api.h>
#include <affine_bundle/router.h>
#include <affine_bundle/solve.h>
#include <affine_bundle/stream.h>
#include <float.h>
#include <math.h>
#include "test_fp_control.h"
#include "test_require.h"

static void check_floating_point_modes(void)
{
    double a = DBL_MIN, b = 0, x = 0, z = 0.5, one = 1;
    int zero = 0;
    BSInfiniteWitness iw = {1, &x, &z};
    BSUniqueWitness uw = {1, 1, &zero, &one, &zero, &one, &one};
    BSInconsistentWitness cw = {1, &one, 0};
    BSOperationalPolicyV1 policy;
    BSCandidateCheckResultV1 check;
    BSCertificateResultV1 cert;
    bs_default_operational_policy(&policy);
    bs_init_candidate_check_result(&check);
    bs_init_certificate_result(&cert);
    double eta, lo, hi;
    REQUIRE(bs_verify_infinite(&a,&b,1,1,&iw,&eta) == 0 && eta >= 1.0);
    REQUIRE(abs_check_candidate(&a,&b,&z,1,1,&policy,&check) == BS_CANDIDATE_CHECK_OK);
    REQUIRE(check.verdict == BS_CANDIDATE_NOT_ESTABLISHED);
    REQUIRE(check.mixed_backward_error_up >= 1.0);
    REQUIRE(bs_verify_unique(&one,&one,1,1,&uw,&eta) == 0);
    REQUIRE(bs_verify_inconsistent(&b,&one,1,1,&cw,&lo,&hi,&eta) == 0);
    unsigned long saved = fp_control();
    for (size_t i = 0; i < sizeof(flush_modes)/sizeof(flush_modes[0]); ++i) {
        set_fp_control(saved | flush_modes[i]);
        unsigned long control = fp_control();
        if ((control & flush_modes[i]) == 0) {
            set_fp_control(saved);
            REQUIRE(i > 0);
            continue;
        }
        REQUIRE(bs_verify_infinite(&a,&b,1,1,&iw,&eta) != 0 && isinf(eta));
        REQUIRE(bs_verify_unique(&one,&one,1,1,&uw,&eta) != 0 && isinf(eta));
        REQUIRE(bs_verify_inconsistent(&b,&one,1,1,&cw,&lo,&hi,&eta) != 0 && isinf(eta));
        REQUIRE(abs_check_candidate(&a,&b,&z,1,1,&policy,&check) ==
                BS_CANDIDATE_CHECK_NUMERICAL_FAILURE);
        REQUIRE(check.verdict == BS_CANDIDATE_BOUND_UNAVAILABLE);
        REQUIRE(bs_certify_candidate(&a,&b,&x,1,1,&cert) == BS_CERTIFY_NUMERICAL_FAILURE);
        REQUIRE(cert.nearby_status_mask == 0 && isinf(cert.eta_infinite));
        REQUIRE(fp_control() == control);
        BSCertifiedResult legacy;
        REQUIRE(bsolve_certified_api(&one,&one,NULL,1,1,1,2,2,17,0,&legacy) == 0);
        REQUIRE(legacy.accepted_status_mask == 0);
        REQUIRE((fp_control() & flush_modes[i]) == flush_modes[i]);
        set_fp_control(saved);
    }
    REQUIRE(bs_verify_infinite(&a,&b,1,1,&iw,&eta) == 0 && eta >= 1.0);
}

static void check_status(const double *A, const double *b, int m, int n, int expected)
{
    BSOperationalPolicyV1 policy;
    BSOperationalResultV1 result;
    bs_default_operational_policy(&policy);
    for (int custom = 0; custom <= 1; ++custom) {
        if (custom) policy.quality_threshold *= 2;
        bs_init_operational_result(&result);
        REQUIRE(bsolve_router_policy_api(A,b,NULL,m,n,1,2,2,17,0,&policy,&result)
                == BS_POLICY_OK);
        if (result.operational_status != expected)
            fprintf(stderr, "n=%d A[0]=%g b[last]=%g custom=%d got=%d expected=%d\n",
                    n,A[0],b[m-1],custom,result.operational_status,expected);
        REQUIRE(result.operational_status == expected);
        if (expected == ABS_STATUS_UNIQUE)
            REQUIRE(result.router_meta[ABS_OUT_BERR] == 0.0);
        else
            REQUIRE(isnan(result.router_meta[ABS_OUT_BERR]));
        if (expected != ABS_STATUS_UNDECIDABLE) {
            REQUIRE(isfinite(result.router_meta[ABS_OUT_RELRES]));
            REQUIRE(result.router_meta[ABS_OUT_RANK] == n);
        }
    }
}

static void check_router_range(void)
{
    /* Every exact power of two, including subnormal inputs. */
    for (int e = DBL_MIN_EXP-DBL_MANT_DIG; e < DBL_MAX_EXP; ++e) {
        double s = scalbn(1.0,e), A[] = {s,s}, b[] = {s,-s}, x;
        check_status(A,b,1,1,ABS_STATUS_UNIQUE);
        check_status(A,b,2,1,ABS_STATUS_INCONSISTENT);
        ABSStream *st = abs_stream_create(1);
        REQUIRE(st && abs_stream_insert(st,A,s) == ABS_INSERT_GROW);
        REQUIRE(abs_stream_solution(st,&x) == 1 && x == 1.0);
        REQUIRE(abs_stream_insert(st,A,-s) == ABS_INSERT_CONTRA);
        /* A closed stream rejects subsequent rows without counting them. */
        REQUIRE(abs_stream_insert(st,A,s) == ABS_INSERT_CONTRA);
        long long seen, deferred;
        abs_stream_counts(st,&seen,&deferred);
        REQUIRE(seen == 2 && deferred == 0);
        abs_stream_destroy(st);
    }
    const int widths[] = {1, 48, 192};
    const double scales[] = {1, 1e200, 8e307, 9e307, 1e308};
    for (size_t k = 0; k < sizeof(widths)/sizeof(widths[0]); ++k) {
        int n = widths[k];
        double *A = calloc((size_t)(n+1)*n,sizeof(double));
        double *b = calloc((size_t)n+1,sizeof(double));
        REQUIRE(A && b);
        for (size_t j = 0; j < sizeof(scales)/sizeof(scales[0]); ++j) {
            for (int i = 0; i < n; ++i) A[i*n+i] = scales[j];
            A[n*n] = b[0] = scales[j];
            b[n] = -scales[j];
            check_status(A,b,n+1,n,ABS_STATUS_INCONSISTENT);
        }
        for (int i = 0; i < n; ++i) A[i*n+i] = 1;
        A[n*n] = 1;
        b[0] = 0;
        b[n] = 1e-317;
        check_status(A,b,n+1,n,ABS_STATUS_UNDECIDABLE);
        A[n*n] = 0;
        b[0] = 1;
        b[n] = 1e-316;
        check_status(A,b,n+1,n,ABS_STATUS_UNDECIDABLE);
        free(A);
        free(b);
    }
}

static void check_stream_and_solve(void)
{
    double tiny = 1e-310, row[] = {1.7e308,1.7e308}, x[2] = {0};
    ABSStream *s = abs_stream_create(1);
    REQUIRE(s && abs_stream_insert(s,&tiny,tiny) == ABS_INSERT_GROW);
    REQUIRE(abs_stream_solution(s,x) == 1 && fabs(x[0]-1) < 1e-14);
    abs_stream_destroy(s);
    s = abs_stream_create(2);
    REQUIRE(s && abs_stream_insert(s,row,1e308) == ABS_INSERT_GROW);
    REQUIRE(abs_stream_solution(s,x) == 1 && isfinite(x[0]) && isfinite(x[1]));
    REQUIRE(fabs(1.7*(x[0]+x[1])-1) < 1e-14);
    abs_stream_destroy(s);

    double a = 1e-200, b = 1e200, one = 1, out[ABS_OUT_LEN];
    long long seen, deferred;
    s = abs_stream_create(1);
    REQUIRE(s && abs_stream_insert(s,&a,b) == ABS_INSERT_DEFER);
    abs_stream_counts(s,&seen,&deferred);
    abs_stream_status(s,out);
    REQUIRE(seen == 1 && deferred == 1 && out[ABS_OUT_RANK_LO] == 0);
    REQUIRE(out[ABS_OUT_STATUS] == ABS_STATUS_UNDECIDABLE);
    REQUIRE(abs_stream_insert(s,&one,one) == ABS_INSERT_GROW);
    REQUIRE(abs_stream_solution(s,x) == 0);
    abs_stream_destroy(s);

    BSOperationalPolicyV1 policy;
    BSSolveResultV1 result;
    bs_default_operational_policy(&policy);
    bs_init_solve_result(&result);
    x[0] = 42;
    REQUIRE(bsolve(&a,&b,1,1,&policy,x,&result) == BS_SOLVE_NUMERICAL_FAILURE);
    REQUIRE(x[0] == 0);
}

static void check_diagnostics(void)
{
    const double A[] = {1,0,1,1e-11}, b[] = {1,1}, invalid = NAN;
    double out[ABS_OUT_LEN];
    int rows[64];
    REQUIRE(bsolve_router_diag_api(A,b,NULL,2,2,1,2,2,17,0,out,rows,64) > 0);
    REQUIRE(bsolve_router_diag_api(&invalid,b,NULL,1,1,1,2,2,17,0,out,rows,64) == 0);
    REQUIRE(out[ABS_OUT_STATUS] == ABS_STATUS_FAIL && bsolve_last_grey_total_api() == 0);
    REQUIRE(bsolve_last_core_qr_rank_api() == -1);
    REQUIRE(bsolve_router_diag_api(A,b,NULL,2,2,1,2,2,17,0,out,rows,64) > 0);
    bsolve_router_api(&invalid,b,NULL,1,1,1,2,2,17,0,out);
    REQUIRE(bsolve_last_grey_total_api() == 0 && bsolve_last_core_qr_rank_api() == -1);
    REQUIRE(bsolve_router_diag_api(b,b,NULL,1,1,1,2,2,17,0,out,rows,64) == 0);
    REQUIRE(out[ABS_OUT_STATUS] == ABS_STATUS_UNIQUE);
    REQUIRE(bsolve_last_grey_total_api() == 0);
}

int main(void)
{
    check_floating_point_modes();
    check_router_range();
    check_stream_and_solve();
    check_diagnostics();
    puts("numerical range, environment and diagnostic contracts: PASS");
    return 0;
}
