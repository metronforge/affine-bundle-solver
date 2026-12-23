# Provisioning measurements and decision (#57)

Keep the native qualification matrix. Reuse pip downloads in the three
remaining comparison/coverage jobs below. Do not deploy a toolchain
image. An isolated pilot measures the cost of a base and a locally built
layer. The layer has neither the complete qualification environment nor
the provenance required for publication.

## Inventory and boundaries

| Workflow | Provisioning | Decision |
|---|---|---|
| ci, distribution envelope | apt update, compiler, provider, LP64 BLAS/LAPACK development libraries, atomic runtime, pkg-config and pinned Python packages | Preserve all four distro/compiler/provider combinations and existing pip caches. |
| ci, portable/native and platform | Clang/OpenMP on Linux, system BLAS/LAPACK on Linux ARM, Homebrew OpenMP, pkgconf and OpenBLAS on macOS ARM, pip | Keep native runners, existing caches, provider inspection and portable/native comparison. |
| ci, sanitizers, install/consume, BLAS comparison, source candidate | system BLAS/LAPACK, GCC or additional packaging tools as specified by each job, pip | Keep distinct native installations and existing pip caches. |
| ci, cross-platform semantic agreement | pinned Python packages | Add pip download cache. Compare the same identifiers and results. |
| binary qualification, builders | distribution compilers and BLAS or Homebrew OpenMP/OpenBLAS/pkgconf, pip | Retain native builds and existing caches. |
| binary qualification, forward consumer | libblas3, liblapack3, libgomp1, pkg-config, patchelf and Python dependencies | Keep minimal runtime and exact downloaded SDK bytes. No compiler, development image or new cache. |
| binary qualification, evidence aggregation | pinned Python packages | Add pip download cache to the aggregate job only. |
| nightly coverage | upgrade pip, resolve supported lower bounds | Cache downloads using requirements.txt. Keep the scheduled install and current resolver. |

The setup-python cache is keyed by platform, Python and dependency file.
Pinned jobs use requirements-ci.txt. Installation still runs on a hit.
A miss follows the original install path. No test, negative control, case
filter, policy, tolerance, provider assertion or reference data changed.

## Observations

The distribution step includes apt and pip. Whole seconds from GitHub
step timestamps on four PR heads, in the linked run order, are shown
below. The previously observed 289 seconds is a separate historical run.

| Native x86-64 profile | [#112](https://github.com/metronforge/affine-bundle-solver/actions/runs/51228311825) | [#111](https://github.com/metronforge/affine-bundle-solver/actions/runs/51229023739) | [#113](https://github.com/metronforge/affine-bundle-solver/actions/runs/51228752206) | [#114](https://github.com/metronforge/affine-bundle-solver/actions/runs/51229479707) |
|---|---:|---:|---:|---:|
| Ubuntu 22.04, Clang 14, reference | 27 | 31 | 26 | 44 |
| Ubuntu 22.04, GCC 11, reference | 30 | 33 | 38 | 44 |
| Ubuntu 24.04, Clang 18, reference | 31 | 25 | 21 | 26 |
| Ubuntu 24.04, GCC 13, OpenBLAS pthread | 33 | 35 | 48 | 27 |

The [pilot](../../.github/workflows/provisioning.yml) runs on matching
hosted runners for its own paths, main, or manual dispatch. It uses
read-only checkout, no login, no publishing and no secrets. For each
official Ubuntu digest in [measure.sh](measure.sh) the base manifest
was absent initially. Shared layers may still exist. The repeat pull
uses a local copy. Provisioning installs the GCC profile in the image.
Reuse starts it without network and queries the packages.

| Runner and package log | First pull ms | Repeat ms | Provision ms | Reuse ms | Local image bytes |
|---|---:|---:|---:|---:|---:|
| [22.04](https://github.com/metronforge/affine-bundle-solver/actions/runs/51230433324/job/158242171224) | 1879 | 163 | 19818 | 166 | 378842393 |
| [24.04](https://github.com/metronforge/affine-bundle-solver/actions/runs/51230433324/job/158242171836) | 1724 | 148 | 12531 | 175 | 465184134 |

These are single measurements. Only the base was pulled. Neither the
download of a complete hosted image nor Python provisioning is included
in the reuse column. A fresh hosted runner cannot assume a local image.
Queue time, including the wait for native macOS runners, is unrelated.

## Matching and maintenance

- The [official GCC 13 image](https://github.com/docker-library/repo-info/blob/master/repos/gcc/remote/13.md)
  inspected for this pilot has Debian bookworm and GCC 13.5. It cannot
  stand in for Ubuntu 24.04 GCC 13.3 with Ubuntu OpenBLAS. No generic
  compiler-only image establishes the Ubuntu 22 GCC 11 or Clang 14 or
  Ubuntu 24 Clang 18 reference LP64 profile. Each needs matching userspace,
  OpenMP, library selection and a runtime provider check.
- The Ubuntu 22 host already had GCC 11.4 and BLAS/LAPACK 3.10. The
  package rebuild advanced the compiler package revision from .4 to .5.
  Ubuntu 24 had GCC 13.3 but lacked the three provider development packages.
  Its probe installed BLAS/LAPACK 3.12 and OpenBLAS pthread 0.3.26.
  Skipping apt based on compiler presence would miss these differences.
- Base provenance comes from the Docker Official Images manifests for
  [22.04](https://github.com/docker-library/repo-info/blob/master/repos/ubuntu/remote/22.04.md)
  and [24.04](https://github.com/docker-library/repo-info/blob/master/repos/ubuntu/remote/24.04.md).
  Base digests are fixed. Apt versions float in the disposable pilot and
  are logged. No qualification trusts its output.
- If a full image becomes worthwhile, build a separate image per profile
  only on dependency changes or reviewed refreshes. Record all package
  versions and source digest, scan at least monthly and refresh for urgent
  security fixes. Publish via protected main to GHCR, retain current and
  previous qualified digests, test read-only pulls from main and untrusted
  PRs, and run the full native comparison before promotion. Roll back to
  the prior digest or original native steps. Do not delete reusable images.
  There is no GHCR rollout in this change.
- Revert the added setup-python cache keys to disable reuse. Local builds
  need no Docker. Repeating the optional pilot requires Docker and public
  registry access on a disposable runner.
