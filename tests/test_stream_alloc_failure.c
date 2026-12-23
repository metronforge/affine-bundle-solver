/* Exercise the same production growth/retry path without Linux RLIMIT_AS.
 * Only this translation unit intercepts allocations; installed code is unchanged. */
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdio.h>
#include <affine_bundle/stream.h>
static int fail_growth;
static int intercepted;
static void *test_realloc(void *p, size_t n) {
    if (fail_growth) { ++intercepted; return NULL; }
    return realloc(p, n);
}
static int allocation_index, fail_at;
static void *test_malloc(size_t n) {
    return ++allocation_index == fail_at ? NULL : malloc(n);
}
static void *test_calloc(size_t count, size_t n) {
    return ++allocation_index == fail_at ? NULL : calloc(count, n);
}
#define malloc test_malloc
#define calloc test_calloc
#define realloc test_realloc
#include "../src/bsolver.c"
#undef realloc
#undef malloc
#undef calloc
#include "test_require.h"

static int check_arbitration(int failure) {
    const double A[] = {1,0, 1,0, 0,1}, b[] = {1,2,3};
    double out[ABS_OUT_LEN];
    fail_at = failure;
    allocation_index = 0;
    bsolve_router_meta_api(A,b,NULL,3,2,1,2,2,17,0,out);
    if (out[ABS_OUT_STATUS] == ABS_STATUS_FAIL) {
        REQUIRE(failure != 0);
        REQUIRE(out[ABS_OUT_CERTAINTY] == ABS_CERTAINTY_NONE);
        return 1;
    }
    /* Some optional allocations can be recovered. A point answer must
       cover the third row even when the prefix already contradicts. */
    REQUIRE(out[ABS_OUT_STATUS] == ABS_STATUS_INCONSISTENT);
    REQUIRE(out[ABS_OUT_RANK_LO] == 2 && out[ABS_OUT_RANK_HI] == 2);
    return 0;
}

static void arbitration_sweep(void) {
    check_arbitration(0);
    int count = allocation_index, refusals = 0;
    for (int i = 1; i <= count; ++i) {
        refusals += check_arbitration(i);
        REQUIRE(allocation_index >= i);
        check_arbitration(0);
    }
    REQUIRE(refusals > 0);
    printf("router allocation sweep: PASS allocations=%d refusals=%d\n", count, refusals);
}

int main(void) {
    arbitration_sweep();
    const double row[4] = {1, 0, 0, 0};
    ABSStream *s = abs_stream_create(4);
    long long seen = -1, deferred = -1;
    double status[ABS_OUT_LEN];
    if (!s) return 1;
    fail_growth = 1;
    int rc = abs_stream_insert(s, row, 1.0);
    abs_stream_counts(s, &seen, &deferred);
    abs_stream_status(s, status);
    int failed = rc != ABS_INSERT_ENOMEM || !intercepted || seen != 0 ||
                 deferred != 0 || status[2] != 0;
    fail_growth = 0;
    rc = abs_stream_insert(s, row, 1.0);
    abs_stream_counts(s, &seen, &deferred);
    abs_stream_status(s, status);
    failed |= rc != ABS_INSERT_GROW || seen != 1 || deferred != 0 || status[2] != 1;
    abs_stream_destroy(s);
    if (failed) fprintf(stderr, "stream allocation failure/retry contract failed\n");
    else puts("stream allocation failure/retry: PASS");
    return failed;
}
