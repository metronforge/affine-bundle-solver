#include <affine_bundle/candidate_check.h>
#include <affine_bundle/certified_api.h>
#include <affine_bundle/operational_policy.h>
#include <affine_bundle/router.h>
#include <affine_bundle/solve.h>
#include "test_require.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(BSSolveResultV1) == sizeof(BSOperationalResultV1),
               "solve result must remain the operational-result ABI");
_Static_assert(offsetof(BSSolveOptionsV1, struct_size) == 0,
               "solve options version field must be first");
_Static_assert(offsetof(BSSolveOptionsV1, sketch_width) == sizeof(size_t),
               "solve option field order changed");
_Static_assert(offsetof(BSSolveOptionsV1, verification_passes) ==
                   sizeof(size_t) + sizeof(int),
               "solve option field order changed");
_Static_assert(offsetof(BSSolveOptionsV1, acceptance_scale) ==
                   sizeof(size_t) + 2 * sizeof(int),
               "solve option field order changed");
_Static_assert(offsetof(BSCandidateCheckResultV1, struct_size) == 0,
               "candidate result version field must be first");
_Static_assert(offsetof(BSCertificateResultV1, struct_size) == 0,
               "certificate result version field must be first");

int main(int argc, char **argv)
{
    BSOperationalPolicyV1 policy;
    BSOperationalResultV1 operational;
    BSSolveResultV1 solve;
    BSSolveOptionsV1 options;
    BSCandidateCheckResultV1 candidate;
    BSCertificateResultV1 certificate;
    BSCombinedSemanticResultV1 combined;

    bs_default_operational_policy(&policy);
    REQUIRE(policy.struct_size == sizeof(policy));
    REQUIRE(policy.dependence_threshold == 1e-13);
    REQUIRE(policy.growth_threshold == 1e-9);
    REQUIRE(policy.compatibility_tolerance == 2e-10);
    REQUIRE(policy.quality_threshold == 1e-14);

    bs_init_operational_result(&operational);
    bs_default_solve_options(&options);
    bs_init_solve_result(&solve);
    bs_init_candidate_check_result(&candidate);
    bs_init_certificate_result(&certificate);
    bs_init_combined_semantic_result(&combined);
    REQUIRE(operational.struct_size == sizeof(operational));
    REQUIRE(options.struct_size == sizeof(options));
    REQUIRE(options.sketch_width == 1);
    REQUIRE(options.verification_passes == 2);
    REQUIRE(options.acceptance_scale == 2);
    if (argc == 2 && strcmp(argv[1], "--negative-control") == 0)
        options.seed = 0;
    REQUIRE(options.seed == 17ULL);
    REQUIRE(solve.struct_size == sizeof(solve));
    REQUIRE(candidate.struct_size == sizeof(candidate));
    REQUIRE(certificate.struct_size == sizeof(certificate));
    REQUIRE(combined.struct_size == sizeof(combined));

    /* Use real calls so optimized builds must resolve every public symbol. */
    const double A[] = {1.0}, b[] = {2.0};
    double x[1] = {0.0};
    REQUIRE(bsolve_router_policy_api(A,b,NULL,1,1,1,2,2,17,0,&policy,
                                     &operational) == BS_POLICY_OK);
    REQUIRE(bsolve_certified_policy_api(A,b,NULL,1,1,1,2,2,17,0,&policy,
                                        &combined) == BS_POLICY_OK);
    REQUIRE(bsolve(A,b,1,1,&policy,x,&solve) == BS_SOLVE_OK);
    REQUIRE(x[0] == b[0]);
    REQUIRE(bsolve_ex(A,b,1,1,&options,&policy,x,&solve) == BS_SOLVE_OK);
    REQUIRE(abs_check_candidate(A,b,x,1,1,&policy,&candidate) == BS_CANDIDATE_CHECK_OK);
    REQUIRE(candidate.verdict == BS_CANDIDATE_WITHIN_QUALITY_BOUND);
    REQUIRE(bs_certify_candidate(A,b,x,1,1,&certificate) == BS_CERTIFY_OK);
    REQUIRE(certificate.nearby_status_mask != 0);
    puts("split API ABI and symbols: PASS");
    return 0;
}
