#!/usr/bin/env bash
# Standalone distribution pilot. No credentials, publishing or solver build.
set -euo pipefail
case "$1" in
  22.04) base=ubuntu@sha256:f8094bc50f643efc04935a4bc01e4050c7e117cfaefc6653c8215aa876f7762f
         packages="gcc-11 g++-11" ;;
  24.04) base=ubuntu@sha256:541f4bc68ba6724c7bbf055e3f8e9fd1be134f690a5521a22e7904249ed82f09
         packages="gcc-13 g++-13 libopenblas-pthread-dev" ;;
  *) exit 2 ;;
esac
packages="$packages libblas-dev liblapack-dev libatomic1 pkg-config"
measure() {
    local name=$1 start
    shift
    start=$(date +%s%N)
    "$@"
    echo "measurement $name $(( ($(date +%s%N) - start) / 1000000 )) ms"
}
echo "host $ImageOS $ImageVersion"
# The selected compiler often already exists on a hosted image.
for pkg in $packages; do
    dpkg-query -W -f='host ${Package} ${Version}\n' "$pkg" || echo "missing $pkg"
done
if docker image inspect "$base" >/dev/null 2>&1; then
    echo 'base already present, first pull is not cold'
else
    echo 'base manifest absent, layers can still be cached'
fi
measure first-pull docker pull --platform linux/amd64 "$base"
measure repeat-pull docker pull --platform linux/amd64 "$base"
measure provision docker build --progress=plain --build-arg BASE="$base" \
    --build-arg PACKAGES="$packages" -t "abs-probe:$1" - <<'DOCKER'
ARG BASE
FROM ${BASE}
ARG PACKAGES
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends $PACKAGES \
    && rm -rf /var/lib/apt/lists/*
DOCKER
docker image inspect "abs-probe:$1" --format 'local bytes {{.Size}}'
measure reuse docker run --rm --network=none "abs-probe:$1" \
    sh -ec 'test "$(dpkg --print-architecture)" = amd64; dpkg-query -W "$@"' sh $packages
