#!/usr/bin/env bash
set -euo pipefail
d=reports/verification-cost
out=$1
mkdir -p "$out"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 ABS_CERT_UNIQUE_THREADS=1
# Rename both definitions to keep the installed stateless calls independent.
sed -e 's/abs_check_candidate(/cached_check(/g' \
    -e 's/bs_init_candidate_check_result(/cached_init(/g' \
    -e 's/norm_directed(row, n, FE_DOWNWARD)/norms[i]/' \
    src/candidate_check.c > "$tmp/cached.inc"
grep -Fq 'row_norm_lower = norms[i]' "$tmp/cached.inc"
gcc -O2 -fPIC -frounding-math -fno-fast-math -ffp-contract=off -Iinclude \
    -I"$tmp" -DSTAGED "$d/probe.c" -L. -lcertified_solver -laffine_bundle_solver \
    -lstatus_verifier -lm -Wl,-rpath,"$PWD" -o "$tmp/probe"
taskset -c 0 "$tmp/probe" > "$out/timing.csv"
