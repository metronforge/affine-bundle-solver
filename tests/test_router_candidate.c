#include <affine_bundle/candidate_check.h>
#include <affine_bundle/certified_api.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(pred) do { if (!(pred)) { \
    fprintf(stderr, "line %d failed: %s\n", __LINE__, #pred); exit(1); \
} } while (0)

static void compare(const double *A, const double *b, int m, int n,
                    int status, int fallback)
{
    double old[ABS_OUT_LEN], out[ABS_OUT_LEN], x[193];
    CHECK(n <= 192);
    x[n] = 123;
    bsolve_router_meta_api(A,b,NULL,m,n,1,2,2,11,0,old);
    int rc = bsolve_router_candidate_api(A,b,NULL,m,n,11,out,x,n);
    CHECK(out[ABS_OUT_STATUS] == status && x[n] == 123);
    if (fallback) CHECK(out[ABS_OUT_FALLBACK] == 1);
    for (int i = 0; i < ABS_OUT_LEN; ++i)
        if (i != ABS_OUT_SECONDS)
            CHECK(old[i] == out[i] || (isnan(old[i]) && isnan(out[i])));

    if (status != ABS_STATUS_UNIQUE && status != ABS_STATUS_INFINITE) {
        CHECK(rc == ABS_BATCH_NO_CANDIDATE);
        for (int j = 0; j < n; ++j) CHECK(isnan(x[j]));
        return;
    }
    CHECK(rc == ABS_BATCH_CANDIDATE);
    /* The legacy route computes RELX before freeing its own vector.
       Using the returned vector as reference detects a different solution
       even on systems with free variables. */
    bsolve_router_meta_api(A,b,x,m,n,1,2,2,11,0,old);
    CHECK(old[ABS_OUT_RELX] == 0);
    for (int i = 0; i < m; ++i) {
        long double residual = -b[i];
        for (int j = 0; j < n; ++j)
            residual += (long double)A[i*n+j]*x[j];
        CHECK(fabsl(residual) <= 1e-12L);
    }
    if (status == ABS_STATUS_UNIQUE) CHECK(out[ABS_OUT_BERR] <= ABS_QUALITY_THRESHOLD);
    else CHECK(isnan(out[ABS_OUT_BERR]));
}

static void external(void)
{
    const double I[] = {1,0,0,1}, b[] = {1,1}, zero[] = {0,0};
    const double grey[] = {1,0,1,1e-11}, duplicate[] = {1,0,1,0}, unequal[] = {1,2};
    BSCertificateResultV1 exact, wrong;
    BSCandidateCheckResultV1 checked;
    BSOperationalPolicyV1 policy;
    bs_default_operational_policy(&policy);
    bs_init_candidate_check_result(&checked);
    bs_init_certificate_result(&exact);
    bs_init_certificate_result(&wrong);
    CHECK(abs_check_candidate(I,b,zero,2,2,&policy,&checked) == BS_CANDIDATE_CHECK_OK);
    CHECK(checked.verdict == BS_CANDIDATE_NOT_ESTABLISHED);
    CHECK(bs_certify_candidate(I,b,b,2,2,&exact) == BS_CERTIFY_OK);
    CHECK(bs_certify_candidate(I,b,zero,2,2,&wrong) == BS_CERTIFY_OK);
    /* For x=0 the RHS must vanish. Each augmented source row has norm sqrt(2). */
    CHECK(exact.eta_unique < 1e-12 && wrong.eta_unique >= 0.7071 &&
          wrong.eta_unique < 0.7072);
    CHECK(wrong.exact_source_status == BS_EXACT_SOURCE_UNKNOWN);
    CHECK(bs_certify_candidate(I,b,b,1,2,&exact) == BS_CERTIFY_OK);
    CHECK(bs_certify_candidate(I,b,zero,1,2,&wrong) == BS_CERTIFY_OK);
    CHECK(isinf(exact.eta_unique) && exact.eta_infinite < 1e-12);
    CHECK(wrong.eta_infinite >= 0.7071 && wrong.eta_infinite < 0.7072);
    CHECK(bs_certify_candidate(grey,b,zero,2,2,&wrong) == BS_CERTIFY_OK);
    CHECK(isinf(wrong.eta_unique) || wrong.eta_unique >= 0.7071);
    CHECK(bs_certify_candidate(duplicate,unequal,b,2,2,&exact) == BS_CERTIFY_OK);
    CHECK(bs_certify_candidate(duplicate,unequal,zero,2,2,&wrong) == BS_CERTIFY_OK);
    CHECK(exact.eta_inconsistent < 1e-12 && exact.eta_inconsistent == wrong.eta_inconsistent);
}

int main(void)
{
    const double I[] = {1,0,0,1}, b[] = {1,1,1,1}, unequal[] = {1,2};
    double out[ABS_OUT_LEN] = {99}, x[] = {33,44};
#define INVALID(a,r,m,n,o,v,c) \
    CHECK(bsolve_router_candidate_api(a,r,NULL,m,n,11,o,v,c) == ABS_BATCH_INVALID)
    INVALID(NULL,b,2,2,out,x,2);
    INVALID(I,NULL,2,2,out,x,2);
    INVALID(I,b,2,2,NULL,x,2);
    INVALID(I,b,2,2,out,NULL,2);
    INVALID(I,b,0,2,out,x,2);
    INVALID(I,b,2,0,out,x,2);
    INVALID(I,b,2,2,out,x,1);
    INVALID(I,b,2,INT_MAX,out,x,INT_MAX);
    CHECK(x[0] == 33 && x[1] == 44 && out[0] == 99);
    CHECK(bsolve_router_candidate_api(I,b,b,2,2,11,out,x,2) == ABS_BATCH_CANDIDATE);
    CHECK(out[ABS_OUT_RELX] == 0 && x[0] == 1 && x[1] == 1);

    compare((double[]){1,1},b,1,2,ABS_STATUS_INFINITE,0);
    compare((double[]){1,0,1,0},unequal,2,2,ABS_STATUS_INCONSISTENT,0);
    compare((double[]){1,0,1,1e-11},b,2,2,ABS_STATUS_UNDECIDABLE,0);
    compare((double[]){1,0,1,NAN},b,2,2,ABS_STATUS_FAIL,0);
    compare((double[]){1,0,1,0,1,0,1,0x1p-50},b,4,2,ABS_STATUS_INFINITE,1);
    compare((double[]){1,0,0,1,0,0,0,1,0,0,0,1},b,4,3,ABS_STATUS_UNIQUE,0);

    static double matrix[384*192], rhs[384];
    for (int n = 48; n <= 192; n *= 4) {
        for (int i = 0; i < 2*n; ++i) {
            rhs[i] = 1;
            for (int j = 0; j < n; ++j) matrix[i*n+j] = j == i%n;
        }
        compare(matrix,rhs,n,n,ABS_STATUS_UNIQUE,0);
        compare(matrix,rhs,2*n,n,ABS_STATUS_UNIQUE,0);
    }
    external();
    puts("batch route identity, metadata and external certificates: PASS");
    return 0;
}
