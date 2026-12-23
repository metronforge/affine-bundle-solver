/* Recompile the same router source with a test-only hook, not installed. */
#include <affine_bundle/certified_api.h>
#include <affine_bundle/candidate_check.h>
#include "router_diag_snapshot.h"
#include <stdio.h>
#include <math.h>

static _Thread_local unsigned long long executions;
static _Thread_local unsigned long long reconstructions;
static int force_failure;
int abs_test_router_execution_hook(void) { ++executions; return force_failure; }
void abs_test_candidate_reconstruction_hook(void) { ++reconstructions; }
void abs_test_grey_capacity_fixture(ABSRouterSnapshot *snapshot);

int main(void)
{
    const double A[]={1,0,0,1}, b[]={2,3};
    BSCertifiedResult old;
    BSCombinedCertifiedResult combined;
    ABSRouterSnapshot fixture;
    if (bsolve_certified_diag_api(A,b,NULL,2,2,1,2,2,3,0,&combined) ||
        executions != 1) {
        fprintf(stderr,"combined call performed %llu router executions\n",executions);
        return 1;
    }
    if (bsolve_certified_api(A,b,NULL,2,2,1,2,2,3,0,&old) || executions != 2) {
        fputs("legacy router execution count changed\n",stderr);
        return 1;
    }
    {
        const double x[]={2,3};
        BSOperationalPolicyV1 policy;
        BSCandidateCheckResultV1 checked;
        BSCertificateResultV1 certificate;
        unsigned long long router_before=executions,reconstruct_before=reconstructions;
        bs_default_operational_policy(&policy);
        bs_init_candidate_check_result(&checked);
        bs_init_certificate_result(&certificate);
        if(abs_check_candidate(A,b,x,2,2,&policy,&checked) ||
           bs_certify_candidate(A,b,x,2,2,&certificate) ||
           executions!=router_before || reconstructions!=reconstruct_before){
            fprintf(stderr,"deferred path routed/resolved: router=%llu/%llu reconstruct=%llu/%llu\n",
                    router_before,executions,reconstruct_before,reconstructions);
            return 1;
        }
    }
    if (!bsolve_certified_diag_api(NULL,b,NULL,2,2,1,2,2,3,0,&combined) ||
        executions != 2) {
        fputs("invalid call executed router\n",stderr);
        return 1;
    }
    force_failure=1;
    if (bsolve_certified_diag_api(A,b,NULL,2,2,1,2,2,3,0,&combined) != 2 ||
        executions != 3 ||
        combined.router_meta[ABS_OUT_STATUS] != ABS_STATUS_FAIL ||
        combined.certified.fast_status != ABS_STATUS_FAIL ||
        combined.grey_distinct_count != 0 || combined.grey_total_events != 0 ||
        combined.core_rank_interval[0] != -1 || combined.core_rank_interval[1] != -1 ||
        combined.core_qr_rank != -1 ||
        combined.formation_guard_counters[0] != 0 ||
        combined.formation_guard_counters[1] != 0 ||
        combined.formation_guard_counters[2] != 0 ||
        !(combined.certified.accepted_status_mask & 1)) {
        fputs("router failure did not return initialized diagnostic result\n",stderr);
        return 1;
    }
    double meta[ABS_OUT_LEN], routed[2] = {42,42};
    unsigned long long before = reconstructions;
    if (bsolve_router_candidate_api(A,b,NULL,2,2,3,meta,routed,2) != ABS_BATCH_NO_CANDIDATE ||
        executions != 4 || meta[ABS_OUT_STATUS] != ABS_STATUS_FAIL ||
        !isnan(routed[0]) || !isnan(routed[1])) return 1;
    force_failure=0;
    if (bsolve_router_candidate_api(A,b,NULL,2,2,3,meta,routed,2) != ABS_BATCH_CANDIDATE ||
        executions != 5 || reconstructions != before || routed[0] != 2 || routed[1] != 3)
        return 1;
    abs_test_grey_capacity_fixture(&fixture);
    if (fixture.grey_distinct_count != ABS_ROUTER_SNAPSHOT_GREY_CAP ||
        fixture.grey_total_events != 72 || fixture.grey_rows[0] != 7 ||
        fixture.grey_rows[1] != 0 || fixture.grey_rows[63] != 63) {
        fprintf(stderr,"grey capacity fixture failed: distinct=%d total=%d last=%d\n",
                fixture.grey_distinct_count,fixture.grey_total_events,fixture.grey_rows[63]);
        return 1;
    }
    puts("one router execution, deferred no-resolve, and grey capacity: PASS");
    return 0;
}
