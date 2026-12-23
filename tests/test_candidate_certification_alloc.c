#define _POSIX_C_SOURCE 200809L
#include <affine_bundle/certified_api.h>
#include "test_require.h"
#include <math.h>
#include <omp.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

static int allocation_index, fail_at, failure_observed;
static int saw_qrcp_reject, saw_dgesdd_attempt, saw_dgesdd_verify;

static int fail_now(void)
{
    ++allocation_index;
    if (fail_at && allocation_index == fail_at) {
        failure_observed = 1;
        return 1;
    }
    return 0;
}

void *abs_test_certificate_malloc(size_t size)
{
    return fail_now() ? NULL : malloc(size);
}

void *abs_test_certificate_calloc(size_t count, size_t size)
{
    return fail_now() ? NULL : calloc(count, size);
}

void abs_test_infinite_fastpath_hook(int phase)
{
    if (phase == 2) saw_qrcp_reject = 1;
    if (phase == 3) saw_dgesdd_attempt = 1;
    if (phase == 4) saw_dgesdd_verify = 1;
}

int abs_test_infinite_force_qrcp_reject(void) { return 1; }

static int run(BSCertificateResultV1 *result)
{
    const double A[] = {1.0, 0.0};
    const double b[] = {1.0};
    const double x[] = {1.0, 0.0};
    bs_init_certificate_result(result);
    return bs_certify_candidate(A, b, x, 1, 2, result);
}

static int verifier_index, verifier_fail_at, fail_worker;

void *abs_test_verifier_malloc(size_t size)
{
    if (fail_worker) return omp_get_thread_num() == 1 ? NULL : malloc(size);
    return ++verifier_index == verifier_fail_at ? NULL : malloc(size);
}

void *abs_test_verifier_calloc(size_t count, size_t size)
{
    return ++verifier_index == verifier_fail_at ? NULL : calloc(count, size);
}

static void check_verifier_allocations(void)
{
    const double A[] = {1.0, 1.0}, b[] = {1.0, 2.0}, x[] = {1.5};
    BSCertificateResultV1 result;
    bs_init_certificate_result(&result);
    fail_at = verifier_fail_at = verifier_index = 0;
    REQUIRE(bs_certify_candidate(A,b,x,2,1,&result) == BS_CERTIFY_OK);
    REQUIRE(result.nearby_status_mask == 7);
    int count = verifier_index;
    REQUIRE(count >= 8);
    for (int i = 1; i <= count; ++i) {
        verifier_index = 0;
        verifier_fail_at = i;
        REQUIRE(bs_certify_candidate(A,b,x,2,1,&result) == BS_CERTIFY_ALLOCATION_FAILURE);
        REQUIRE(verifier_index >= i);
        REQUIRE(result.nearby_status_mask == 0);
        REQUIRE(isinf(result.eta_unique) && isinf(result.eta_infinite) &&
                isinf(result.eta_inconsistent));
        verifier_index = verifier_fail_at = 0;
        REQUIRE(bs_certify_candidate(A,b,x,2,1,&result) == BS_CERTIFY_OK);
        REQUIRE(result.nearby_status_mask == 7);
    }
    REQUIRE(setenv("ABS_CERT_UNIQUE_THREADS", "2", 1) == 0);
    fail_worker = 1;
    REQUIRE(bs_certify_candidate(A,b,x,2,1,&result) == BS_CERTIFY_ALLOCATION_FAILURE);
    REQUIRE(result.nearby_status_mask == 0);
    fail_worker = 0;
    REQUIRE(setenv("ABS_CERT_UNIQUE_THREADS", "1", 1) == 0);
    REQUIRE(bs_certify_candidate(A,b,x,2,1,&result) == BS_CERTIFY_OK);
    REQUIRE(result.nearby_status_mask == 7);
    printf("verifier allocation sweep: PASS allocations=%d\n", count);
}

static void check_zero_data(void)
{
    const double zero[256] = {0};
    BSInconsistentWitness w = {0};
    allocation_index = 0;
    REQUIRE(bs_generate_inconsistent_witness(zero,zero,256,1,&w) == 6);
    REQUIRE(!w.y && allocation_index == 0);
    BSCertificateResultV1 result;
    bs_init_certificate_result(&result);
    REQUIRE(bs_certify_candidate(zero,zero,zero,256,1,&result) == BS_CERTIFY_OK);
    REQUIRE(result.eta_infinite == 0 && isinf(result.eta_inconsistent));
}

int main(void)
{
    /* The deterministic allocation index belongs to a serial test. */
    REQUIRE(setenv("ABS_CERT_UNIQUE_THREADS", "1", 1) == 0);
    BSCertificateResultV1 result;
    allocation_index = 0; fail_at = 0;
    REQUIRE(run(&result) == BS_CERTIFY_OK);
    REQUIRE(saw_qrcp_reject && saw_dgesdd_attempt && saw_dgesdd_verify);
    int total_allocations = allocation_index;
    REQUIRE(total_allocations > 6);

    for (int failure = 1; failure <= total_allocations; ++failure) {
        allocation_index = 0;
        fail_at = failure;
        failure_observed = 0;
        REQUIRE(run(&result) == BS_CERTIFY_ALLOCATION_FAILURE);
        REQUIRE(failure_observed);
        REQUIRE(result.nearby_status_mask == 0);
        REQUIRE(isinf(result.eta_unique));
        REQUIRE(isinf(result.eta_infinite));
        REQUIRE(isinf(result.eta_inconsistent));
        REQUIRE(result.exact_source_status == BS_EXACT_SOURCE_UNKNOWN);
        REQUIRE(result.exact_source_verification == BS_EXACT_VERIFY_NOT_VERIFIED);
    }
    printf("candidate certification allocation sweep: PASS allocations=%d\n",
           total_allocations);
    check_verifier_allocations();
    check_zero_data();
    return 0;
}
