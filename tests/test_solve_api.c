#include <affine_bundle/solve.h>
#include "test_require.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static const double A[] = {1.0, 0.0, 0.0, 1.0};
static const double b[] = {1.0, 2.0};

static int solve(const double *matrix, const double *rhs, int m, int n,
                 const BSOperationalPolicyV1 *policy, double *x,
                 BSSolveResultV1 *result)
{
    return bsolve(matrix, rhs, m, n, policy, x, result);
}

static int solve_ex(const double *matrix, const double *rhs, int m, int n,
                    const BSSolveOptionsV1 *options,
                    const BSOperationalPolicyV1 *policy, double *x,
                    BSSolveResultV1 *result)
{
    return bsolve_ex(matrix, rhs, m, n, options, policy, x, result);
}

static int rank_evidence(const BSOperationalPolicyV1 *policy)
{
    enum { n = 48 };
    double identity[n*n] = {0}, ones[n], x[n];
    for (int i = 0; i < n; ++i) {
        identity[i*n+i] = 1;
        ones[i] = 1;
    }
    BSSolveResultV1 r;
    bs_init_solve_result(&r);
    if (solve(identity, ones, n, n, policy, x, &r) != BS_SOLVE_OK) return 1;
    const unsigned long long *counts = r.formation_guard_counters;
    if (r.operational_status != ABS_STATUS_UNIQUE ||
        r.operational_certainty != ABS_CERTAINTY_DETERMINISTIC ||
        r.router_meta[ABS_OUT_RANK] != n || r.router_meta[ABS_OUT_FALLBACK] != 0 ||
        r.router_meta[ABS_OUT_RANK_LO] != n || r.router_meta[ABS_OUT_RANK_HI] != n ||
        counts[0] || counts[1] || counts[2]) {
        fprintf(stderr, "unexpected rank evidence on direct LU exit\n");
        return 1;
    }

    /* Exact rank two, but the second direction is below the policy band.
       Seed 11 sends the last two rows to one bucket with opposite signs.
       Normalizing the tiny difference makes the core propose rank two. */
    const double rows[] = {1,0, 1,0, 1,0, 1,0x1p-50};
    BSSolveOptionsV1 options;
    bs_default_solve_options(&options);
    options.seed = 11;
    bs_init_solve_result(&r);
    if (solve_ex(rows, ones, 4, 2, &options, policy, x, &r) != BS_SOLVE_OK) return 1;
    if (r.core_qr_rank != 2 || counts[0] != 1 || counts[1] != 1 || counts[2] != 0 ||
        r.operational_status != ABS_STATUS_INFINITE ||
        r.operational_certainty != ABS_CERTAINTY_DETERMINISTIC ||
        r.router_meta[ABS_OUT_FALLBACK] != 1 || r.router_meta[ABS_OUT_RANK] != 1 ||
        r.router_meta[ABS_OUT_RANK_LO] != 1 || r.router_meta[ABS_OUT_RANK_HI] != 1) {
        fprintf(stderr, "core rank %d, counters %llu/%llu/%llu, interval [%g,%g]\n",
                r.core_qr_rank, counts[0], counts[1], counts[2],
                r.router_meta[ABS_OUT_RANK_LO], r.router_meta[ABS_OUT_RANK_HI]);
        return 1;
    }
    puts("direct LU [48,48] and rejected compressed promotion [1,1]: PASS");
    return 0;
}

int main(void)
{
    BSOperationalPolicyV1 policy;
    bs_default_operational_policy(&policy);
    if (rank_evidence(&policy)) return 1;
    BSSolveResultV1 result;
    bs_init_solve_result(&result);
    REQUIRE(result.struct_size == sizeof(result));
    REQUIRE(result.operational_status == ABS_STATUS_FAIL);
    REQUIRE(result.exact_source_status == BS_EXACT_SOURCE_UNKNOWN);
    REQUIRE(result.exact_source_verification == BS_EXACT_VERIFY_NOT_VERIFIED);

    double x[2] = {NAN, NAN};
    REQUIRE(solve(A, b, 2, 2, &policy, x, &result) == BS_SOLVE_OK);
    REQUIRE(result.operational_status == ABS_STATUS_UNIQUE);
    REQUIRE(result.operational_certainty == ABS_CERTAINTY_DETERMINISTIC);
    REQUIRE(fabs(x[0] - 1.0) <= 1e-14);
    REQUIRE(fabs(x[1] - 2.0) <= 1e-14);

    double aliased_A[] = {1.0, 0.0, 0.0, 1.0};
    bs_init_solve_result(&result);
    REQUIRE(solve(aliased_A, b, 2, 2, &policy, aliased_A, &result) == BS_SOLVE_OK);
    REQUIRE(fabs(aliased_A[0] - 1.0) <= 1e-14);
    REQUIRE(fabs(aliased_A[1] - 2.0) <= 1e-14);

    double aliased_b[] = {1.0, 2.0};
    bs_init_solve_result(&result);
    REQUIRE(solve(A, aliased_b, 2, 2, &policy, aliased_b, &result) == BS_SOLVE_OK);
    REQUIRE(fabs(aliased_b[0] - 1.0) <= 1e-14);
    REQUIRE(fabs(aliased_b[1] - 2.0) <= 1e-14);

    BSSolveOptionsV1 options;
    bs_default_solve_options(&options);
    REQUIRE(options.struct_size == sizeof(options));
    REQUIRE(options.sketch_width == 1);
    REQUIRE(options.verification_passes == 2);
    REQUIRE(options.acceptance_scale == 2);
    REQUIRE(options.seed == 17ULL);

    double default_x[2] = {NAN, NAN};
    BSSolveResultV1 default_result;
    bs_init_solve_result(&default_result);
    REQUIRE(solve_ex(A, b, 2, 2, &options, &policy, default_x,
                    &default_result) == BS_SOLVE_OK);
    REQUIRE(memcmp(x, default_x, sizeof(x)) == 0);
    REQUIRE(default_result.operational_status == result.operational_status);
    REQUIRE(default_result.operational_certainty == result.operational_certainty);
    for (int i = 0; i < ABS_OUT_LEN; ++i) {
        if (i == ABS_OUT_SECONDS) continue;
        REQUIRE(default_result.router_meta[i] == result.router_meta[i] ||
               (isnan(default_result.router_meta[i]) &&
                isnan(result.router_meta[i])));
    }

    struct {
        BSSolveOptionsV1 value;
        unsigned char tail[24];
    } future_options;
    memset(&future_options, 0x5a, sizeof(future_options));
    bs_default_solve_options(&future_options.value);
    future_options.value.struct_size = sizeof(future_options);
    bs_init_solve_result(&default_result);
    REQUIRE(solve_ex(A, b, 2, 2, &future_options.value, &policy, default_x,
                    &default_result) == BS_SOLVE_OK);
    for (size_t i = 0; i < sizeof(future_options.tail); ++i)
        REQUIRE(future_options.tail[i] == 0x5a);

    BSSolveOptionsV1 bad_options;
    bs_default_solve_options(&bad_options);
    bad_options.struct_size = sizeof(size_t);
    REQUIRE(solve_ex(A, b, 2, 2, &bad_options, &policy, default_x,
                    &default_result) == BS_SOLVE_INVALID_ARGUMENT);
    REQUIRE(solve_ex(A, b, 2, 2, NULL, &policy, default_x,
                    &default_result) == BS_SOLVE_INVALID_ARGUMENT);
    bs_default_solve_options(&bad_options);
    bad_options.sketch_width = 0;
    REQUIRE(solve_ex(A, b, 2, 2, &bad_options, &policy, default_x,
                    &default_result) == BS_SOLVE_INVALID_ARGUMENT);
    bs_default_solve_options(&bad_options);
    bad_options.verification_passes = 0;
    REQUIRE(solve_ex(A, b, 2, 2, &bad_options, &policy, default_x,
                    &default_result) == BS_SOLVE_INVALID_ARGUMENT);
    bs_default_solve_options(&bad_options);
    bad_options.acceptance_scale = 0;
    REQUIRE(solve_ex(A, b, 2, 2, &bad_options, &policy, default_x,
                    &default_result) == BS_SOLVE_INVALID_ARGUMENT);

    /* Preserve the aliasing contract of bsolve_router_policy_api. */
    bs_init_solve_result(&result);
    result.policy_used = policy;
    REQUIRE(solve(A, b, 2, 2, &result.policy_used, x, &result) == BS_SOLVE_OK);
    REQUIRE(result.policy_used.quality_threshold == policy.quality_threshold);

    BSOperationalResultV1 legacy;
    bs_init_operational_result(&legacy);
    REQUIRE(bsolve_router_policy_api(A, b, NULL, 2, 2, 1, 2, 2, 17, 0,
                                    &policy, &legacy) == BS_POLICY_OK);
    REQUIRE(result.operational_status == legacy.operational_status);
    REQUIRE(result.operational_certainty == legacy.operational_certainty);
    for (int i = 0; i < ABS_OUT_LEN; ++i) {
        if (i == ABS_OUT_SECONDS) continue;
        REQUIRE(result.router_meta[i] == legacy.router_meta[i] ||
               (isnan(result.router_meta[i]) && isnan(legacy.router_meta[i])));
    }

    const double rank_deficient[] = {1.0, 0.0, 2.0, 0.0};
    const double rank_deficient_b[] = {3.0, 6.0};
    x[0] = x[1] = NAN;
    bs_init_solve_result(&result);
    REQUIRE(solve(rank_deficient, rank_deficient_b, 2, 2, &policy, x, &result) ==
           BS_SOLVE_OK);
    REQUIRE(result.operational_status == ABS_STATUS_INFINITE);
    REQUIRE(fabs(x[0] - 3.0) <= 1e-12);
    REQUIRE(fabs(x[1]) <= 1e-12);

    struct {
        BSSolveResultV1 value;
        unsigned char tail[24];
    } future;
    memset(&future, 0x3c, sizeof(future));
    bs_init_solve_result(&future.value);
    future.value.struct_size = sizeof(future);
    REQUIRE(solve(A, b, 2, 2, &policy, x, &future.value) == BS_SOLVE_OK);
    REQUIRE(future.value.struct_size == sizeof(future));
    for (size_t i = 0; i < sizeof(future.tail); ++i) REQUIRE(future.tail[i] == 0x3c);

    BSSolveResultV1 undersized;
    memset(&undersized, 0xa5, sizeof(undersized));
    undersized.struct_size = sizeof(size_t);
    REQUIRE(solve(A, b, 2, 2, &policy, x, &undersized) ==
           BS_SOLVE_INVALID_ARGUMENT);
    REQUIRE(undersized.struct_size == sizeof(size_t));
    const unsigned char *bytes = (const unsigned char *)&undersized;
    for (size_t i = sizeof(size_t); i < sizeof(undersized); ++i)
        REQUIRE(bytes[i] == 0xa5);

    bs_init_solve_result(&result);
    REQUIRE(solve(NULL, b, 2, 2, &policy, x, &result) == BS_SOLVE_INVALID_ARGUMENT);
    REQUIRE(result.operational_status == ABS_STATUS_FAIL);
    REQUIRE(solve(A, NULL, 2, 2, &policy, x, &result) == BS_SOLVE_INVALID_ARGUMENT);
    REQUIRE(solve(A, b, 2, 2, &policy, NULL, &result) == BS_SOLVE_INVALID_ARGUMENT);
    REQUIRE(solve(A, b, 0, 2, &policy, x, &result) == BS_SOLVE_INVALID_ARGUMENT);
    REQUIRE(solve(A, b, 2, 0, &policy, x, &result) == BS_SOLVE_INVALID_ARGUMENT);
    REQUIRE(solve(A, b, 2, 2, NULL, x, &result) == BS_SOLVE_INVALID_ARGUMENT);
    REQUIRE(solve(A, b, 2, 2, &policy, x, NULL) == BS_SOLVE_INVALID_ARGUMENT);

    double nonfinite_A[] = {NAN, 0.0, 0.0, 1.0};
    REQUIRE(solve(nonfinite_A, b, 2, 2, &policy, x, &result) ==
           BS_SOLVE_INVALID_ARGUMENT);
    REQUIRE(result.operational_status == ABS_STATUS_FAIL);

    bs_default_operational_policy(&policy);
    policy.dependence_threshold = policy.growth_threshold;
    x[0] = 7.0;
    x[1] = 8.0;
    REQUIRE(solve(A, b, 2, 2, &policy, x, &result) == BS_SOLVE_INVALID_ARGUMENT);
    REQUIRE(result.operational_status == ABS_STATUS_FAIL);
    REQUIRE(x[0] == 7.0 && x[1] == 8.0);

    puts("standalone solve contract: PASS");
    return 0;
}
