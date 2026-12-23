#!/usr/bin/env bash
set -euo pipefail
# Run at repository root after ARCH_FLAGS='' bash build.sh.
d=reports/verification-cost
out=$1
mkdir -p "$out"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 ABS_CERT_UNIQUE_THREADS=1
strict=(-O2 -fPIC -fopenmp -frounding-math -fno-fast-math -ffp-contract=off -Iinclude -Isrc)
for target in x86-64 x86-64-v3 x86-64-v4; do
    gcc "${strict[@]}" -march="$target" -c src/status_certificate.c \
        -fopt-info-vec-all="$tmp/$target.vec" -o "$tmp/$target.o"
    grep -E 'status_certificate.c:24[0-9]:' "$tmp/$target.vec" >"$out/$target.vec" || true
    objdump -d --no-show-raw-insn --disassemble=unique_row_pass "$tmp/$target.o" \
        | sed -n '/<unique_row_pass>:/,$p' >"$out/$target.asm"
done
python3 "$d/profile.py" "$tmp"
gcc "${strict[@]}" -DPROFILE "$d/probe.c" "$tmp/profile.c" "$tmp/norm.c" \
    -L. -laffine_bundle_solver -lm -Wl,-rpath,"$PWD" -o "$tmp/probe"
taskset -c 0 "$tmp/probe" >"$out/profile.csv"
