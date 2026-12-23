#define _POSIX_C_SOURCE 200809L
#include <affine_bundle/candidate_check.h>
#include <affine_bundle/status_certificate.h>
#include <affine_bundle/router.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef unsigned long long Tick;
Tick times[5];
Tick tick(void)
{
    struct timespec t;
    assert(clock_gettime(CLOCK_MONOTONIC, &t) == 0);
    return 1000000000ULL*t.tv_sec + t.tv_nsec;
}
static double A[512*512], b[512], x[512], zero[512], one[512];
static int index_set[512];
static BSOperationalPolicyV1 policy;

static BSCandidateCheckResultV1 checked(int n, const double *v)
{
    BSCandidateCheckResultV1 c;
    bs_init_candidate_check_result(&c);
    assert(abs_check_candidate(A,b,v,n,n,&policy,&c)==0);
    return c;
}
#ifdef STAGED
#include "reuse.inc"
#endif
static void run(int n)
{
    for (int i=0;i<n;i++) {
        index_set[i]=i;
        one[i]=1;
        b[i]=1+(n-1-i)/1024.;
        for (int j=0;j<n;j++) A[i*n+j]=i==j ? 1 : (j>i ? 1./1024 : 0);
    }
    BSUniqueWitness w={n,n,index_set,one,index_set,A,one};
    double radius;
    index_set[1]=0;
    assert(bs_verify_unique(A,b,n,n,&w,&radius)!=0);
    index_set[1]=1;
    assert(checked(n,zero).verdict==BS_CANDIDATE_NOT_ESTABLISHED);
    assert(checked(n,one).verdict==BS_CANDIDATE_WITHIN_QUALITY_BOUND);
    for (int i=-1;i<9;i++) {
        memset(times,0,sizeof times);
        Tick start=tick();
        int rc=bs_verify_unique(A,b,n,n,&w,&radius);
        Tick elapsed=tick()-start;
        assert(!rc && radius==0);
        printf("unique,%d,%d,%llu,%llu,%llu,%llu,%llu,0\n",n,i,elapsed,
               times[0],times[1],times[2],times[3]);
    }
#ifdef PROFILE
    for (int i=-1;i<9;i++) {
        times[4]=0;
        Tick start=tick();
        BSCandidateCheckResultV1 c=checked(n,one);
        Tick elapsed=tick()-start;
        assert(c.verdict==BS_CANDIDATE_WITHIN_QUALITY_BOUND);
        printf("check,%d,%d,%llu,0,0,0,0,%llu\n",n,i,elapsed,times[4]);
    }
#endif
#ifdef STAGED
    staged(n);
#endif
}
int main(void)
{
    bs_default_operational_policy(&policy);
    puts("path,n,trial,total_ns,passes_ns,finite_ns,round_ns,alloc_ns,norm_ns");
    run(64); run(257); run(512);
}
