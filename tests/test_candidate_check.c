#include <affine_bundle/candidate_check.h>
#include <affine_bundle/solve.h>
#include "test_require.h"
#include <fenv.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static const double identity[] = {1.0, 0.0, 0.0, 1.0};
static const double rhs[] = {1.0, 2.0};

static int check(const double *A, const double *b, const double *x, int m, int n,
                 const BSOperationalPolicyV1 *policy,
                 BSCandidateCheckResultV1 *result)
{
    return abs_check_candidate(A, b, x, m, n, policy, result);
}

/* DGELSY may drop the small direction even when the normalized router
   retains it. Evaluate the actual returned vector on the two original rows. */
static int check_solve_output(void)
{
    BSOperationalPolicyV1 policy;
    bs_default_operational_policy(&policy);
    const double A[] = {1, 0, 0, 0x1p-50}, b[] = {1, 0x1p-50};
    double x[2];
    BSSolveResultV1 route;
    BSCandidateCheckResultV1 result;
    bs_init_solve_result(&route);
    bs_init_candidate_check_result(&result);
    if (bsolve(A,b,2,2,&policy,x,&route) != BS_SOLVE_OK ||
        route.operational_status != ABS_STATUS_UNIQUE ||
        route.operational_certainty != ABS_CERTAINTY_DETERMINISTIC ||
        route.router_meta[ABS_OUT_RANK_LO] != 2 || route.router_meta[ABS_OUT_RANK_HI] != 2 ||
        !(route.router_meta[ABS_OUT_BERR] >= 0 &&
          route.router_meta[ABS_OUT_BERR] <= policy.quality_threshold)) return 1;
    if (check(A,b,x,2,2,&policy,&result) != BS_CANDIDATE_CHECK_OK) return 1;
    /* The positive diagonal factors cancel from each row quotient. */
    long double exact = fmaxl(fabsl(x[0]-1.L), fabsl(x[1]-1.L)) /
                        (1.L + hypotl(x[0], x[1]));
    double up = result.mixed_backward_error_up;
    printf("route=%g output=(%g,%g) independent=%Lg upper=%g\n",
           route.router_meta[ABS_OUT_BERR],x[0],x[1],exact,up);
    if (!isfinite(up) || !isfinite(exact) || up < exact ||
        up - exact > 8e-15L ||
        result.verdict != (up <= policy.quality_threshold ?
            BS_CANDIDATE_WITHIN_QUALITY_BOUND : BS_CANDIDATE_NOT_ESTABLISHED)) return 1;
    const double zero[] = {0, 0};
    if (check(A,zero,zero,2,2,&policy,&result) != BS_CANDIDATE_CHECK_OK ||
        result.mixed_backward_error_up != 0 || result.max_abs_residual_up != 0 ||
        result.verdict != BS_CANDIDATE_WITHIN_QUALITY_BOUND) return 1;
    return 0;
}

int main(void)
{
    if (check_solve_output()) return 1;
    BSOperationalPolicyV1 policy;
    bs_default_operational_policy(&policy);

    BSCandidateCheckResultV1 result;
    bs_init_candidate_check_result(&result);
    REQUIRE(result.struct_size == sizeof(result));
    REQUIRE(result.verdict == BS_CANDIDATE_BOUND_UNAVAILABLE);
    REQUIRE(isinf(result.max_abs_residual_up));
    REQUIRE(isinf(result.mixed_backward_error_up));

    const double exact[] = {1.0, 2.0};
    REQUIRE(fesetround(FE_DOWNWARD) == 0);
    REQUIRE(check(identity, rhs, exact, 2, 2, &policy, &result) ==
           BS_CANDIDATE_CHECK_OK);
    REQUIRE(fegetround() == FE_DOWNWARD);
    REQUIRE(fesetround(FE_TONEAREST) == 0);
    REQUIRE(result.verdict == BS_CANDIDATE_WITHIN_QUALITY_BOUND);
    REQUIRE(result.max_abs_residual_up >= 0.0);
    REQUIRE(result.max_abs_residual_up <= 8.0e-15);
    REQUIRE(result.mixed_backward_error_up >= 0.0);
    REQUIRE(result.mixed_backward_error_up <= policy.quality_threshold);
    REQUIRE(result.policy_used.quality_threshold == policy.quality_threshold);

    const double perturbed[] = {1.0, 2.001};
    REQUIRE(check(identity, rhs, perturbed, 2, 2, &policy, &result) ==
           BS_CANDIDATE_CHECK_OK);
    REQUIRE(result.verdict == BS_CANDIDATE_NOT_ESTABLISHED);
    REQUIRE(result.max_abs_residual_up >= 0.000999999999);
    REQUIRE(result.mixed_backward_error_up > policy.quality_threshold);

    const double zero[] = {0.0, 0.0};
    REQUIRE(check(identity, rhs, zero, 2, 2, &policy, &result) ==
           BS_CANDIDATE_CHECK_OK);
    REQUIRE(result.verdict == BS_CANDIDATE_NOT_ESTABLISHED);
    REQUIRE(result.max_abs_residual_up >= 2.0);

    const double exact_rect[] = {3.0, -1.0};
    const double rectangular[] = {1.0, 0.0, 0.0, 1.0, 1.0, 1.0};
    const double rectangular_rhs[] = {3.0, -1.0, 2.0};
    REQUIRE(check(rectangular, rectangular_rhs, exact_rect, 3, 2,
                 &policy, &result) == BS_CANDIDATE_CHECK_OK);
    REQUIRE(result.verdict == BS_CANDIDATE_WITHIN_QUALITY_BOUND);

    struct {
        BSCandidateCheckResultV1 value;
        unsigned char tail[24];
    } future;
    memset(&future, 0x5a, sizeof(future));
    bs_init_candidate_check_result(&future.value);
    future.value.struct_size = sizeof(future);
    REQUIRE(check(identity, rhs, exact, 2, 2, &policy, &future.value) ==
           BS_CANDIDATE_CHECK_OK);
    REQUIRE(future.value.struct_size == sizeof(future));
    for (size_t i = 0; i < sizeof(future.tail); ++i) REQUIRE(future.tail[i] == 0x5a);

    BSCandidateCheckResultV1 undersized;
    memset(&undersized, 0xa5, sizeof(undersized));
    undersized.struct_size = sizeof(size_t);
    REQUIRE(check(identity, rhs, exact, 2, 2, &policy, &undersized) ==
           BS_CANDIDATE_CHECK_INVALID_ARGUMENT);
    REQUIRE(undersized.struct_size == sizeof(size_t));
    const unsigned char *undersized_bytes = (const unsigned char *)&undersized;
    for (size_t i = sizeof(size_t); i < sizeof(undersized); ++i)
        REQUIRE(undersized_bytes[i] == 0xa5);

    double nonfinite[] = {NAN, 2.0};
    double nonfinite_A[] = {NAN, 0.0, 0.0, 1.0};
    double nonfinite_b[] = {1.0, INFINITY};
    bs_init_candidate_check_result(&result);
    REQUIRE(check(identity, rhs, nonfinite, 2, 2, &policy, &result) ==
           BS_CANDIDATE_CHECK_INVALID_ARGUMENT);
    REQUIRE(result.verdict == BS_CANDIDATE_BOUND_UNAVAILABLE);
    REQUIRE(isinf(result.max_abs_residual_up));
    REQUIRE(isinf(result.mixed_backward_error_up));

    REQUIRE(check(NULL, rhs, exact, 2, 2, &policy, &result) ==
           BS_CANDIDATE_CHECK_INVALID_ARGUMENT);
    REQUIRE(check(nonfinite_A, rhs, exact, 2, 2, &policy, &result) ==
           BS_CANDIDATE_CHECK_INVALID_ARGUMENT);
    REQUIRE(check(identity, nonfinite_b, exact, 2, 2, &policy, &result) ==
           BS_CANDIDATE_CHECK_INVALID_ARGUMENT);
    REQUIRE(check(identity, NULL, exact, 2, 2, &policy, &result) ==
           BS_CANDIDATE_CHECK_INVALID_ARGUMENT);
    REQUIRE(check(identity, rhs, NULL, 2, 2, &policy, &result) ==
           BS_CANDIDATE_CHECK_INVALID_ARGUMENT);
    REQUIRE(check(identity, rhs, exact, 0, 2, &policy, &result) ==
           BS_CANDIDATE_CHECK_INVALID_ARGUMENT);
    REQUIRE(check(identity, rhs, exact, 2, 0, &policy, &result) ==
           BS_CANDIDATE_CHECK_INVALID_ARGUMENT);
    REQUIRE(check(identity, rhs, exact, 2, 2, NULL, &result) ==
           BS_CANDIDATE_CHECK_INVALID_ARGUMENT);
    REQUIRE(check(identity, rhs, exact, 2, 2, &policy, NULL) ==
           BS_CANDIDATE_CHECK_INVALID_ARGUMENT);

    bs_default_operational_policy(&policy);
    policy.quality_threshold = 0.0;
    REQUIRE(check(identity, rhs, exact, 2, 2, &policy, &result) ==
           BS_CANDIDATE_CHECK_INVALID_ARGUMENT);
    REQUIRE(result.verdict == BS_CANDIDATE_BOUND_UNAVAILABLE);

    bs_default_operational_policy(&policy);
    for (int i = 0; i < 100; ++i) {
        bs_init_candidate_check_result(&result);
        REQUIRE(check(identity, rhs, exact, 2, 2, &policy, &result) ==
               BS_CANDIDATE_CHECK_OK);
        REQUIRE(result.verdict == BS_CANDIDATE_WITHIN_QUALITY_BOUND);
    }

    puts("candidate check contract: PASS");
    return 0;
}
