/*
 * certified_api.c -- Audit API: attempts all three typed proof objects independently of the router.
 *
 * Copyright 2026 Viktor Mikhalkin
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "affine_bundle/certified_api.h"
#include "affine_bundle/solve.h"
#include "router_diag_snapshot.h"
#include "strict_environment.h"
#include <math.h>
#include <float.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static _Thread_local int candidate_certification_active;
static _Thread_local int candidate_certification_allocation_failed;

static void *certificate_malloc(size_t size) {
#ifdef ABS_TEST_CERTIFICATE_ALLOC
    extern void *abs_test_certificate_malloc(size_t);
    void *pointer=abs_test_certificate_malloc(size);
#else
    void *pointer=malloc(size);
#endif
    if(!pointer&&candidate_certification_active)candidate_certification_allocation_failed=1;
    return pointer;
}

static void *certificate_calloc(size_t count,size_t size) {
#ifdef ABS_TEST_CERTIFICATE_ALLOC
    extern void *abs_test_certificate_calloc(size_t,size_t);
    void *pointer=abs_test_certificate_calloc(count,size);
#else
    void *pointer=calloc(count,size);
#endif
    if(!pointer&&candidate_certification_active)candidate_certification_allocation_failed=1;
    return pointer;
}

#define malloc certificate_malloc
#define calloc certificate_calloc

_Static_assert(BS_CERTIFIED_DIAG_GREY_CAP == ABS_ROUTER_SNAPSHOT_GREY_CAP,
               "public and private grey capacities must agree");

/* The fast library is deliberately outside the trusted certificate checker. */
extern void bsolve_router_meta_api(const double*,const double*,const double*,int,int,int,int,int,
                                   unsigned long long,int,double*);

#include "blas_symbols.h"
extern void dgelsy_(int*,int*,int*,double*,int*,double*,int*,int*,double*,int*,double*,int*,int*);
extern void dgeqp3_(int*,int*,double*,int*,int*,double*,double*,int*,int*);
extern void dgesvd_(char*,char*,int*,int*,double*,int*,double*,double*,int*,double*,int*,double*,int*,int*);
extern void dgesdd_(char*,int*,int*,double*,int*,double*,double*,int*,double*,int*,double*,int*,int*,int*);
extern void dgeqrf_(int*,int*,double*,int*,double*,double*,int*,int*);
extern void dormqr_(char*,char*,int*,int*,int*,double*,int*,double*,double*,int*,double*,int*,int*);

#ifdef ABS_TEST_INFINITE_FASTPATH_HOOK
extern void abs_test_infinite_fastpath_hook(int);
extern int abs_test_infinite_force_qrcp_reject(void);
#endif

static double row_norm(const double *a, int n) {
    long double s = 0.0L;
    for (int j = 0; j < n; ++j) { long double v = a[j]; s += v*v; }
    /* Apple ARM64 long double has binary64 range. Preserve the existing
       arithmetic whenever normal, but avoid square overflow or
       underflow on such platforms. Power-of-two scaling is exact and changes
       no rank or acceptance threshold. */
    /* Downward/toward-zero overflow saturates at LDBL_MAX instead of Inf. */
    if (!isfinite(s) || s == LDBL_MAX || s < LDBL_MIN) {
        long double largest = 0.0L;
        for (int j = 0; j < n; ++j) {
            long double v = fabsl((long double)a[j]);
            if (v > largest) largest = v;
        }
        if (largest > 0.0L && isfinite(largest)) {
            int exponent;
            (void)frexpl(largest, &exponent);
            s = 0.0L;
            for (int j = 0; j < n; ++j) {
                long double v = scalbnl((long double)a[j], -exponent);
                s += v*v;
            }
            return (double)scalbnl(sqrtl(s), exponent);
        }
    }
    return (double)sqrtl(s);
}

static int finite_array(const double *a, size_t n) {
    if (!a) return 0;
    for (size_t i = 0; i < n; ++i) if (!isfinite(a[i])) return 0;
    return 1;
}


/* Normalize each augmented source row [a_i,b_i] to unit 2-norm without
   ever forming that norm in binary64.  We retain d_i = mant_i * 2^exp_i
   so a left-null witness ybar for the normalized system can be mapped back
   as y_i proportional to ybar_i/d_i.  Independent row scalings therefore
   cancel in the witness construction itself rather than being left for the
   verifier to absorb. */
static int normalize_augmented_rows(const double *A,const double *b,int m,int n,
                                    double *An,double *bn,long double *dmant,int *dexp) {
    for(int i=0;i<m;i++){
        double mx=fabs(b[i]);
        for(int j=0;j<n;j++){double q=fabs(A[(size_t)i*n+j]);if(q>mx)mx=q;}
        if(mx==0.0){
            bn[i]=0.0;dmant[i]=0.0L;dexp[i]=0;
            for(int j=0;j<n;j++)An[(size_t)i*n+j]=0.0;
            continue;
        }
        int e=0;double mf=frexp(mx,&e); /* mx = mf * 2^e, exactly. */
        long double ss=0.0L;
        for(int j=0;j<n;j++){long double q=(long double)A[(size_t)i*n+j]/(long double)mx;ss+=q*q;}
        {long double q=(long double)b[i]/(long double)mx;ss+=q*q;}
        if(!(ss>0.0L)||!isfinite((double)fminl(ss,(long double)DBL_MAX)))return 1;
        long double qn=sqrtl(ss);
        dmant[i]=(long double)mf*qn;dexp[i]=e;
        for(int j=0;j<n;j++)An[(size_t)i*n+j]=(double)(((long double)A[(size_t)i*n+j]/(long double)mx)/qn);
        bn[i]=(double)(((long double)b[i]/(long double)mx)/qn);
    }
    return 0;
}

/* Map ybar through D^{-1} robustly.  A common power-of-two is removed before
   casting to binary64; the verifier is homogeneous in y, so this changes no
   certificate.  best_out is selected in normalized coordinates, where
   |ybar_i| is exactly the row-scaling-invariant pivot score |y_i| d_i. */
static int map_augmented_left_witness(const double *ybar,const long double *dmant,const int *dexp,
                                      int m,double *y,int *best_out) {
    int emax=INT32_MIN,best=-1;long double bestabs=-1.0L;
    for(int i=0;i<m;i++){
        if(dmant[i]==0.0L||ybar[i]==0.0)continue;
        long double c=(long double)ybar[i]/dmant[i],ac=fabsl(c);
        if(!(ac>0.0L))continue;
        int ce=0;frexpl(ac,&ce);int eraw=ce-dexp[i];if(eraw>emax)emax=eraw;
        long double ya=fabsl((long double)ybar[i]);if(ya>bestabs){bestabs=ya;best=i;}
    }
    if(emax==INT32_MIN||best<0)return 1;
    /* The verifier is homogeneous in y.  Do not waste exponent headroom by
       forcing ||y||=1: place the largest component high in the binary64
       range while reserving ~64 exponent bits plus a dimension guard for
       dot-product accumulation.  This lets inverse row scales spanning almost
       the full nonzero binary64 range coexist in one witness. */
    /* Choose the common homogeneous scale from the raw witness exponent.
       Mapping max(D^{-1}ybar) to `target` multiplies all products A_i*y_i
       and b_i*y_i by roughly 2^(target-emax).  Cap that common product scale
       near 2^500 while still using upper exponent headroom when inverse row
       scales require it. */
    int target=emax+500; if(target>1000)target=1000;
    int any=0;
    for(int i=0;i<m;i++){
        long double v=0.0L;
        if(dmant[i]!=0.0L&&ybar[i]!=0.0)
            v=scalbnl((long double)ybar[i]/dmant[i],-dexp[i]+target-emax);
        y[i]=(double)v;if(y[i]!=0.0)any=1;
    }
    if(!any)return 2;
    if(y[best]==0.0){
        best=-1;bestabs=-1.0L;
        for(int i=0;i<m;i++)if(y[i]!=0.0){long double ya=fabsl((long double)ybar[i]);if(ya>bestabs){bestabs=ya;best=i;}}
        if(best<0)return 3;
    }
    *best_out=best;return 0;
}

static int least_squares_x(const double *A, const double *b, int m, int n,
                           double *x, int *rank_out) {
#ifdef ABS_TEST_SOLVE_LSTSQ_FAILURE
    extern int abs_test_solve_lstsq_failure(void);
    int injected_failure=abs_test_solve_lstsq_failure();
    if(injected_failure)return injected_failure;
#endif
#ifdef ABS_TEST_CERTIFIED_LSTSQ
    extern void abs_test_certified_lstsq_hook(void);
    abs_test_certified_lstsq_hook();
#endif
    if (n <= 0 || m < 0 || !x) return 1;
    if (m == 0) { for (int j=0;j<n;++j) x[j]=0.0; if(rank_out)*rank_out=0; return 0; }
    int M=m,N=n,NRHS=1,LDA=m,LDB=(m>n?m:n),rank=0,info=0,lwork=-1;
    double *Ac=(double*)malloc((size_t)m*n*sizeof(double));
    double *B=(double*)calloc((size_t)LDB,sizeof(double));
    int *jpvt=(int*)calloc((size_t)n,sizeof(int));
    if(!Ac||!B||!jpvt){free(Ac);free(B);free(jpvt);return 2;}
    for(int j=0;j<n;j++)for(int i=0;i<m;i++)Ac[i+(size_t)j*m]=A[(size_t)i*n+j];
    memcpy(B,b,(size_t)m*sizeof(double));
    double rcond=1e-12,wq=0.0;
    dgelsy_(&M,&N,&NRHS,Ac,&LDA,B,&LDB,jpvt,&rcond,&rank,&wq,&lwork,&info);
    if(info){free(Ac);free(B);free(jpvt);return 3;}
    lwork=(int)wq; if(lwork<1)lwork=1;
    double *work=(double*)malloc((size_t)lwork*sizeof(double));
    if(!work){free(Ac);free(B);free(jpvt);return 4;}
    for(int j=0;j<n;j++)for(int i=0;i<m;i++)Ac[i+(size_t)j*m]=A[(size_t)i*n+j];
    memcpy(B,b,(size_t)m*sizeof(double)); memset(jpvt,0,(size_t)n*sizeof(int));
    dgelsy_(&M,&N,&NRHS,Ac,&LDA,B,&LDB,jpvt,&rcond,&rank,work,&lwork,&info);
    if(!info && !finite_array(B,(size_t)n)) info=1;
    if(!info) memcpy(x,B,(size_t)n*sizeof(double));
    if(rank_out)*rank_out=rank;
    free(Ac);free(B);free(jpvt);free(work);
    return info?5:0;
}

static int reconstruct_candidate_x(const double *A,const double *b,int m,int n,
                                   double *x,int *rank_out) {
#ifdef ABS_TEST_CANDIDATE_RECONSTRUCTION
    extern void abs_test_candidate_reconstruction_hook(void);
    abs_test_candidate_reconstruction_hook();
#endif
    return least_squares_x(A,b,m,n,x,rank_out);
}

static int select_rows_qrcp(const double *A,int m,int n,int *idx) {
    if(m<n||n<=0)return 1;
    int M=n,N=m,LDA=n,info=0,lwork=-1,minmn=n;
    double *AT=(double*)calloc((size_t)n*m,sizeof(double));
    int *jpvt=(int*)calloc((size_t)m,sizeof(int));
    double *tau=(double*)malloc((size_t)minmn*sizeof(double));
    if(!AT||!jpvt||!tau){free(AT);free(jpvt);free(tau);return 2;}
    for(int i=0;i<m;i++){
        double s=row_norm(A+(size_t)i*n,n);
        if(s>0.0) for(int j=0;j<n;j++) AT[j+(size_t)i*n]=A[(size_t)i*n+j]/s;
    }
    double wq=0.0;
    dgeqp3_(&M,&N,AT,&LDA,jpvt,tau,&wq,&lwork,&info);
    if(info){free(AT);free(jpvt);free(tau);return 3;}
    lwork=(int)wq;if(lwork<1)lwork=1;double *work=(double*)malloc((size_t)lwork*sizeof(double));
    if(!work){free(AT);free(jpvt);free(tau);return 4;}
    memset(jpvt,0,(size_t)m*sizeof(int));
    for(int i=0;i<m;i++){
        double s=row_norm(A+(size_t)i*n,n);
        for(int j=0;j<n;j++) AT[j+(size_t)i*n]=(s>0.0?A[(size_t)i*n+j]/s:0.0);
    }
    dgeqp3_(&M,&N,AT,&LDA,jpvt,tau,work,&lwork,&info);
    if(!info) for(int i=0;i<n;i++) idx[i]=jpvt[i]-1;
    free(AT);free(jpvt);free(tau);free(work);return info?5:0;
}

/* In-place partial-pivot LU: Q*N=L*U.  perm[original_row]=factor_row,
   hence N = Q^T L U and the verifier reconstructs row i from row perm[i] of LU. */
static int lu_pack(const double *N,int n,double *packed,int *perm) {
    int *order=(int*)malloc((size_t)n*sizeof(int));
    if(!order)return 1;
    memcpy(packed,N,(size_t)n*n*sizeof(double));
    for(int i=0;i<n;i++)order[i]=i;
    for(int k=0;k<n;k++){
        int piv=k; double best=fabs(packed[(size_t)k*n+k]);
        for(int i=k+1;i<n;i++){double v=fabs(packed[(size_t)i*n+k]);if(v>best){best=v;piv=i;}}
        if(!(best>0.0)||!isfinite(best)){free(order);return 2;}
        if(piv!=k){
            for(int j=0;j<n;j++){double t=packed[(size_t)k*n+j];packed[(size_t)k*n+j]=packed[(size_t)piv*n+j];packed[(size_t)piv*n+j]=t;}
            int ti=order[k];order[k]=order[piv];order[piv]=ti;
        }
        double akk=packed[(size_t)k*n+k];
        for(int i=k+1;i<n;i++){
            packed[(size_t)i*n+k]/=akk;
            double lik=packed[(size_t)i*n+k];
            for(int j=k+1;j<n;j++) packed[(size_t)i*n+j]-=lik*packed[(size_t)k*n+j];
        }
    }
    for(int pos=0;pos<n;pos++)perm[order[pos]]=pos;
    free(order);return 0;
}

static int unique_witness_prepare(const double *A,const double *b,const double *candidate,
                                  int m,int n,BSUniqueWitness *w) {
    if(!A||!b||!w||m<n||n<=0||!finite_array(A,(size_t)m*n)||!finite_array(b,(size_t)m) ||
       (candidate&&!finite_array(candidate,(size_t)n)))return 1;
    memset(w,0,sizeof(*w));w->m=m;w->n=n;
    w->idx=(int*)malloc((size_t)n*sizeof(int));w->scale=(double*)malloc((size_t)n*sizeof(double));
    w->perm=(int*)malloc((size_t)n*sizeof(int));w->packed_lu=(double*)malloc((size_t)n*n*sizeof(double));w->x=(double*)malloc((size_t)n*sizeof(double));
    double *N=(double*)malloc((size_t)n*n*sizeof(double));
    if(!w->idx||!w->scale||!w->perm||!w->packed_lu||!w->x||!N){free(N);bs_unique_witness_free(w);return 2;}
    if(candidate)memcpy(w->x,candidate,(size_t)n*sizeof(double));
    else {int rank=0;if(reconstruct_candidate_x(A,b,m,n,w->x,&rank)){free(N);bs_unique_witness_free(w);return 3;}}
    if(select_rows_qrcp(A,m,n,w->idx)){free(N);bs_unique_witness_free(w);return 4;}
    for(int i=0;i<n;i++){
        int ix=w->idx[i];double s=row_norm(A+(size_t)ix*n,n);w->scale[i]=s;
        if(!(s>0.0)){free(N);bs_unique_witness_free(w);return 5;}
        for(int j=0;j<n;j++)N[(size_t)i*n+j]=A[(size_t)ix*n+j]/s;
    }
    int rc=lu_pack(N,n,w->packed_lu,w->perm);free(N);
    if(rc){bs_unique_witness_free(w);return 6;}
    return 0;
}

int bs_generate_unique_witness(const double *A,const double *b,int m,int n,BSUniqueWitness *w) {
    return unique_witness_prepare(A,b,NULL,m,n,w);
}

static int smallest_subspace_vector(const double *s,const double *VT,int m,int n,double *z) {
    /* A repeated smallest singular value determines a subspace, not a
       distinguished last row of VT. Project a coordinate axis through that
       subspace: P e_j = sum_k v_k v_k[j], invariant under basis rotations.
       The cluster window is a conservative generator heuristic on the SVD
       backward-error scale, NOT a rank decision or a certified multiplicity.
       For a wide matrix include the implicit zero singular values as well.
       Choose the first axis with at least half the largest projector diagonal
       to avoid normalizing tiny projections and roundoff-sensitive max ties.
       Threshold boundaries can still change the proposal; only the strict
       verifier supplies a mathematical guarantee. */
    int k=m<n?m:n,first=n-1;
    double smallest=m<n?0.0:s[k-1];
    long double window=64.0L*DBL_EPSILON*(m>n?m:n)*(long double)s[0];
    while(first>0){
        double previous=first-1<k?s[first-1]:0.0;
        if((long double)previous-smallest>window)break;
        first--;
    }
    if(first==n-1){
        for(int j=0;j<n;j++)z[j]=VT[(n-1)+(size_t)j*n];
        return 0;
    }
    long double largest=0.0L;
    for(int j=0;j<n;j++){
        long double d=0.0L;
        for(int r=first;r<n;r++){long double v=VT[r+(size_t)j*n];d+=v*v;}
        if(d>largest)largest=d;
    }
    if(!(largest>0.0L)||!isfinite(largest))return 1;
    int pivot=0;
    for(;pivot<n;pivot++){
        long double d=0.0L;
        for(int r=first;r<n;r++){long double v=VT[r+(size_t)pivot*n];d+=v*v;}
        if(d>=0.5L*largest)break;
    }
    if(pivot==n)return 1;
    long double zn2=0.0L;
    for(int j=0;j<n;j++){
        long double v=0.0L;
        for(int r=first;r<n;r++)v+=(long double)VT[r+(size_t)j*n]*VT[r+(size_t)pivot*n];
        z[j]=(double)v;zn2+=v*v;
    }
    if(!(zn2>0.0L)||!isfinite(zn2))return 1;
    long double inv=1.0L/sqrtl(zn2);
    for(int j=0;j<n;j++)z[j]=(double)((long double)z[j]*inv);
    return 0;
}

#ifdef ABS_TEST_INFINITE_FASTPATH_HOOK
int abs_test_smallest_subspace_vector(const double *s,const double *VT,int m,int n,double *z) {
    return smallest_subspace_vector(s,VT,m,n,z);
}
#endif

static int smallest_right_vector(const double *A,int m,int n,double *z) {
    if(n<=0)return 1;
    if(m==0){for(int j=0;j<n;j++)z[j]=(j==0?1.0:0.0);return 0;}
    int M=m,N=n,LDA=m,minmn=(m<n?m:n),LDVT=n,LDU=1,info=0,lwork=-1;
    char ju='N',jv='A';
    double *Ac=(double*)malloc((size_t)m*n*sizeof(double));double *s=(double*)malloc((size_t)minmn*sizeof(double));
    double *VT=(double*)malloc((size_t)n*n*sizeof(double));double udummy=0.0,wq=0.0;
    if(!Ac||!s||!VT){free(Ac);free(s);free(VT);return 2;}
    for(int j=0;j<n;j++)for(int i=0;i<m;i++)Ac[i+(size_t)j*m]=A[(size_t)i*n+j];
    dgesvd_(&ju,&jv,&M,&N,Ac,&LDA,s,&udummy,&LDU,VT,&LDVT,&wq,&lwork,&info);
    if(info){free(Ac);free(s);free(VT);return 3;}
    lwork=(int)wq;if(lwork<1)lwork=1;double *work=(double*)malloc((size_t)lwork*sizeof(double));
    if(!work){free(Ac);free(s);free(VT);return 4;}
    for(int j=0;j<n;j++)for(int i=0;i<m;i++)Ac[i+(size_t)j*m]=A[(size_t)i*n+j];
    dgesvd_(&ju,&jv,&M,&N,Ac,&LDA,s,&udummy,&LDU,VT,&LDVT,work,&lwork,&info);
    if(!info)info=smallest_subspace_vector(s,VT,m,n,z);
    free(Ac);free(s);free(VT);free(work);return info?5:0;
}

/* DGESDD is an untrusted candidate generator.  The strict infinite verifier
   remains the sole acceptance authority.  For m >= n, JOBZ='O' avoids a
   separate U allocation; VT remains n-by-n and is addressed through LDVT.
   A wide fallback needs JOBZ='A' because a right null vector may lie beyond
   the first m right singular rows. */
static int smallest_right_vector_dgesdd(const double *A,int m,int n,double *z) {
    if(n<=0)return 1;
    if(m==0){for(int j=0;j<n;j++)z[j]=(j==0?1.0:0.0);return 0;}
    int M=m,N=n,LDA=m,K=(m<n?m:n),LDVT=n,info=0,lwork=-1;
    char job=(m>=n?'O':'A');
    int LDU=(job=='A'?m:1);
    double *Ac=(double*)malloc((size_t)m*n*sizeof(double));
    double *s=(double*)malloc((size_t)K*sizeof(double));
    double *U=(job=='A'?(double*)malloc((size_t)m*m*sizeof(double)):NULL);
    double *VT=(double*)malloc((size_t)n*n*sizeof(double));
    int *iwork=(int*)malloc((size_t)8*K*sizeof(int));
    double udummy=0.0,wq=0.0;
    if(!Ac||!s||(job=='A'&&!U)||!VT||!iwork){free(Ac);free(s);free(U);free(VT);free(iwork);return 2;}
    for(int j=0;j<n;j++)for(int i=0;i<m;i++)Ac[i+(size_t)j*m]=A[(size_t)i*n+j];
    dgesdd_(&job,&M,&N,Ac,&LDA,s,(U?U:&udummy),&LDU,VT,&LDVT,&wq,&lwork,iwork,&info);
    if(info){free(Ac);free(s);free(U);free(VT);free(iwork);return 3;}
    lwork=(int)wq;if(lwork<1)lwork=1;
    double *work=(double*)malloc((size_t)lwork*sizeof(double));
    if(!work){free(Ac);free(s);free(U);free(VT);free(iwork);return 4;}
    for(int j=0;j<n;j++)for(int i=0;i<m;i++)Ac[i+(size_t)j*m]=A[(size_t)i*n+j];
    dgesdd_(&job,&M,&N,Ac,&LDA,s,(U?U:&udummy),&LDU,VT,&LDVT,work,&lwork,iwork,&info);
    if(!info)info=smallest_subspace_vector(s,VT,m,n,z);
    free(Ac);free(s);free(U);free(VT);free(iwork);free(work);return info?5:0;
}

/* Deterministic QRCP proposal only.  The cutoff controls candidate
   availability, not a public rank decision; the verifier checks the witness
   independently before any INFINITE proof is accepted. */
static int right_null_vector_qrcp(const double *A,int m,int n,double *z) {
    if(n<=0)return 1;
    if(m==0){for(int j=0;j<n;j++)z[j]=(j==0?1.0:0.0);return 0;}
    int M=m,N=n,LDA=m,K=(m<n?m:n),info=0,lwork=-1;
    double *Ac=(double*)malloc((size_t)m*n*sizeof(double));
    double *tau=(double*)malloc((size_t)K*sizeof(double));
    double *zp=(double*)calloc((size_t)n,sizeof(double));
    int *jpvt=(int*)calloc((size_t)n,sizeof(int));
    double wq=0.0;
    if(!Ac||!tau||!zp||!jpvt){free(Ac);free(tau);free(zp);free(jpvt);return 2;}
    for(int j=0;j<n;j++)for(int i=0;i<m;i++)Ac[i+(size_t)j*m]=A[(size_t)i*n+j];
    dgeqp3_(&M,&N,Ac,&LDA,jpvt,tau,&wq,&lwork,&info);
    if(info){free(Ac);free(tau);free(zp);free(jpvt);return 3;}
    lwork=(int)wq;if(lwork<1)lwork=1;
    double *work=(double*)malloc((size_t)lwork*sizeof(double));
    if(!work){free(Ac);free(tau);free(zp);free(jpvt);return 4;}
    memset(jpvt,0,(size_t)n*sizeof(int));
    for(int j=0;j<n;j++)for(int i=0;i<m;i++)Ac[i+(size_t)j*m]=A[(size_t)i*n+j];
    dgeqp3_(&M,&N,Ac,&LDA,jpvt,tau,work,&lwork,&info);
    free(work);free(tau);
    if(info){free(Ac);free(zp);free(jpvt);return 5;}
    double lead=K>0?fabs(Ac[0]):0.0,tol=1e-12*lead;
    int r=0;while(r<K&&fabs(Ac[r+(size_t)r*m])>tol)r++;
    if(r>=n){free(Ac);free(zp);free(jpvt);return 6;}
    zp[r]=1.0;
    for(int i=r-1;i>=0;i--){
        long double sum=-(long double)Ac[i+(size_t)r*m];
        for(int j=i+1;j<r;j++)sum-=(long double)Ac[i+(size_t)j*m]*(long double)zp[j];
        double d=Ac[i+(size_t)i*m];
        if(d==0.0){free(Ac);free(zp);free(jpvt);return 7;}
        zp[i]=(double)(sum/(long double)d);
    }
    long double zn2=0.0L;
    for(int j=0;j<n;j++){
        int original=jpvt[j]-1;
        if(original<0||original>=n){free(Ac);free(zp);free(jpvt);return 8;}
        z[original]=zp[j];zn2+=(long double)zp[j]*zp[j];
    }
    if(!(zn2>0.0L)){free(Ac);free(zp);free(jpvt);return 9;}
    long double inv=1.0L/sqrtl(zn2);
    for(int j=0;j<n;j++)z[j]=(double)((long double)z[j]*inv);
    free(Ac);free(zp);free(jpvt);return 0;
}

int bs_generate_infinite_witness(const double *A,const double *b,int m,int n,BSInfiniteWitness *w) {
    if(!A||!b||!w||m<0||n<=0||!finite_array(A,(size_t)m*n)||!finite_array(b,(size_t)m))return 1;
    memset(w,0,sizeof(*w));w->n=n;w->x=(double*)malloc((size_t)n*sizeof(double));w->z=(double*)malloc((size_t)n*sizeof(double));
    if(!w->x||!w->z){bs_infinite_witness_free(w);return 2;}
    int rank=0;if(reconstruct_candidate_x(A,b,m,n,w->x,&rank)){bs_infinite_witness_free(w);return 3;}
    if(smallest_right_vector(A,m,n,w->z)){bs_infinite_witness_free(w);return 4;}
    return 0;
}

/* The UNIQUE and INFINITE profiles use the same deterministic DGELSY
   least-squares witness for the same source A,b.  This private constructor
   copies an already-produced witness, then performs the INFINITE-only SVD.
   The public standalone generator deliberately retains its original call
   pattern and error codes. */
static int infinite_witness_from_x(const double *A,const double *b,int m,int n,
                                   const double *x,BSInfiniteWitness *w) {
    if(!A||!b||!x||!w||m<0||n<=0||!finite_array(A,(size_t)m*n)||!finite_array(b,(size_t)m))return 1;
    memset(w,0,sizeof(*w));w->n=n;w->x=(double*)malloc((size_t)n*sizeof(double));w->z=(double*)malloc((size_t)n*sizeof(double));
    if(!w->x||!w->z){bs_infinite_witness_free(w);return 2;}
    memcpy(w->x,x,(size_t)n*sizeof(double));
    if(smallest_right_vector(A,m,n,w->z)){bs_infinite_witness_free(w);return 4;}
    return 0;
}

/* Private combined-audit constructor.  It preserves the public standalone
   DGESVD generator while allowing the combined path to reuse UNIQUE's x. */
static int infinite_witness_prepare(const double *A,const double *b,int m,int n,
                                    const double *x,BSInfiniteWitness *w) {
    if(!A||!b||!w||m<0||n<=0||!finite_array(A,(size_t)m*n)||!finite_array(b,(size_t)m))return 1;
    memset(w,0,sizeof(*w));w->n=n;
    w->x=(double*)malloc((size_t)n*sizeof(double));w->z=(double*)malloc((size_t)n*sizeof(double));
    if(!w->x||!w->z){bs_infinite_witness_free(w);return 2;}
    if(x)memcpy(w->x,x,(size_t)n*sizeof(double));
    else {int rank=0;if(reconstruct_candidate_x(A,b,m,n,w->x,&rank)){bs_infinite_witness_free(w);return 3;}}
    return 0;
}

static int infinite_witness_set_qrcp(const double *A,int m,int n,BSInfiniteWitness *w) {
    return right_null_vector_qrcp(A,m,n,w->z) ? 4 : 0;
}

static int infinite_witness_set_dgesdd(const double *A,int m,int n,BSInfiniteWitness *w) {
    return smallest_right_vector_dgesdd(A,m,n,w->z) ? 4 : 0;
}

/* One QRCP owns the invariant normalized tall matrix throughout the
   inconsistent-witness scan.  DGEQP3 overwrites `a` with R and Householder
   vectors; DORMQR consumes that representation but does not mutate it.  The
   state is invocation-local, so reuse introduces no shared mutable state. */
typedef struct {
    int m,n,k,lda,rank,lwork,qwork_len,ready;
    double *a,*tau,*work,*qwork,*v;
    int *jpvt;
} BSLeftNullQRCP;

#ifdef ABS_TEST_QRCP_ALLOC
extern void *abs_test_qrcp_malloc(size_t);
extern void *abs_test_qrcp_calloc(size_t,size_t);
#define QRCP_MALLOC(size) abs_test_qrcp_malloc(size)
#define QRCP_CALLOC(count,size) abs_test_qrcp_calloc((count),(size))
#else
#define QRCP_MALLOC(size) malloc(size)
#define QRCP_CALLOC(count,size) calloc((count),(size))
#endif

static void left_null_qrcp_free(BSLeftNullQRCP *q) {
    if(!q)return;
    free(q->a);free(q->tau);free(q->work);free(q->qwork);free(q->v);free(q->jpvt);
    memset(q,0,sizeof(*q));
}

static int left_null_qrcp_init(BSLeftNullQRCP *q,const double *A,int m,int n,int rank) {
    int info=0,lwork=-1,one=1;double wq=0.0;char side='L',trans='N';
    if(!q||!A||m<=0||n<=0||rank<0||rank>=m)return 1;
    memset(q,0,sizeof(*q));q->m=m;q->n=n;q->k=(m<n?m:n);q->lda=m;q->rank=rank;
    q->a=(double*)QRCP_MALLOC((size_t)m*n*sizeof(double));
    q->tau=(double*)QRCP_MALLOC((size_t)q->k*sizeof(double));
    q->jpvt=(int*)QRCP_CALLOC((size_t)n,sizeof(int));
    q->v=(double*)QRCP_CALLOC((size_t)m,sizeof(double));
    if(!q->a||!q->tau||!q->jpvt||!q->v){left_null_qrcp_free(q);return 2;}
    for(int j=0;j<n;j++)for(int i=0;i<m;i++)q->a[i+(size_t)j*m]=A[(size_t)i*n+j];
    dgeqp3_(&q->m,&q->n,q->a,&q->lda,q->jpvt,q->tau,&wq,&lwork,&info);
    if(info){left_null_qrcp_free(q);return 3;}
    q->lwork=(int)wq;if(q->lwork<1)q->lwork=1;
    q->work=(double*)QRCP_MALLOC((size_t)q->lwork*sizeof(double));
    if(!q->work){left_null_qrcp_free(q);return 4;}
    memset(q->jpvt,0,(size_t)n*sizeof(int));
    for(int j=0;j<n;j++)for(int i=0;i<m;i++)q->a[i+(size_t)j*m]=A[(size_t)i*n+j];
    dgeqp3_(&q->m,&q->n,q->a,&q->lda,q->jpvt,q->tau,q->work,&q->lwork,&info);
    if(info){left_null_qrcp_free(q);return 5;}
    lwork=-1;wq=0.0;
    dormqr_(&side,&trans,&q->m,&one,&q->k,q->a,&q->lda,q->tau,q->v,&q->m,&wq,&lwork,&info);
    if(info){left_null_qrcp_free(q);return 6;}
    q->qwork_len=(int)wq;if(q->qwork_len<1)q->qwork_len=1;
    q->qwork=(double*)QRCP_MALLOC((size_t)q->qwork_len*sizeof(double));
    if(!q->qwork){left_null_qrcp_free(q);return 7;}
    q->ready=1;return 0;
}

static int left_null_qrcp_apply(BSLeftNullQRCP *q,char trans,double *v) {
    char side='L';int one=1,info=0;
    if(!q||!q->ready||!v||(trans!='N'&&trans!='T'))return 1;
    dormqr_(&side,&trans,&q->m,&one,&q->k,q->a,&q->lda,q->tau,v,&q->m,
            q->qwork,&q->qwork_len,&info);
    return info?2:0;
}

/* Build one explicit computed left-null direction from the reusable implicit
   Q.  The proposal remains untrusted; the strict verifier still checks it. */
static int left_null_qrcp_column(BSLeftNullQRCP *q,int rank_hint,double *y) {
    if(!q||!q->ready||!y||rank_hint<0||rank_hint>=q->m)return 1;
    memset(q->v,0,(size_t)q->m*sizeof(double));q->v[rank_hint]=1.0;
    if(left_null_qrcp_apply(q,'N',q->v))return 2;
    memcpy(y,q->v,(size_t)q->m*sizeof(double));return 0;
}

/* Project b onto the complement of the first rank_hint pivoted QR directions
   using the same immutable factorization that supplies scan columns. */
static int left_null_qrcp_projection(BSLeftNullQRCP *q,const double *b,int rank_hint,
                                     double *y,long double *tail_rel) {
    long double bn2=0.0L,tn2=0.0L,vn2=0.0L;
    if(tail_rel)*tail_rel=0.0L;
    if(!q||!q->ready||!b||!y||rank_hint<0||rank_hint>q->m)return 1;
    memcpy(q->v,b,(size_t)q->m*sizeof(double));
    if(left_null_qrcp_apply(q,'T',q->v))return 2;
    for(int i=0;i<q->m;i++)bn2+=(long double)b[i]*b[i];
    for(int i=0;i<rank_hint&&i<q->m;i++)q->v[i]=0.0;
    for(int i=rank_hint;i<q->m;i++)tn2+=(long double)q->v[i]*q->v[i];
    if(tail_rel)*tail_rel=(bn2>0.0L?sqrtl(tn2/bn2):0.0L);
    if(left_null_qrcp_apply(q,'N',q->v))return 3;
    for(int i=0;i<q->m;i++){long double z=q->v[i];vn2+=z*z;}
    if(!(vn2>0.0L))return 4;
    {long double inv=1.0L/sqrtl(vn2);for(int i=0;i<q->m;i++)y[i]=(double)((long double)q->v[i]*inv);}
    return 0;
}


int bs_generate_inconsistent_witness(const double *A,const double *b,int m,int n,BSInconsistentWitness *w) {
    if(!A||!b||!w||m<=0||n<0||!finite_array(A,(size_t)m*n)||!finite_array(b,(size_t)m))return 1;
    memset(w,0,sizeof(*w));
    /* Every potential pivot has zero norm on the zero augmented matrix.
       Preserve generator code 6 without scanning m null directions. */
    int nonzero=0;
    for(int i=0;i<m && !nonzero;i++) nonzero=(b[i]!=0.0);
    for(size_t j=0;j<(size_t)m*n && !nonzero;j++) nonzero=(A[j]!=0.0);
    if(!nonzero)return 6;
    w->m=m;w->y=(double*)malloc((size_t)m*sizeof(double));
    double *x=(double*)malloc((size_t)(n>0?n:1)*sizeof(double));
    double *An=(double*)malloc((size_t)m*(size_t)(n>0?n:1)*sizeof(double));
    double *bn=(double*)malloc((size_t)m*sizeof(double));
    double *ybar=(double*)malloc((size_t)m*sizeof(double));
    long double *dmant=(long double*)malloc((size_t)m*sizeof(long double));
    int *dexp=(int*)malloc((size_t)m*sizeof(int));
    if(!w->y||!x||!An||!bn||!ybar||!dmant||!dexp){free(x);free(An);free(bn);free(ybar);free(dmant);free(dexp);bs_inconsistent_witness_free(w);return 2;}
    if(normalize_augmented_rows(A,b,m,n,An,bn,dmant,dexp)){
        free(x);free(An);free(bn);free(ybar);free(dmant);free(dexp);bs_inconsistent_witness_free(w);return 3;
    }

    /* First obtain a rank-revealing least-squares solve in normalized
       augmented coordinates.  When rank(A)=n and m>n, the n Householder
       columns span col(A), so the tail projection is a valid, very accurate
       left-null construction and remains machine-scale even arbitrarily near
       compatibility.  When rank(A)<n that argument is false: some of the
       first n Q columns are arbitrary completion directions and can erase
       genuine left-null content.  In that case the rank-revealing LS residual
       is the appropriate construction. */
    int rank=0;BSLeftNullQRCP qrcp={0};
    if(n>0 && least_squares_x(An,bn,m,n,x,&rank)){free(x);free(An);free(bn);free(ybar);free(dmant);free(dexp);bs_inconsistent_witness_free(w);return 4;}
    int have_y=0;
    if(rank<m){
        long double tail_rel=0.0L;
        if(n==0){
            long double bn2=0.0L;for(int i=0;i<m;i++){ybar[i]=bn[i];bn2+=(long double)bn[i]*bn[i];}
            tail_rel=(bn2>0.0L?1.0L:0.0L);
            if(tail_rel>256.0L*(long double)DBL_EPSILON)have_y=1;
            else {memset(ybar,0,(size_t)m*sizeof(double));ybar[rank]=1.0;have_y=1;}
        } else {
            if(left_null_qrcp_init(&qrcp,An,m,n,rank)){
                free(x);free(An);free(bn);free(ybar);free(dmant);free(dexp);bs_inconsistent_witness_free(w);return 6;
            }
            if(left_null_qrcp_projection(&qrcp,bn,rank,ybar,&tail_rel)==0 &&
               tail_rel>256.0L*(long double)DBL_EPSILON)have_y=1;
            else if(left_null_qrcp_column(&qrcp,rank,ybar)==0)have_y=1;
        }
    }
    /* A full-row-rank system has no nonzero left-null vector.  In that case
       the least-squares residual is only roundoff, so its direction (and the
       resulting nearby-INCONSISTENT radius) can change materially with a
       threaded BLAS reduction.  Use a canonical normalized source row
       instead.  Its nonzero normalized RHS proves y^T b has a sign, while
       the strict verifier still owns acceptance and the radius.  Selecting
       max |bn_i| is invariant under nonzero row scaling; first-index tie
       breaking makes the proposal deterministic. */
    if(!have_y && rank>=m){
        int pivot=-1;double best=0.0;
        for(int i=0;i<m;i++){
            double q=fabs(bn[i]);
            if(q>best){best=q;pivot=i;}
        }
        if(pivot>=0){
            memset(ybar,0,(size_t)m*sizeof(double));
            ybar[pivot]=copysign(1.0,bn[pivot]);
            have_y=1;
        }
    }
    if(!have_y){
        long double yn2=0.0L,btb=0.0L;
        for(int i=0;i<m;i++){
            long double ax=0.0L;for(int j=0;j<n;j++)ax+=(long double)An[(size_t)i*n+j]*(long double)x[j];
            double yi=(double)((long double)bn[i]-ax);ybar[i]=yi;yn2+=(long double)yi*yi;btb+=(long double)bn[i]*bn[i];
        }
        if(!(yn2>0.0L)){
            if(!(btb>0.0L)){left_null_qrcp_free(&qrcp);free(x);free(An);free(bn);free(ybar);free(dmant);free(dexp);bs_inconsistent_witness_free(w);return 5;}
            memcpy(ybar,bn,(size_t)m*sizeof(double));
        }
    }
    int best=-1;
    int mrc=map_augmented_left_witness(ybar,dmant,dexp,m,w->y,&best);
    /* A compatible tall system may have explicit zero augmented rows.  A
       perfectly legitimate QR completion can then return a left-null basis
       vector supported only on those zero rows; such a vector cannot certify
       finite rowwise distance because every admissible pivot has zero source
       norm.  If that happens, scan the remaining computed null directions
       until one has visible support on a positive-norm source row.  This is a
       generator availability fallback only; the strict verifier remains the
       acceptance authority. */
    if((mrc||best<0) && rank<m){
        for(int qi=rank+1;qi<m;qi++){
            if(n==0){memset(ybar,0,(size_t)m*sizeof(double));ybar[qi]=1.0;}
            else if(left_null_qrcp_column(&qrcp,qi,ybar)!=0)continue;
            long double good2=0.0L;
            for(int i=0;i<m;i++)if(dmant[i]!=0.0L){long double z=ybar[i];good2+=z*z;}
            if(!(good2>1024.0L*(long double)DBL_EPSILON*(long double)DBL_EPSILON))continue;
            best=-1;mrc=map_augmented_left_witness(ybar,dmant,dexp,m,w->y,&best);
            if(!mrc&&best>=0)break;
        }
    }
    left_null_qrcp_free(&qrcp);free(x);free(An);free(bn);free(ybar);free(dmant);free(dexp);
    if(mrc||best<0){bs_inconsistent_witness_free(w);return 6;}
    w->pivot_row=best;return 0;
}

static void run_unique_and_infinite_profiles(const double *A,const double *b,const double *candidate,
                                             int m,int n,BSCertifiedResult *out) {
    BSUniqueWitness w={0}; double eta=INFINITY;
    int grc=unique_witness_prepare(A,b,candidate,m,n,&w), vrc=0;
    if(!grc) vrc=bs_verify_unique(A,b,m,n,&w,&eta);
    if(candidate_certification_active && vrc==BS_VERIFY_ALLOCATION_FAILURE)
        candidate_certification_allocation_failed=1;
    out->unique_generator_code=grc; out->unique_verifier_code=vrc;
    if(!grc && !vrc && isfinite(eta)){out->eta_unique=eta;out->accepted_status_mask|=1;}
    {
        BSInfiniteWitness iw={0}; double ieta=INFINITY;
        const double *infinite_x=candidate?candidate:(!grc?w.x:NULL);
        int igrc=infinite_witness_prepare(A,b,m,n,infinite_x,&iw), ivrc=0;
        int witness_prepared=!igrc;
        if(!igrc){
#ifdef ABS_TEST_INFINITE_FASTPATH_HOOK
            abs_test_infinite_fastpath_hook(1);
#endif
            igrc=infinite_witness_set_qrcp(A,m,n,&iw);
            if(!igrc){
#ifdef ABS_TEST_INFINITE_FASTPATH_HOOK
                abs_test_infinite_fastpath_hook(2);
#endif
                ivrc=bs_verify_infinite(A,b,m,n,&iw,&ieta);
#ifdef ABS_TEST_INFINITE_FASTPATH_HOOK
                if(abs_test_infinite_force_qrcp_reject())ivrc=7;
#endif
            }
        }
        if(witness_prepared && (igrc||ivrc)){
#ifdef ABS_TEST_INFINITE_FASTPATH_HOOK
            abs_test_infinite_fastpath_hook(3);
#endif
            igrc=infinite_witness_set_dgesdd(A,m,n,&iw);
            ivrc=0;
            if(!igrc){
#ifdef ABS_TEST_INFINITE_FASTPATH_HOOK
                abs_test_infinite_fastpath_hook(4);
#endif
                ieta=INFINITY;ivrc=bs_verify_infinite(A,b,m,n,&iw,&ieta);
            }
        }
        bs_infinite_witness_free(&iw);
        out->infinite_generator_code=igrc; out->infinite_verifier_code=ivrc;
        if(!igrc && !ivrc && isfinite(ieta)){out->eta_infinite=ieta;out->accepted_status_mask|=2;}
    }
    bs_unique_witness_free(&w);
}

static void run_inconsistent_profile(const double *A,const double *b,int m,int n,BSCertifiedResult *out) {
    BSInconsistentWitness w={0}; double eta=INFINITY,lo=0.0,hi=0.0;
    int grc=bs_generate_inconsistent_witness(A,b,m,n,&w), vrc=0;
    if(!grc) vrc=bs_verify_inconsistent(A,b,m,n,&w,&lo,&hi,&eta);

    if(candidate_certification_active && vrc==BS_VERIFY_ALLOCATION_FAILURE)
        candidate_certification_allocation_failed=1;

    /* If y^T b is interval-indeterminate, keep the verifier unchanged but
       search tiny tilts in augmented-row-normalized coordinates.  This is the
       row-scaling-equivariant analogue of the older raw-b tilt. */
    if(!grc && vrc==4 && w.y){
        double *An=(double*)malloc((size_t)m*(size_t)(n>0?n:1)*sizeof(double));
        double *bn=(double*)malloc((size_t)m*sizeof(double));
        double *ybar0=(double*)malloc((size_t)m*sizeof(double));
        double *ycand=(double*)malloc((size_t)m*sizeof(double));
        long double *dmant=(long double*)malloc((size_t)m*sizeof(long double));
        int *dexp=(int*)malloc((size_t)m*sizeof(int));
        if(An&&bn&&ybar0&&ycand&&dmant&&dexp && !normalize_augmented_rows(A,b,m,n,An,bn,dmant,dexp)){
            /* Recover ybar proportional to D y without overflowing, then normalize it. */
            int emax=INT32_MIN;
            for(int i=0;i<m;i++)if(w.y[i]!=0.0 && dmant[i]!=0.0L){
                long double c=(long double)w.y[i]*dmant[i],ac=fabsl(c);if(!(ac>0.0L))continue;
                int ce=0;frexpl(ac,&ce);int eraw=ce+dexp[i];if(eraw>emax)emax=eraw;
            }
            long double yn2=0.0L,bn2=0.0L;
            if(emax!=INT32_MIN){
                for(int i=0;i<m;i++){
                    long double yy=0.0L;
                    if(w.y[i]!=0.0 && dmant[i]!=0.0L)
                        yy=scalbnl((long double)w.y[i]*dmant[i],dexp[i]-emax);
                    ybar0[i]=(double)yy;yn2+=yy*yy;bn2+=(long double)bn[i]*bn[i];
                }
            }
            if(yn2>0.0L && bn2>0.0L){
                long double yi=1.0L/sqrtl(yn2),bi=1.0L/sqrtl(bn2);
                for(int i=0;i<m;i++)ybar0[i]=(double)((long double)ybar0[i]*yi);
                double best_eta=INFINITY; int accepted=0;
                for(int mult=1;mult<=4096;mult*=2){
                    for(int sign=-1;sign<=1;sign+=2){
                        long double tau=(long double)sign*(long double)mult*(long double)DBL_EPSILON;
                        for(int i=0;i<m;i++)ycand[i]=(double)((long double)ybar0[i]+tau*(long double)bn[i]*bi);
                        int best=-1;if(map_augmented_left_witness(ycand,dmant,dexp,m,w.y,&best))continue;
                        w.pivot_row=best;
                        double eta_try=INFINITY,lo_try=0.0,hi_try=0.0;
                        int rc_try=bs_verify_inconsistent(A,b,m,n,&w,&lo_try,&hi_try,&eta_try);
                        if(candidate_certification_active && rc_try==BS_VERIFY_ALLOCATION_FAILURE)
                            candidate_certification_allocation_failed=1;
                        if(rc_try==0 && isfinite(eta_try) && eta_try<best_eta){best_eta=eta_try;accepted=1;}
                    }
                    if(accepted){eta=best_eta;vrc=0;break;}
                }
            }
        }
        free(An);free(bn);free(ybar0);free(ycand);free(dmant);free(dexp);
    }

    bs_inconsistent_witness_free(&w);
    out->inconsistent_generator_code=grc; out->inconsistent_verifier_code=vrc;
    if(!grc && !vrc && isfinite(eta)){out->eta_inconsistent=eta;out->accepted_status_mask|=4;}
}

static void certified_init(BSCertifiedResult *out) {
    memset(out,0,sizeof(*out));
    out->eta_x=NAN;out->eta_status=INFINITY;
    out->eta_unique=INFINITY;out->eta_infinite=INFINITY;out->eta_inconsistent=INFINITY;
}

static void certified_complete(const double *A,const double *b,int m,int n,
                               const double meta[ABS_OUT_LEN],BSCertifiedResult *out) {
    out->fast_status=(int)meta[ABS_OUT_STATUS];out->fast_certainty=(int)meta[ABS_OUT_CERTAINTY];
    out->rank_estimate=(int)meta[ABS_OUT_RANK];out->rank_lo=(int)meta[ABS_OUT_RANK_LO];
    out->rank_hi=(int)meta[ABS_OUT_RANK_HI];out->eta_x=meta[ABS_OUT_BERR];

    /* The trusted audit semantics do not depend on which type the router chose. */
    run_unique_and_infinite_profiles(A,b,NULL,m,n,out);
    run_inconsistent_profile(A,b,m,n,out);

    /* Compatibility projection: expose the accepted radius matching fast_status,
       but do not suppress the other independently accepted coordinates. */
    if(out->fast_status==BS_STATUS_UNIQUE){
        out->generator_code=out->unique_generator_code;out->verifier_code=out->unique_verifier_code;
        if(out->accepted_status_mask&1){out->certified_status=BS_STATUS_UNIQUE;out->eta_status=out->eta_unique;}
    }else if(out->fast_status==BS_STATUS_INFINITE){
        out->generator_code=out->infinite_generator_code;out->verifier_code=out->infinite_verifier_code;
        if(out->accepted_status_mask&2){out->certified_status=BS_STATUS_INFINITE;out->eta_status=out->eta_infinite;}
    }else if(out->fast_status==BS_STATUS_INCONSISTENT){
        out->generator_code=out->inconsistent_generator_code;out->verifier_code=out->inconsistent_verifier_code;
        if(out->accepted_status_mask&4){out->certified_status=BS_STATUS_INCONSISTENT;out->eta_status=out->eta_inconsistent;}
    }
}

void bs_init_combined_semantic_result(BSCombinedSemanticResultV1 *out){
    if(!out)return;
    memset(out,0,sizeof(*out));out->struct_size=sizeof(*out);
    bs_init_operational_result(&out->operational);
    certified_init(&out->certificate_profile);
    out->eta_unique=out->eta_infinite=out->eta_inconsistent=INFINITY;
}
int bsolve_certified_policy_api(const double*A,const double*b,const double*xt,
    int m,int n,int sp,int qv,int alpha,unsigned long long seed,int full,
    const BSOperationalPolicyV1 *policy,BSCombinedSemanticResultV1 *out){
    if(!out || out->struct_size<sizeof(*out))return BS_POLICY_INVALID_ARGUMENT;
    size_t size=out->struct_size;
    BSOperationalPolicyV1 p;int invalid=bs_validate_operational_policy(policy);
    if(!invalid){p=*policy;p.struct_size=sizeof(p);}
    bs_init_combined_semantic_result(out);out->struct_size=size;
    if(invalid)return BS_POLICY_INVALID_ARGUMENT;
    int rc=bsolve_router_policy_api(A,b,xt,m,n,sp,qv,alpha,seed,full,&p,&out->operational);
    if(rc==BS_POLICY_INVALID_ARGUMENT)return rc;
    /* No policy value enters witness generation or strict proof verification. */
    certified_complete(A,b,m,n,out->operational.router_meta,&out->certificate_profile);
    out->nearby_status_mask=out->certificate_profile.accepted_status_mask;
    out->eta_unique=out->certificate_profile.eta_unique;
    out->eta_infinite=out->certificate_profile.eta_infinite;
    out->eta_inconsistent=out->certificate_profile.eta_inconsistent;
    return rc;
}

int bsolve_certified_api(const double *A,const double *b,const double *xt,int m,int n,int sp,int qv,int alpha,
                         unsigned long long seed,int full,BSCertifiedResult *out) {
    double meta[ABS_OUT_LEN];
    if(!out)return 1;
    certified_init(out);
    bsolve_router_meta_api(A,b,xt,m,n,sp,qv,alpha,seed,full,meta);
    certified_complete(A,b,m,n,meta,out);
    return 0;
}

int bsolve_certified_diag_api(const double *A,const double *b,const double *xt,
                              int m,int n,int sp,int qv,int alpha,
                              unsigned long long seed,int full,
                              BSCombinedCertifiedResult *out) {
    ABSRouterSnapshot snapshot;
    BSCertifiedResult *certified;
    if(!out)return 1;
    memset(out,0,sizeof(*out));
    if(m<=0 || n<=0 || sp<=0 || qv<=0 || alpha<=0 || !A || !b ||
       sp>INT_MAX/m ||
       n>INT_MAX/2 || alpha>INT_MAX/(n+1) ||
       (size_t)m > SIZE_MAX/(size_t)n ||
       (size_t)m*(size_t)n > SIZE_MAX/sizeof(double) ||
       (size_t)n > (SIZE_MAX/sizeof(double))/(size_t)n ||
       (size_t)qv > (SIZE_MAX/sizeof(double))/(size_t)n ||
       !finite_array(A,(size_t)m*(size_t)n) || !finite_array(b,(size_t)m)) return 1;
    abs_router_snapshot_internal(A,b,xt,m,n,sp,qv,alpha,seed,full,&snapshot);
    memcpy(out->router_meta,snapshot.meta,sizeof(out->router_meta));
    out->grey_distinct_count=snapshot.grey_distinct_count;
    out->grey_total_events=snapshot.grey_total_events;
    memcpy(out->grey_rows,snapshot.grey_rows,sizeof(out->grey_rows));
    out->last_orth_eta=snapshot.last_orth_eta;
    memcpy(out->core_rank_interval,snapshot.core_rank_interval,sizeof(out->core_rank_interval));
    out->core_qr_rank=snapshot.core_qr_rank;
    memcpy(out->formation_guard_counters,snapshot.formation_guard_counters,
           sizeof(out->formation_guard_counters));

    certified=&out->certified;
    certified_init(certified);
    certified_complete(A,b,m,n,snapshot.meta,certified);
    return certified->fast_status==ABS_STATUS_FAIL ? 2 : 0;
}

void bs_init_solve_result(BSSolveResultV1 *out) {
    bs_init_operational_result(out);
}

void bs_default_solve_options(BSSolveOptionsV1 *out) {
    if(!out)return;
    out->struct_size=sizeof(*out);
    out->sketch_width=1;
    out->verification_passes=2;
    out->acceptance_scale=2;
    out->seed=17ULL;
}

static int solve_with_controls(const double *A,const double *b,int m,int n,
           int sp,int qv,int alpha,unsigned long long seed,
           const BSOperationalPolicyV1 *policy,double *x,BSSolveResultV1 *out) {
    if(!out || out->struct_size<sizeof(*out))return BS_SOLVE_INVALID_ARGUMENT;
    BSOperationalPolicyV1 aliased_policy;
    if(policy==&out->policy_used){aliased_policy=*policy;policy=&aliased_policy;}
    size_t caller_size=out->struct_size;
    bs_init_solve_result(out);out->struct_size=caller_size;
    if(!x || m<=0 || n<=0)return BS_SOLVE_INVALID_ARGUMENT;

    /* The normal router ignores `full`; zero is the legacy compatibility
       value.  It is deliberately not part of the new solve contract. */
#ifdef ABS_TEST_SOLVE_OPTIONS
    extern void abs_test_solve_options(int,int,int,unsigned long long,int);
    abs_test_solve_options(sp,qv,alpha,seed,0);
#endif
    int operational=bsolve_router_policy_api(A,b,NULL,m,n,sp,qv,alpha,seed,0,
                                              policy,out);
    if(operational==BS_POLICY_INVALID_ARGUMENT)return BS_SOLVE_INVALID_ARGUMENT;
    if(operational==BS_POLICY_SOLVER_FAILED)return BS_SOLVE_OPERATIONAL_FAILURE;

    int rank=0;
    int numerical=reconstruct_candidate_x(A,b,m,n,x,&rank);
    if(numerical){
        for(int j=0;j<n;j++)x[j]=0.0;
        if(numerical==2 || numerical==4)return BS_SOLVE_ALLOCATION_FAILURE;
        return BS_SOLVE_NUMERICAL_FAILURE;
    }
    return BS_SOLVE_OK;
}

int bsolve_ex(const double *A,const double *b,int m,int n,
              const BSSolveOptionsV1 *options,
              const BSOperationalPolicyV1 *policy,
              double *x,BSSolveResultV1 *out) {
    if(!out || out->struct_size<sizeof(*out))return BS_SOLVE_INVALID_ARGUMENT;
    BSSolveOptionsV1 copy;
    if(!options || options->struct_size<sizeof(*options)){
        size_t caller_size=out->struct_size;
        bs_init_solve_result(out);out->struct_size=caller_size;
        return BS_SOLVE_INVALID_ARGUMENT;
    }
    copy=*options;copy.struct_size=sizeof(copy);
    if(copy.sketch_width<=0 || copy.verification_passes<=0 ||
       copy.acceptance_scale<=0){
        size_t caller_size=out->struct_size;
        bs_init_solve_result(out);out->struct_size=caller_size;
        return BS_SOLVE_INVALID_ARGUMENT;
    }
    return solve_with_controls(A,b,m,n,copy.sketch_width,
                               copy.verification_passes,copy.acceptance_scale,
                               copy.seed,policy,x,out);
}

int bsolve(const double *A,const double *b,int m,int n,
           const BSOperationalPolicyV1 *policy,
           double *x,BSSolveResultV1 *out) {
    BSSolveOptionsV1 options;
    bs_default_solve_options(&options);
    return bsolve_ex(A,b,m,n,&options,policy,x,out);
}

void bs_init_certificate_result(BSCertificateResultV1 *out) {
    if(!out)return;
    memset(out,0,sizeof(*out));out->struct_size=sizeof(*out);
    out->eta_unique=out->eta_infinite=out->eta_inconsistent=INFINITY;
    out->exact_source_status=BS_EXACT_SOURCE_UNKNOWN;
    out->exact_source_verification=BS_EXACT_VERIFY_NOT_VERIFIED;
}

int bs_certify_candidate(const double *A,const double *b,const double *x,
                         int m,int n,BSCertificateResultV1 *out) {
    if(!out || out->struct_size<sizeof(*out))return BS_CERTIFY_INVALID_ARGUMENT;
    size_t caller_size=out->struct_size;
    bs_init_certificate_result(out);out->struct_size=caller_size;
    if(!A||!b||!x||m<=0||n<=0 ||
       (size_t)m>SIZE_MAX/(size_t)n ||
       (size_t)m*(size_t)n>SIZE_MAX/sizeof(double) ||
       !finite_array(A,(size_t)m*n)||!finite_array(b,(size_t)m)||
       !finite_array(x,(size_t)n))return BS_CERTIFY_INVALID_ARGUMENT;

    if(!bs_gradual_underflow())return BS_CERTIFY_NUMERICAL_FAILURE;
    int previous_active=candidate_certification_active;
    int previous_failed=candidate_certification_allocation_failed;
    candidate_certification_active=1;
    candidate_certification_allocation_failed=0;
    BSCertifiedResult profile;
    certified_init(&profile);
    run_unique_and_infinite_profiles(A,b,x,m,n,&profile);
    run_inconsistent_profile(A,b,m,n,&profile);
    int allocation_failed=candidate_certification_allocation_failed;
    candidate_certification_active=previous_active;
    candidate_certification_allocation_failed=previous_failed;
    if(allocation_failed){
        bs_init_certificate_result(out);out->struct_size=caller_size;
        return BS_CERTIFY_ALLOCATION_FAILURE;
    }
    out->nearby_status_mask=profile.accepted_status_mask;
    out->eta_unique=profile.eta_unique;
    out->eta_infinite=profile.eta_infinite;
    out->eta_inconsistent=profile.eta_inconsistent;
    out->unique_generator_code=profile.unique_generator_code;
    out->unique_verifier_code=profile.unique_verifier_code;
    out->infinite_generator_code=profile.infinite_generator_code;
    out->infinite_verifier_code=profile.infinite_verifier_code;
    out->inconsistent_generator_code=profile.inconsistent_generator_code;
    out->inconsistent_verifier_code=profile.inconsistent_verifier_code;
    return BS_CERTIFY_OK;
}
