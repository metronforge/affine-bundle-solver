/* Experimental context, private to this serial benchmark. The generated
   file contains a private copy of candidate_check.c with one substituted
   norm read and a renamed check entry. Never linked into the library. */
static double *norms;
#include "cached.inc"

static double *snapshot(int n)
{
    double *s=malloc((size_t)(n*n+2*n)*sizeof(double));
    assert(s);
    memcpy(s,A,n*n*sizeof(double));
    memcpy(s+n*n,b,n*sizeof(double));
    norms=s+n*n+n;
    fenv_t env;
    assert(fegetenv(&env)==0);
    for (int i=0;i<n;i++)
        norms[i]=norm_directed(s+i*n,n,FE_DOWNWARD);
    assert(fesetenv(&env)==0);
    return s;
}

static BSCandidateCheckResultV1 reuse(double *s, int n, const double *v)
{
    BSCandidateCheckResultV1 c;
    bs_init_candidate_check_result(&c);
    assert(cached_check(s,s+n*n,v,n,n,&policy,&c)==0);
    return c;
}

static void identical(BSCandidateCheckResultV1 a, BSCandidateCheckResultV1 b0)
{
    assert(a.verdict==b0.verdict);
    assert(memcmp(&a.max_abs_residual_up,&b0.max_abs_residual_up,sizeof(double))==0);
    assert(memcmp(&a.mixed_backward_error_up,&b0.mixed_backward_error_up,sizeof(double))==0);
}

static void solve(int n)
{
    double out[ABS_OUT_LEN];
    assert(bsolve_router_candidate_api(A,b,NULL,n,n,17,out,x,n)==ABS_BATCH_CANDIDATE);
    assert(out[ABS_OUT_STATUS]==ABS_STATUS_UNIQUE);
}

static void staged(int n)
{
    solve(n);
    double *copy=snapshot(n);
    BSCandidateCheckResultV1 good=checked(n,x), bad=checked(n,zero);
    assert(good.verdict==BS_CANDIDATE_WITHIN_QUALITY_BOUND);
    identical(good,reuse(copy,n,x));
    identical(bad,reuse(copy,n,zero));
    double first=b[0];
    b[0]=0;
    A[0]=2;
    identical(good,reuse(copy,n,x));
    assert(checked(n,x).verdict==BS_CANDIDATE_NOT_ESTABLISHED);
    b[0]=first;
    A[0]=1;
    free(copy);
    norms=NULL;
    for (int count=1;count<=8;count*=8) {
        for (int trial=-1;trial<9;trial++) {
            for (int k=0;k<2;k++) {
                int cache=k^(trial>0 && trial%2);
                Tick start=tick();
                solve(n);
                double *s=cache?snapshot(n):NULL;
                BSCandidateCheckResultV1 c;
                for (int j=0;j<count;j++) {
                    c=cache?reuse(s,n,x):checked(n,x);
                    assert(c.verdict==BS_CANDIDATE_WITHIN_QUALITY_BOUND);
                }
                if (cache) { free(s); norms=NULL; }
                Tick elapsed=tick()-start;
                identical(good,c);
                printf("%s%d,%d,%d,%llu,0,0,0,0,0\n",cache?"snapshot":"base",
                       count,n,trial,elapsed);
                fflush(stdout);
            }
        }
    }
}
